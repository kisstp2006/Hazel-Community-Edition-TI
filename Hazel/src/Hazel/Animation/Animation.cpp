#include "hzpch.h"
#include "Animation.h"

#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Renderer/Mesh.h"

#include <acl/core/ansi_allocator.h>
#include <acl/compression/compress.h>
#include <acl/decompression/decompress.h>

#include <glm/gtc/type_ptr.hpp>

namespace Hazel {

	namespace Utils::Animation {

		glm::vec3 SafeNormalize(const glm::vec3 v)
		{
			float length2 = glm::length2(v);
			if (length2 > glm::epsilon<float>())
			{
				return glm::normalize(v);
			}
			return glm::zero<glm::vec3>();
		}


		glm::vec3 TransformVector(const Transform& t, const glm::vec3& v)
		{
			return t.Rotation * (t.Scale * v);
		}


		glm::vec3 TransformPoint(const Transform& t, const glm::vec3& v)
		{
			return t.Rotation * (t.Scale * v) + t.Translation;
		}


		void Retarget(const Transform src[], Transform dest[], const Skeleton& srcSkeleton, const Skeleton& destSkeleton, const std::vector<uint32_t>& boneMap)
		{
			// basic algorithm from here: https://wickedengine.net/2022/09/animation-retargeting/
			// adapted to apply at runtime, and to deal with differently-oriented skeletons (even if they are both in T-pose)

			// copy root motion track, as is.
			dest[0] = src[0];

			bool reOrient = false;
			Transform orient;
			Transform orientInverse;
			if (srcSkeleton.GetOrientation() != destSkeleton.GetOrientation())
			{
				reOrient = true;
				orient.Rotation = glm::conjugate(srcSkeleton.GetOrientation()) * destSkeleton.GetOrientation();
				orientInverse = orient.Inverse();
			}

			for(uint32_t i = 0; i < srcSkeleton.GetNumBones(); ++i)
			{
				const uint32_t destIndex = boneMap[i];
				if(destIndex == Skeleton::NullIndex)
				{
					continue;
				}

				Transform source = srcSkeleton.GetRestPoseTransform(i);

				uint32_t srcParentIndex = srcSkeleton.GetParentBoneIndex(i);
				Transform srcParent = srcParentIndex == Skeleton::NullIndex ? Transform::Identity : srcSkeleton.GetModelSpaceRestPoseTransform(srcParentIndex);
				Transform inverseSrcBind = srcSkeleton.GetModelSpaceRestPoseInverseTransform(i);

				Transform destBind = destSkeleton.GetModelSpaceRestPoseTransform(destIndex);
				uint32_t destParentIndex = destSkeleton.GetParentBoneIndex(destIndex);
				Transform inverseDestParent = destParentIndex == Skeleton::NullIndex? Transform::Identity : destSkeleton.GetModelSpaceRestPoseInverseTransform(destParentIndex);

				// first mapped bone (typically hips), copy translation and rotation 
				// everything else, just copy rotation.
				if (i == 0 || (i == 1 && boneMap[0] == Skeleton::NullIndex))
				{
					source.Translation = src[i + 1].Translation;
				}
				source.Rotation = src[i + 1].Rotation;

				// source bone transform in model-space:          srcModelSpace = srcParent * source;
				// how different is that from the bind pose:      srcDeltaModelSpace = srcModelSpace * inverseSrcBind;
				Transform target = srcParent * source * inverseSrcBind;
				if (reOrient)
				{
					// orient the destination skeleton to match the source skeleton orientation:  destBindReoriented = orient * destBind;
					// apply same delta to the (re-oriented) destination:                         destModelSpace = srcDeltaModelSpace * destBindReoriented;
					// convert and orient back to destination bone-space:                         target = (inverseDestParent * orientInverse) * destModelSpace;
					target = (inverseDestParent * orientInverse) * srcParent * source * inverseSrcBind * (orient * destBind);
				}
				else
				{
					// apply same delta to the destination bind pose: destModelSpace = srcDeltaModelSpace * destBind;
					// convert to destination bone-space:             target = inverseDestParent * destModelSpace;
					target = inverseDestParent * target * destBind;
				}

				if (i == 0 || (i == 1 && boneMap[0] == Skeleton::NullIndex))
				{
					dest[destIndex + 1].Translation = target.Translation;
				}
				dest[destIndex + 1].Rotation = target.Rotation;
			}
		}


		acl::iallocator& GetAnimationAllocator()
		{
			static acl::ansi_allocator s_Allocator;
			return s_Allocator;
		}


		struct RootBoneTrackWriter : public acl::track_writer
		{
			RootBoneTrackWriter(glm::vec3& translation, glm::quat& rotation)
				: m_Rotation(rotation)
				, m_Translation(translation)
			{
			}

			static constexpr bool skip_all_scales() { return true; }

			constexpr bool skip_track_rotation(uint32_t track_index) const { return track_index > 0; }
			constexpr bool skip_track_translation(uint32_t track_index) const { return track_index > 0; }
			constexpr bool skip_track_scale(uint32_t track_index) const { return true; }

			void RTM_SIMD_CALL write_rotation(uint32_t /*track_index*/, rtm::quatf_arg0 rotation)
			{
				rtm::quat_store(rotation, glm::value_ptr(m_Rotation));
			}

			void RTM_SIMD_CALL write_translation(uint32_t /*track_index*/, rtm::vector4f_arg0 translation)
			{
				rtm::vector_store3(translation, glm::value_ptr(m_Translation));
			}

		private:
			glm::quat& m_Rotation;
			glm::vec3& m_Translation;
		};
	}


	const Transform Transform::Identity = {};


	Animation::Animation(const Skeleton* skeleton, const float duration, const uint32_t numTracks, void* data)
	: m_Data(data)
	, m_Skeleton(skeleton)
	, m_Duration(duration)
	, m_NumTracks(numTracks)
	, m_RootTranslationEnd(0.0f, 0.0f, 0.0f)
	, m_RootRotationEnd(1.0f, 0.0f, 0.0f, 0.0f)
	{
		if (data)
		{
			Utils::Animation::RootBoneTrackWriter writeEnd(m_RootTranslationEnd, m_RootRotationEnd);
			acl::decompression_context<acl::default_transform_decompression_settings> context;
			context.initialize(*static_cast<acl::compressed_tracks*>(data));
			context.seek(m_Duration, acl::sample_rounding_policy::none);
			context.decompress_track(0, writeEnd);
		}
	}


	Animation::Animation(Animation&& other) noexcept
	: m_Data(other.m_Data)
	, m_Skeleton(other.m_Skeleton)
	, m_Duration(other.m_Duration)
	, m_NumTracks(other.m_NumTracks)
	, m_RootTranslationEnd(other.m_RootTranslationEnd)
	, m_RootRotationEnd(other.m_RootRotationEnd)
	{
		other.m_Data = nullptr; // we've moved the data, so make sure it doesn't get deleted if/when other is destroyed
	}


	Animation& Animation::operator=(Animation&& other) noexcept
	{
		if (this != &other)
		{
			FreeData();
			m_Data = other.m_Data;
			m_Skeleton = other.m_Skeleton;
			m_Duration = other.m_Duration;
			m_NumTracks = other.m_NumTracks;
			m_RootTranslationEnd = other.m_RootTranslationEnd;
			m_RootRotationEnd = other.m_RootRotationEnd;
			other.m_Data = nullptr; // we've moved the data, so make sure it doesn't get deleted if/when other is destroyed
		}
		return *this;
	}


	Animation::~Animation()
	{
		FreeData();
	}


	uint32_t Animation::GetNumFrames() const
	{
		if (!m_Data)
		{
			return 0;
		}
		acl::compressed_tracks* tracks = static_cast<acl::compressed_tracks*>(m_Data);
		return tracks->get_num_samples_per_track();
	}


	void Animation::FreeData()
	{
		if (m_Data)
		{
			acl::iallocator& allocator = Utils::Animation::GetAnimationAllocator();
			allocator.deallocate(m_Data, static_cast<acl::compressed_tracks*>(m_Data)->get_size());
		}
	}

	AnimationAsset::AnimationAsset(AssetHandle animationSource, AssetHandle mesh, const std::string_view animationName, bool extractRootMotion, uint32_t rootBoneIndex, const glm::vec3& rootTranslationMask, const glm::vec3& rootRotationMask, bool discardRootMotion)
	: m_RootTranslationMask(rootTranslationMask)
	, m_RootRotationMask(rootRotationMask)
	, m_AnimationSource(animationSource)
	, m_Mesh(mesh)
	, m_AnimationName(animationName)
	, m_RootBoneIndex(rootBoneIndex)
	, m_IsExtractRootMotion(extractRootMotion)
	, m_IsDiscardRootMotion(discardRootMotion)
	{
		HZ_CORE_ASSERT(rootTranslationMask.x == 0.0f || rootTranslationMask.x == 1.0f);
		HZ_CORE_ASSERT(rootTranslationMask.y == 0.0f || rootTranslationMask.y == 1.0f);
		HZ_CORE_ASSERT(rootTranslationMask.z == 0.0f || rootTranslationMask.z == 1.0f);
		HZ_CORE_ASSERT(rootRotationMask.x == 0.0f || rootRotationMask.x == 1.0f);
		HZ_CORE_ASSERT(rootRotationMask.y == 0.0f || rootRotationMask.y == 1.0f);
		HZ_CORE_ASSERT(rootRotationMask.z == 0.0f || rootRotationMask.z == 1.0f);
	}


	AssetHandle AnimationAsset::GetAnimationSource() const
	{
		return m_AnimationSource;
	}


	AssetHandle AnimationAsset::GetMeshHandle() const
	{
		return m_Mesh;
	}


	const std::string& AnimationAsset::GetAnimationName() const
	{
		return m_AnimationName;
	}


	bool AnimationAsset::IsExtractRootMotion() const
	{
		return m_IsExtractRootMotion;
	}


	uint32_t AnimationAsset::RootBoneIndex() const
	{
		return m_RootBoneIndex;
	}


	const glm::bvec3& AnimationAsset::GetRootTranslationMask() const
	{
		return m_RootTranslationMask;
	}


	const glm::bvec3& AnimationAsset::GetRootRotationMask() const
	{
		return m_RootRotationMask;
	}


	bool AnimationAsset::IsDiscardRootMotion() const
	{
		return m_IsDiscardRootMotion;
	}

	const Hazel::Animation* AnimationAsset::GetAnimation() const
	{
		auto animationSource = AssetManager::GetAsset<MeshSource>(m_AnimationSource);
		auto mesh = AssetManager::GetAsset<Mesh>(m_Mesh);
		if (animationSource && mesh && mesh->GetSkeleton())
		{
			return animationSource->GetAnimation(m_AnimationName, *mesh->GetSkeleton(), m_IsExtractRootMotion, m_RootBoneIndex, m_RootTranslationMask, m_RootRotationMask, m_IsDiscardRootMotion);
		}
		return nullptr;
	}


	void AnimationAsset::OnDependencyUpdated(AssetHandle)
	{
		Project::GetAssetManager()->ReloadDataAsync(Handle);
	}

}
