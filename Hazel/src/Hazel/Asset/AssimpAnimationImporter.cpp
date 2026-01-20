#include "hzpch.h"
#include "AssimpAnimationImporter.h"

#include "Hazel/Core/Log.h"
#include "Hazel/Math/Math.h"
#include "Hazel/Utilities/AssimpLogStream.h"

#include <acl/compression/compress.h>
#include <acl/compression/pre_process.h>
#include <acl/compression/track_array.h>
#include <acl/core/ansi_allocator.h>

#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <assimp/Importer.hpp>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtx/norm.hpp>
#include <glm/gtx/quaternion.hpp>

#include <rtm/quatf.h>
#include <rtm/vector4f.h>

#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace Hazel {

	namespace Utils {
		namespace Animation {
			acl::iallocator& GetAnimationAllocator();
		}

		glm::mat4 Mat4FromAIMatrix4x4(const aiMatrix4x4& matrix);
	}


	namespace AssimpAnimationImporter {
		static const uint32_t s_AnimationImportFlags =
			aiProcess_CalcTangentSpace |        // Create binormals/tangents just in case
			aiProcess_Triangulate |             // Make sure we're triangles
			aiProcess_SortByPType |             // Split meshes by primitive type
			aiProcess_GenNormals |              // Make sure we have legit normals
			aiProcess_GenUVCoords |             // Convert UVs if required
//			aiProcess_OptimizeGraph |
			aiProcess_OptimizeMeshes |          // Batch draws where possible
			aiProcess_JoinIdenticalVertices |
			aiProcess_LimitBoneWeights |        // If more than N (=4) bone weights, discard least influencing bones and renormalise sum to 1
			aiProcess_GlobalScale |             // e.g. convert cm to m for fbx import (and other formats where cm is native)
//			aiProcess_PopulateArmatureData |    // not currently using this data
			aiProcess_ValidateDataStructure;    // Validation 


		class BoneHierarchy
		{
		public:
			BoneHierarchy(const aiScene* scene);

			// Create a skeleton by traversing the scene
			Scope<Skeleton> CreateSkeleton();

			// Finds the transform of the given skeleton in world space
			glm::mat4 GetSkeletonTransform(const Skeleton* skeleton) const;

		private:
			void ExtractBones();
			bool NodeContainsBone(aiNode* node) const;
			bool NodeContainsMesh(aiNode* node) const;
			void TraverseNode(aiNode* node, Skeleton* skeleton);
			void TraverseBone(aiNode* node, Skeleton* skeleton, uint32_t parentIndex);

		private:
			std::set<std::string_view> m_Bones;
			const aiScene* m_Scene;
		};


		Scope<Skeleton> ImportSkeleton(const std::string_view filename)
		{
			AssimpLogStream::Initialize();

			Assimp::Importer importer;
			const aiScene* scene = importer.ReadFile(filename.data(), s_AnimationImportFlags);
			return ImportSkeleton(scene);
		}


		Scope<Skeleton> ImportSkeleton(const aiScene* scene)
		{
			BoneHierarchy boneHierarchy(scene);
			return boneHierarchy.CreateSkeleton();
		}

		glm::mat4 GetSkeletonTransform(const aiScene* scene, const Skeleton* skeleton)
		{
			BoneHierarchy boneHierarchy(scene);
			return boneHierarchy.GetSkeletonTransform(skeleton);
		}

		// Blender likes to prefix animation names with the name of the armature. like "Armature001|Walk"
		// Strip off the prefix here.
		// This ensures that if we round-trip an asset through Blender, we can still find the animation by name afterwards.
		// (e.g. the asset might start out with animation name like "Walk", but after Blender round-trip it becomes "Armature001|Walk")
		std::string SanitiseAnimationName(std::string_view animationName)
		{
			std::string name = std::string(animationName);
			if (auto pos = name.find_last_of('|'); pos != std::string::npos)
			{
				name = name.substr(pos + 1);
			}
			return name;
		}


		std::vector<std::string> GetAnimationNames(const aiScene* scene)
		{
			std::vector<std::string> animationNames;
			if (scene)
			{
				animationNames.reserve(scene->mNumAnimations);
				for (size_t i = 0; i < scene->mNumAnimations; ++i)
				{
					animationNames.emplace_back(SanitiseAnimationName(scene->mAnimations[i]->mName.C_Str()));
				}
			}
			return animationNames;
		}


		uint32_t GetAnimationIndex(const aiScene* scene, const std::string_view animationName)
		{
			for (size_t i = 0; i < scene->mNumAnimations; ++i)
			{
				if(SanitiseAnimationName(scene->mAnimations[i]->mName.C_Str()) == animationName)
				{
					return static_cast<uint32_t>(i);
				}
			}
			return ~0;
		}


		template<typename T> struct KeyFrame
		{
			float FrameTime;
			T Value;
			KeyFrame() = default;
			KeyFrame(const float frameTime, const T& value) : FrameTime(frameTime), Value(value) {}
		};


		struct Channel
		{
			std::vector<KeyFrame<glm::vec3>> Translations;
			std::vector<KeyFrame<glm::quat>> Rotations;
			std::vector<KeyFrame<float>> Scales;
			uint32_t Index;
		};


		template<typename T>
		T SampleKeyFrames(float time, const std::vector<KeyFrame<T>>& keyframes)
		{
			T result = {};
			for (size_t frame = 0; frame < keyframes.size() - 1; ++frame)
			{
				if (keyframes[frame + 1].FrameTime >= time)
				{
					const float alpha = (time - keyframes[frame].FrameTime) / (keyframes[frame + 1].FrameTime - keyframes[frame].FrameTime);
					if constexpr (std::is_same_v<T, glm::vec3>)
						result = glm::mix(keyframes[frame].Value, keyframes[frame + 1].Value, alpha);
					else if constexpr (std::is_same_v<T, glm::quat>)
						result = glm::slerp(keyframes[frame].Value, keyframes[frame + 1].Value, alpha);
					break;
				}
			}
			return result;
		}


		// return translation for keyFrame with root motion removed
		KeyFrame<glm::vec3> RemoveRootTranslation(const KeyFrame<glm::vec3>& keyFrame, uint32_t rootBoneIndex, const std::vector<AssimpAnimationImporter::Channel>& channels)
		{
			std::vector<Transform> transforms;
			transforms.reserve(rootBoneIndex);
			for (uint32_t i = 0; i < rootBoneIndex; ++i)
			{
				transforms.emplace_back(
					SampleKeyFrames(keyFrame.FrameTime, channels[i].Translations),
					SampleKeyFrames(keyFrame.FrameTime, channels[i].Scales),
					SampleKeyFrames(keyFrame.FrameTime, channels[i].Rotations)
				);
			}

			glm::quat channelRotation = SampleKeyFrames(keyFrame.FrameTime, channels[rootBoneIndex].Rotations);
			float channelScale = SampleKeyFrames(keyFrame.FrameTime, channels[rootBoneIndex].Scales);

			Transform rootTransformInverse = Transform::Identity;
			for (uint32_t i = rootBoneIndex; i > 0; --i)
			{
				rootTransformInverse *= transforms[i - 1].Inverse();
			}
			for (uint32_t i = 1; i < rootBoneIndex; ++i)
			{
				rootTransformInverse *= transforms[i];
			}

			Transform channelTransform = rootTransformInverse * Transform{ keyFrame.Value, channelScale, channelRotation };
			return { keyFrame.FrameTime, channelTransform.Translation };
		}


		// return rotation for keyFrame with root motion removed
		KeyFrame<glm::quat> RemoveRootRotation(const KeyFrame<glm::quat>& keyFrame, uint32_t rootBoneIndex, const std::vector<AssimpAnimationImporter::Channel>& channels)
		{
			std::vector<Transform> transforms;
			transforms.reserve(rootBoneIndex);
			for (uint32_t i = 0; i < rootBoneIndex; ++i)
			{
				transforms.emplace_back(
					SampleKeyFrames(keyFrame.FrameTime, channels[i].Translations),
					SampleKeyFrames(keyFrame.FrameTime, channels[i].Scales),
					SampleKeyFrames(keyFrame.FrameTime, channels[i].Rotations)
				);
			}

			glm::vec3 channelTranslation = SampleKeyFrames(keyFrame.FrameTime, channels[rootBoneIndex].Translations);
			float channelScale = SampleKeyFrames(keyFrame.FrameTime, channels[rootBoneIndex].Scales);

			Transform rootTransformInverse = Transform::Identity;
			for (uint32_t i = rootBoneIndex; i > 0; --i)
			{
				rootTransformInverse *= transforms[i - 1].Inverse();
			}
			for (uint32_t i = 1; i < rootBoneIndex; ++i)
			{
				rootTransformInverse *= transforms[i];
			}

			Transform channelTransform = rootTransformInverse * Transform{ channelTranslation, channelScale, keyFrame.Value };

			return { keyFrame.FrameTime, channelTransform.Rotation };
		}


		// Import all of the channels from anim that refer to bones in skeleton
		static auto ImportChannels(aiAnimation* anim, const Skeleton& skeleton, bool extractRootMotion, uint32_t rootBoneIndex, const glm::bvec3& rootTranslationMask, const glm::bvec3& rootRotationMask, bool discardRootMotion)
		{
			std::vector<Channel> channels;

			std::unordered_map<std::string_view, uint32_t> boneIndices;
			std::unordered_set<uint32_t> rootBoneIndices;
			for (uint32_t i = 0; i < skeleton.GetNumBones(); ++i)
			{
				boneIndices.emplace(skeleton.GetBoneName(i), i + 1);  // 0 is reserved for root motion channel    boneIndices are base=1
				if (skeleton.GetParentBoneIndex(i) == Skeleton::NullIndex)
					rootBoneIndices.emplace(i + 1);
			}

			std::map<uint32_t, aiNodeAnim*> validChannels;
			for (uint32_t channelIndex = 0; channelIndex < anim->mNumChannels; ++channelIndex)
			{
				aiNodeAnim* nodeAnim = anim->mChannels[channelIndex];
				auto it = boneIndices.find(nodeAnim->mNodeName.C_Str());
				if (it != boneIndices.end())
				{
					validChannels.emplace(it->second, nodeAnim);   // validChannels.first is base=1,  .second is node pointer
				}
			}

			channels.resize(skeleton.GetNumBones() + 1);   // channels is base=1

			// channels don't necessarily have first frame at time zero.
			// We can just generate a dummy key frame, but that can end up looking a bit odd (in particular,
			// looping animations appear to pause for a split second each time they loop and encounter the
			// dummy key frame.
			// So instead, we clip the animation time horizon.
			double firstFrameDelta = DBL_MAX;
			double animationDuration = anim->mDuration;
			for (uint32_t boneIndex = 1; boneIndex < channels.size(); ++boneIndex)
			{
				if (auto validChannel = validChannels.find(boneIndex); validChannel != validChannels.end())
				{
					auto nodeAnim = validChannel->second;
					if (nodeAnim->mNumPositionKeys > 0)
						firstFrameDelta = std::min(firstFrameDelta, nodeAnim->mPositionKeys[0].mTime);

					if (nodeAnim->mNumRotationKeys > 0)
						firstFrameDelta = std::min(firstFrameDelta, nodeAnim->mRotationKeys[0].mTime);

					if (nodeAnim->mNumScalingKeys > 0)
						firstFrameDelta = std::min(firstFrameDelta, nodeAnim->mScalingKeys[0].mTime);
				}
			}

			anim->mDuration -= firstFrameDelta;

			// The rest of the code assumes non-zero animation duration.
			// Enforce that here.
			if (anim->mDuration <= 0.0) {
				anim->mDuration = 1.0;
			}

			for (uint32_t boneIndex = 1; boneIndex < channels.size(); ++boneIndex)
			{
				Channel& channel = channels[boneIndex];
				channel.Index = boneIndex;
				if (auto validChannel = validChannels.find(boneIndex); validChannel != validChannels.end())
				{
					auto nodeAnim = validChannel->second;
					channel.Translations.reserve(nodeAnim->mNumPositionKeys + 2); // +2 because worst case we insert two more keys
					channel.Rotations.reserve(nodeAnim->mNumRotationKeys + 2);
					channel.Scales.reserve(nodeAnim->mNumScalingKeys + 2);


					// Note: There is no need to check for duplicate keys (i.e. multiple keys all at same frame time)
					//       because Assimp throws these out for us
					for (uint32_t keyIndex = 0; keyIndex < nodeAnim->mNumPositionKeys; ++keyIndex)
					{
						aiVectorKey key = nodeAnim->mPositionKeys[keyIndex];
						float frameTime = std::clamp(static_cast<float>((key.mTime - firstFrameDelta) / anim->mDuration), 0.0f, 1.0f);
						if ((keyIndex == 0) && (frameTime > 0.0f))
						{
							channels[boneIndex].Translations.emplace_back(0.0f, glm::vec3{ static_cast<float>(key.mValue.x), static_cast<float>(key.mValue.y), static_cast<float>(key.mValue.z) });
						}
						channel.Translations.emplace_back(frameTime, glm::vec3{ static_cast<float>(key.mValue.x), static_cast<float>(key.mValue.y), static_cast<float>(key.mValue.z) });
					}
					if (channel.Translations.empty())
					{
						HZ_CORE_WARN_TAG("Animation", "No translation track found for bone '{}'", skeleton.GetBoneName(boneIndex - 1));
						channel.Translations = { {0.0f, glm::vec3{0.0f}}, {1.0f, glm::vec3{0.0f}} };
					}
					else if (channel.Translations.back().FrameTime < 1.0f)
					{
						channel.Translations.emplace_back(1.0f, channel.Translations.back().Value);
					}
					for (uint32_t keyIndex = 0; keyIndex < nodeAnim->mNumRotationKeys; ++keyIndex)
					{
						aiQuatKey key = nodeAnim->mRotationKeys[keyIndex];
						float frameTime = std::clamp(static_cast<float>((key.mTime - firstFrameDelta) / anim->mDuration), 0.0f, 1.0f);
						// WARNING: constructor parameter order for a quat is still WXYZ even if you have defined GLM_FORCE_QUAT_DATA_XYZW
						if ((keyIndex == 0) && (frameTime > 0.0f))
						{
							channel.Rotations.emplace_back(0.0f, glm::quat{ static_cast<float>(key.mValue.w), static_cast<float>(key.mValue.x), static_cast<float>(key.mValue.y), static_cast<float>(key.mValue.z) });
						}
						channel.Rotations.emplace_back(frameTime, glm::quat{ static_cast<float>(key.mValue.w), static_cast<float>(key.mValue.x), static_cast<float>(key.mValue.y), static_cast<float>(key.mValue.z) });
						HZ_CORE_ASSERT(fabs(glm::length2(channels[boneIndex].Rotations.back().Value) - 1.0f) < 0.00001f);   // check rotations are normalized (I think assimp ensures this, but not 100% sure)
					}
					if (channel.Rotations.empty())
					{
						HZ_CORE_WARN_TAG("Animation", "No rotation track found for bone '{}'", skeleton.GetBoneName(boneIndex - 1));
						channel.Rotations = { {0.0f, glm::quat{1.0f, 0.0f, 0.0f, 0.0f}}, {1.0f, glm::quat{1.0f, 0.0f, 0.0f, 0.0f}} };
					}
					else if (channel.Rotations.back().FrameTime < 1.0f)
					{
						channel.Rotations.emplace_back(1.0f, channel.Rotations.back().Value);
					}
					for (uint32_t keyIndex = 0; keyIndex < nodeAnim->mNumScalingKeys; ++keyIndex)
					{
						aiVectorKey key = nodeAnim->mScalingKeys[keyIndex];
						float frameTime = std::clamp(static_cast<float>((key.mTime - firstFrameDelta) / anim->mDuration), 0.0f, 1.0f);
						if (fabs(key.mValue.x - key.mValue.y) > 0.00001f || fabs(key.mValue.x - key.mValue.z) > 0.00001f)
						{
							HZ_CORE_WARN_TAG("Animation", "Non-uniform scale found for bone '{}'!  Hazel animation system does not support this and will assume uniform scale (using x-component).", skeleton.GetBoneName(boneIndex - 1));
						}
						if (keyIndex == 0 && frameTime > 0.0f)
						{
							channel.Scales.emplace_back(0.0f, static_cast<float>(key.mValue.x));
						}
						channel.Scales.emplace_back(frameTime, static_cast<float>(key.mValue.x));
					}
					if (channel.Scales.empty())
					{
						HZ_CORE_WARN_TAG("Animation", "No scale track found for bone '{}'", skeleton.GetBoneName(boneIndex - 1));
						channel.Scales = { {0.0f, 1.0f}, {1.0f, 1.0f} };
					}
					else if (channel.Scales.back().FrameTime < 1.0f)
					{
						channel.Scales.emplace_back(1.0f, channels[boneIndex].Scales.back().Value);
					}
				}
				else
				{
					HZ_CORE_WARN_TAG("Animation", "No animation tracks found for bone '{}'", skeleton.GetBoneName(boneIndex - 1));
					
					auto translation = skeleton.GetBoneTranslations().at(boneIndex - 1);
					auto rotation = skeleton.GetBoneRotations().at(boneIndex - 1);
					auto scale = skeleton.GetBoneScales().at(boneIndex - 1);

					channel.Translations = { {0.0f, translation}, {1.0f, translation} };
					channel.Rotations = { {0.0f, rotation}, {1.0f, rotation} };
					channel.Scales = { {0.0f, scale}, {1.0f, scale} }; 
				}
			}

			// Create root channel.
			// If extractRootMotion is true, then root channel is created by filtering components of the first channel.
			// Otherwise root channel is identity transform.
			HZ_CORE_ASSERT(!rootBoneIndices.empty()); // Can't see how this would ever be false!
			HZ_CORE_ASSERT(rootBoneIndices.find(1) != rootBoneIndices.end()); // First bone must be a root!
			HZ_CORE_ASSERT(rootBoneIndices.size() == 1, "There must be only one root bone in an animated asset!"); // The importer is supposed to ensure this!

			rootBoneIndex += 1; // channels is base = 1
			Channel& root = channels[0];
			root.Index = 0;
			if (extractRootMotion)
			{
				// compute model-space transforms for root bone at each translation keyframe
				std::vector<glm::vec3> modelSpaceTranslations;
				modelSpaceTranslations.resize(channels[rootBoneIndex].Translations.size());
				for (size_t i = 0; i < channels[rootBoneIndex].Translations.size(); ++i)
				{
					float frameTime = channels[rootBoneIndex].Translations[i].FrameTime;
					Transform transform = Transform::Identity;
					for (uint32_t boneIndex = 1; boneIndex <= rootBoneIndex; ++boneIndex)
					{
						Transform boneTransform = {
							SampleKeyFrames(frameTime, channels[boneIndex].Translations),
							SampleKeyFrames(frameTime, channels[boneIndex].Scales),
							SampleKeyFrames(frameTime, channels[boneIndex].Rotations)
						};
						transform *= boneTransform;
					}
					modelSpaceTranslations[i] = transform.Translation;
				}

				// compute model-space rotations for root bone at each rotation keyframe
				std::vector<glm::quat> modelSpaceRotations;
				modelSpaceRotations.resize(channels[rootBoneIndex].Rotations.size());
				for (size_t i = 0; i < channels[rootBoneIndex].Rotations.size(); ++i)
				{
					float frameTime = channels[rootBoneIndex].Rotations[i].FrameTime;
					Transform transform = Transform::Identity;
					for (uint32_t boneIndex = 1; boneIndex <= rootBoneIndex; ++boneIndex)
					{
						Transform boneTransform = {
							SampleKeyFrames(frameTime, channels[boneIndex].Translations),
							SampleKeyFrames(frameTime, channels[boneIndex].Scales),
							SampleKeyFrames(frameTime, channels[boneIndex].Rotations)
						};
						transform *= boneTransform;
					}
					modelSpaceRotations[i] = transform.Rotation;
				}

				// extract components of the root bone's motion
				root.Translations.reserve(channels[rootBoneIndex].Translations.size());
				for (size_t i = 0; i < channels[rootBoneIndex].Translations.size(); ++i) {
					float frameTime = channels[rootBoneIndex].Translations[i].FrameTime;
					glm::vec3 translation = modelSpaceTranslations[i];
					translation.x *= rootTranslationMask.x ? 1.0f : 0.0f;
					translation.y *= rootTranslationMask.y ? 1.0f : 0.0f;
					translation.z *= rootTranslationMask.z ? 1.0f : 0.0f;
					root.Translations.emplace_back(frameTime, translation);
				}

				root.Rotations.reserve(channels[1].Rotations.size());
				for (size_t i = 0; i < channels[rootBoneIndex].Rotations.size(); ++i)
				{
					float frameTime = channels[rootBoneIndex].Rotations[i].FrameTime;
					glm::quat rotation = modelSpaceRotations[i];
					rotation.x *= rootRotationMask.x ? 1.0f : 0.0f;
					rotation.y *= rootRotationMask.y ? 1.0f : 0.0f;
					rotation.z *= rootRotationMask.z ? 1.0f : 0.0f;
					rotation = glm::normalize(rotation);
					root.Rotations.emplace_back(frameTime, rotation);
				}

				// The root channel is further adjusted so that the root transform at time 0 is identity.
				// This ensures that the root motion channel of each different animation is in the same "reference frame",
				// so we can correctly blend root motion channel across different animations.
				glm::vec3 rootTranslationAtZero = root.Translations.front().Value;
				for (auto& rootTranslation : root.Translations)
				{
					rootTranslation.Value -= rootTranslationAtZero;
				}
				glm::quat rootRotationAtZero = root.Rotations.front().Value;
				for (auto& rootRotation : root.Rotations)
				{
					rootRotation.Value = glm::conjugate(rootRotationAtZero) * rootRotation.Value;
				}

				root.Scales = { {0.0f, 1.0f}, {1.0f, 1.0f} };

				// Remove root transform from original "root" channel so that it does not get applied twice
				Channel newChannel;
				newChannel.Translations.reserve(channels[rootBoneIndex].Translations.size());
				for (const auto& translation : channels[rootBoneIndex].Translations)
				{
					newChannel.Translations.emplace_back(RemoveRootTranslation(translation, rootBoneIndex, channels));
				}
				newChannel.Rotations.reserve(channels[rootBoneIndex].Rotations.size());
				for (const auto& rotation : channels[rootBoneIndex].Rotations)
				{
					newChannel.Rotations.emplace_back(RemoveRootRotation(rotation, rootBoneIndex, channels));
				}

				channels[rootBoneIndex].Translations = newChannel.Translations;
				channels[rootBoneIndex].Rotations = newChannel.Rotations;

				if (discardRootMotion)
				{
					root.Translations = { {0.0f, glm::zero<glm::vec3>()}, {1.0f, glm::zero<glm::vec3>()} };
					root.Rotations = { {0.0f, glm::identity<glm::quat>()}, {1.0f, glm::identity<glm::quat>()} };
					root.Scales = { {0.0f, 1.0f}, {1.0f, 1.0f} };
				}
			}
			else
			{
				root.Translations = { {0.0f, glm::zero<glm::vec3>()}, {1.0f, glm::zero<glm::vec3>()} };
				root.Rotations = { {0.0f, glm::identity<glm::quat>()}, {1.0f, glm::identity<glm::quat>()} };
				root.Scales = { {0.0f, 1.0f}, {1.0f, 1.0f} };
			}

			return channels;
		}


		// Ensure that all channels have same number of frames, and frames occur at regular intervals.
		// This is a prerequisite for animation compression.
		void SanitizeChannels(std::vector<Channel>& channels)
		{
			uint32_t maxNumFrames = 2; // The rest of the code requires each channel to have at least 2 frames
			for (const auto& channel : channels)
			{
				maxNumFrames = std::max(maxNumFrames, static_cast<uint32_t>(channel.Translations.size()));
				maxNumFrames = std::max(maxNumFrames, static_cast<uint32_t>(channel.Rotations.size()));
				maxNumFrames = std::max(maxNumFrames, static_cast<uint32_t>(channel.Scales.size()));
			}

			float frameInterval = 1.0f / (maxNumFrames - 1);

			// loop over all channels and change them so they all have maxNumFrames frames.
			// add new frames where necessary by interpolating between existing frames.
			for (auto& channel : channels)
			{
				Channel newChannel;

				uint32_t translationIndex = 1;
				newChannel.Translations.reserve(maxNumFrames);
				newChannel.Translations.emplace_back(channel.Translations[0]);
				for (uint32_t i = 1; i < maxNumFrames - 1; ++i)
				{
					float frameTime = i * frameInterval;
					while ((translationIndex < channel.Translations.size()) && (channel.Translations[translationIndex].FrameTime < frameTime))
					{
						++translationIndex;
					}
					const float t = (frameTime - channel.Translations[translationIndex - 1].FrameTime) / (channel.Translations[translationIndex].FrameTime - channel.Translations[translationIndex - 1].FrameTime);
					newChannel.Translations.emplace_back(frameTime, glm::mix(channel.Translations[translationIndex - 1].Value, channel.Translations[translationIndex].Value, t));
				}
				newChannel.Translations.emplace_back(channel.Translations.back());

				uint32_t rotationIndex = 1;
				newChannel.Rotations.reserve(maxNumFrames);
				newChannel.Rotations.emplace_back(channel.Rotations[0]);
				for (uint32_t i = 1; i < maxNumFrames - 1; ++i)
				{
					float frameTime = i * frameInterval;
					while ((rotationIndex < channel.Rotations.size()) && (channel.Rotations[rotationIndex].FrameTime < frameTime))
					{
						++rotationIndex;
					}
					const float t = (frameTime - channel.Rotations[rotationIndex - 1].FrameTime) / (channel.Rotations[rotationIndex].FrameTime - channel.Rotations[rotationIndex - 1].FrameTime);
					newChannel.Rotations.emplace_back(frameTime, glm::slerp(channel.Rotations[rotationIndex - 1].Value, channel.Rotations[rotationIndex].Value, t));
				}
				newChannel.Rotations.emplace_back(channel.Rotations.back());

				uint32_t scaleIndex = 1;
				newChannel.Scales.reserve(maxNumFrames);
				newChannel.Scales.emplace_back(channel.Scales[0]);
				for (uint32_t i = 1; i < maxNumFrames - 1; ++i)
				{
					float frameTime = i * frameInterval;
					while ((scaleIndex < channel.Scales.size()) && (channel.Scales[scaleIndex].FrameTime < frameTime))
					{
						++scaleIndex;
					}
					const float t = (frameTime - channel.Scales[scaleIndex - 1].FrameTime) / (channel.Scales[scaleIndex].FrameTime - channel.Scales[scaleIndex - 1].FrameTime);
					newChannel.Scales.emplace_back(frameTime, glm::mix(channel.Scales[scaleIndex - 1].Value, channel.Scales[scaleIndex].Value, t));
				}
				newChannel.Scales.emplace_back(channel.Scales.back());

				channel.Translations = std::move(newChannel.Translations);
				channel.Rotations = std::move(newChannel.Rotations);
				channel.Scales = std::move(newChannel.Scales);
			}
		}


		acl::error_result CompressChannels(const std::vector<Channel>& channels, const float fps, const Skeleton& skeleton, acl::compressed_tracks*& outCompressedTracks)
		{
			acl::iallocator& allocator = Utils::Animation::GetAnimationAllocator();
			uint32_t numTracks = static_cast<uint32_t>(channels.size());
			uint32_t numSamples = static_cast<uint32_t>(channels[0].Translations.size());
			acl::track_array_qvvf rawTrackList(allocator, numTracks);

			for (uint32_t i = 0; i < numTracks; ++i)
			{
				acl::track_desc_transformf desc;
				desc.output_index = i;
				desc.parent_index = (i == 0)? acl::k_invalid_track_index : skeleton.GetParentBoneIndex(i - 1) + 1;  // 0 is root motion channel, 1..numBones are in the skeleton
				desc.precision = 0.0001f;
				desc.shell_distance = 3.0f;

				// Set the "default transform" for this track from the skeleton rest pose.
				// Any component of the track that are constant and at this default value will not be included in compressed animation data.
				// For example, if an animation animates only the rotations of the bones, leaving the translations at the rest pose
				// then the compressed animation data stores only the rotations, and no translations.
				// When we decompress such animations, we need to provide the translations from the rest pose.
				// This is quite convenient for re-targeting animations from one model to another that has the same skeletal structure but different proportions - we simply provide the other skeleton's rest pose.
				Transform defaultTransform = i == 0? Transform::Identity : skeleton.GetRestPoseTransform(i - 1);
				desc.default_value.rotation = rtm::quat_set(defaultTransform.Rotation.x, defaultTransform.Rotation.y, defaultTransform.Rotation.z, defaultTransform.Rotation.w);
				desc.default_value.translation = rtm::vector_set(defaultTransform.Translation.x, defaultTransform.Translation.y, defaultTransform.Translation.z);
				desc.default_value.scale = rtm::vector_set(defaultTransform.Scale);

				acl::track_qvvf rawTrack = acl::track_qvvf::make_reserve(desc, allocator, numSamples, fps);
				for (uint32_t j = 0; j < numSamples; ++j)
				{
					const auto& translation = channels[i].Translations[j].Value;
					const auto& rotation = channels[i].Rotations[j].Value;
					const auto& scale = channels[i].Scales[j].Value;

					rawTrack[j].rotation = rtm::quat_set(rotation.x, rotation.y, rotation.z, rotation.w);
					rawTrack[j].translation = rtm::vector_set(translation.x, translation.y, translation.z);
					rawTrack[j].scale = rtm::vector_set(scale);
				}
				rawTrackList[i] = std::move(rawTrack);
			}

			acl::pre_process_settings_t preProcessSettings;
			preProcessSettings.actions = acl::pre_process_actions::recommended | acl::pre_process_actions::ensure_quat_w_positive;
			preProcessSettings.precision_policy = acl::pre_process_precision_policy::lossy;
			acl::qvvf_transform_error_metric error_metric;
			preProcessSettings.error_metric = &error_metric;
			acl::error_result result = acl::pre_process_track_list(allocator, preProcessSettings, rawTrackList);
			if (result.any())
			{
				return result;
			}

			acl::compression_settings compressSettings = acl::get_default_compression_settings();
			compressSettings.error_metric = &error_metric;
			acl::output_stats stats{ acl::stat_logging::none };
			result = acl::compress_track_list(allocator, rawTrackList, compressSettings, outCompressedTracks, stats);

			return result;
		}


		Scope<Animation> ImportAnimation(const aiScene* scene, const uint32_t animationIndex, const Skeleton& skeleton, const bool extractRootMotion, uint32_t rootBoneIndex, const glm::bvec3& rootTranslationMask, const glm::bvec3& rootRotationMask, bool discardRootMotion)
		{
			if (!scene)
			{
				return nullptr;
			}

			if (animationIndex >= scene->mNumAnimations)
			{
				return nullptr;
			}

			aiAnimation* anim = scene->mAnimations[animationIndex];
			auto channels = ImportChannels(anim, skeleton, extractRootMotion, rootBoneIndex, rootTranslationMask, rootRotationMask, discardRootMotion);

			SanitizeChannels(channels);

			double samplingRate = anim->mTicksPerSecond;
			if (samplingRate < 0.0001)
			{
				samplingRate = 1.0;
			}
			HZ_CORE_ASSERT(anim->mDuration > 0.0, "Animation duration must be greater than zero!"); // This is enforced by the ImportChannels function. Go check that code.
			float fps = static_cast<float>(static_cast<double>(channels[0].Translations.size() - 1) * samplingRate / anim->mDuration);

			acl::compressed_tracks* compressedTracks = nullptr;
			acl::error_result result = CompressChannels(channels, fps, skeleton, compressedTracks);
			if (result.any())
			{
				HZ_CONSOLE_LOG_ERROR("Failed to compress animation '{0}' with error code {1}", anim->mName.C_Str(), result.c_str());
				return nullptr;
			}

			return CreateScope<Animation>(&skeleton, static_cast<float>(anim->mDuration / samplingRate), static_cast<uint32_t>(channels.size()), compressedTracks);
		}


		BoneHierarchy::BoneHierarchy(const aiScene* scene) : m_Scene(scene)
		{}


		Scope<Hazel::Skeleton> BoneHierarchy::CreateSkeleton()
		{
			if (!m_Scene)
			{
				return nullptr;
			}

			ExtractBones();
			if (m_Bones.empty())
			{
				return nullptr;
			}

			auto skeleton = CreateScope<Skeleton>(static_cast<uint32_t>(m_Bones.size()));
			TraverseNode(m_Scene->mRootNode, skeleton.get());
			skeleton->CalculateDerivedData();

			return skeleton;
		}


		glm::mat4 BoneHierarchy::GetSkeletonTransform(const Skeleton* skeleton) const
		{
			glm::mat4 skeletonTransform = glm::identity<glm::mat4>();
			if (m_Scene && m_Scene->mRootNode && skeleton && skeleton->GetNumBones() > 0)
			{
				const aiNode* skeletonRootNode = m_Scene->mRootNode->FindNode(skeleton->GetBoneName(0).c_str());
				if (skeletonRootNode)
				{
					skeletonTransform = glm::identity<glm::mat4>();
					// traverse back up to root, multiplying by node transforms
					const aiNode* node = skeletonRootNode->mParent;
					while (node)
					{
						skeletonTransform = Utils::Mat4FromAIMatrix4x4(node->mTransformation) * skeletonTransform;
						node = node->mParent;
					}
				}
			}
			return skeletonTransform;
		}


		void BoneHierarchy::ExtractBones()
		{
			for (uint32_t meshIndex = 0; meshIndex < m_Scene->mNumMeshes; ++meshIndex)
			{
				const aiMesh* mesh = m_Scene->mMeshes[meshIndex];
				auto numBones = mesh->mNumBones;
				for (uint32_t boneIndex = 0; boneIndex < mesh->mNumBones; ++boneIndex)
				{
					m_Bones.emplace(mesh->mBones[boneIndex]->mName.C_Str());
				}
			}

			// We also extract any node that is animated, and call it a "bone"
			// This allows models with the following setups to animate correctly:
			// * An asset that is animated without bones (e.g. mesh node(s) are animated directly as opposed to being skinned over a rig).
			//
			// It may also be useful later on when we might want to animate other non-bone things (e.g. IK targets).
			//
			// Only do this if the node really is animated (i.e., there is at least one keyframe where the node is at something other
			// that it's original transform).
			for (uint32_t animationIndex = 0; animationIndex < m_Scene->mNumAnimations; ++animationIndex)
			{
				const aiAnimation* animation = m_Scene->mAnimations[animationIndex];
				for (uint32_t channelIndex = 0; channelIndex < animation->mNumChannels; ++channelIndex)
				{
					const aiNodeAnim* nodeAnim = animation->mChannels[channelIndex];
					if(nodeAnim->mNumPositionKeys == 0 && nodeAnim->mNumRotationKeys == 0 && nodeAnim->mNumScalingKeys == 0)
					{
						continue;
					}

					const aiNode* node = m_Scene->mRootNode;
					if (node && node->mName != nodeAnim->mNodeName)
					{
						node = node->FindNode(nodeAnim->mNodeName.C_Str());
					}
					if (node)
					{
						// decompose the node's transform to see if it is animated
						aiVector3D translation;
						aiQuaternion rotation;
						aiVector3D scale;
						node->mTransformation.Decompose(scale, rotation, translation);

						// check that the animation channels actually do animate
						bool animated = false;
						for (uint32_t keyIndex = 0; keyIndex < nodeAnim->mNumPositionKeys; ++keyIndex)
						{
							if (
								!(nodeAnim->mPositionKeys[keyIndex].mValue.Equal(translation, 0.00001f)) ||
								!(nodeAnim->mRotationKeys[keyIndex].mValue.Equal(rotation, 0.00001f)) ||
								!(nodeAnim->mScalingKeys[keyIndex].mValue.Equal(scale, 0.00001f))
							)
							{
								animated = true;
								break;
							}
						}

						if (animated)
						{
							m_Bones.emplace(nodeAnim->mNodeName.C_Str());
						}
					}
				}
			}
		}


		bool BoneHierarchy::NodeContainsBone(aiNode* node) const
		{
			if (!node)
			{
				return false;
			}

			if (m_Bones.find(node->mName.C_Str()) != m_Bones.end())
			{
				return true;
			}

			for (uint32_t nodeIndex = 0; nodeIndex < node->mNumChildren; ++nodeIndex)
			{
				if (NodeContainsBone(node->mChildren[nodeIndex]))
				{
					return true;
				}
			}

			return false;
		}


		bool BoneHierarchy::NodeContainsMesh(aiNode* node) const
		{
			if (!node)
			{
				return false;
			}

			if (node->mNumMeshes > 0)
			{
				return true;
			}

			for (uint32_t nodeIndex = 0; nodeIndex < node->mNumChildren; ++nodeIndex)
			{
				if (NodeContainsMesh(node->mChildren[nodeIndex]))
				{
					return true;
				}
			}

			return false;
		}


		void BoneHierarchy::TraverseNode(aiNode* node, Skeleton* skeleton)
		{
			// If this node contains more than one child that contains bones
			// Then it is the common ancestor of a multiple-root-bone situation.
			// We treat this node as a bone (it will end up as the root bone)
			uint32_t numBoneChildren = 0;
			for (uint32_t nodeIndex = 0; nodeIndex < node->mNumChildren; ++nodeIndex)
			{
				if (NodeContainsBone(node->mChildren[nodeIndex]))
				{
					++numBoneChildren;
				}
			}
			bool isMultiRootParent = (numBoneChildren > 1);

			// Sometimes there is an "Armature" node or the like that is the parent of the skeleton.
			// This node is not actually a bone, but we need to treat it as such so that its transform is not overlooked when we come
			// to converting the bone transforms to model space.  If this node has identity transform, we can ignore it.
			// note: As of Assimp 6.0 this appears to no longer be needed
			//bool isNonIdentityBoneParent = (numBoneChildren == 1) && !node->mTransformation.IsIdentity() && !NodeContainsMesh(node);

			bool isBone = m_Bones.find(node->mName.C_Str()) != m_Bones.end();

			if (isBone || isMultiRootParent /*|| isNonIdentityBoneParent*/)
			{
				HZ_CORE_ASSERT(skeleton->IsEmpty());
				TraverseBone(node, skeleton, Skeleton::NullIndex);
			}
			else
			{
				for (uint32_t nodeIndex = 0; nodeIndex < node->mNumChildren; ++nodeIndex)
				{
					TraverseNode(node->mChildren[nodeIndex], skeleton);
				}
			}
		}


		void BoneHierarchy::TraverseBone(aiNode* node, Skeleton* skeleton, uint32_t parentIndex)
		{
			glm::vec3 translation;
			glm::quat rotation;
			glm::vec3 scale;
			Math::DecomposeTransform(Utils::Mat4FromAIMatrix4x4(node->mTransformation), translation, rotation, scale);

			// check uniform scale
			if (fabs(scale.x - scale.y) > 0.00001f || fabs(scale.x - scale.z) > 0.00001f)
			{
				HZ_CORE_WARN_TAG("Animation", "Bone '{}' has non-uniform scale ({}, {}, {}). This is not supported by the animation system, and will result in incorrect animations!", node->mName.C_Str(), scale.x, scale.y, scale.z);
			}

			uint32_t boneIndex = skeleton->AddBone(node->mName.C_Str(), parentIndex, {translation, scale.x, rotation});
			for (uint32_t nodeIndex = 0; nodeIndex < node->mNumChildren; ++nodeIndex)
			{
				aiNode* childNode = node->mChildren[nodeIndex];
				if (NodeContainsBone(node->mChildren[nodeIndex]))
				{
					TraverseBone(node->mChildren[nodeIndex], skeleton, boneIndex);
				}
				else
				{
					// no need to traverse any deeper.
				}
			}
		}

	}
}
