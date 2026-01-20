#include "hzpch.h"
#include "AnimationNodes.h"

#include "Hazel/Animation/Animation.h"
#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Debug/Profiler.h"

namespace Hazel::AnimationGraph {

	namespace utils = Utils::Animation;

	AnimationPlayer::AnimationPlayer(const char* dbgName, UUID id, uint32_t poseSize)
	: NodeProcessor(dbgName, id)
	, out_Pose(GetPoseValue(poseSize))
	, m_TrackWriter(static_cast<Pose*>(out_Pose.getRawData()))
	{
		EndpointUtilities::RegisterEndpoints(this);
	}


	void AnimationPlayer::Init(const Skeleton* skeleton)
	{
		EndpointUtilities::InitializeInputs(this);
		m_PreviousAnimation = 0;
		m_AnimationTimePos = *in_Offset;
		m_PreviousAnimationTimePos = m_AnimationTimePos;
		m_PreviousOffset = *in_Offset;
		m_Animation = nullptr;
		m_Skeleton = skeleton;

		// Initialise pose to skeleton rest pose
		// This is important because sampling from animation data will only populate the bones that were animated
		utils::SetPoseToSkeletonRestPose(static_cast<Pose*>(out_Pose.getRawData()), m_Skeleton);

		Process(0.0f);
	}


	float AnimationPlayer::Process(float timestep)
	{
		HZ_PROFILE_FUNC();

		Pose* pose = static_cast<Pose*>(out_Pose.getRawData());
		auto* poseBoneTransforms = pose->GetBoneTransforms();
		float animationDuration = 0.0f;

		if (m_PreviousAnimation != *in_Animation)
		{
			if (auto animationAsset = AssetManager::GetAsset<AnimationAsset>(*in_Animation); animationAsset)
			{
				m_Animation = animationAsset->GetAnimation();
			}
			if (m_Animation)
			{
				// Reset pose to skeleton rest pose
				// This is important because sampling from animation data will only populate the bones that were animated
				utils::SetPoseToSkeletonRestPose(static_cast<Pose*>(out_Pose.getRawData()), m_Skeleton);

				m_Context.initialize(*static_cast<const acl::compressed_tracks*>(m_Animation->GetData()));
				m_RootTranslationEnd = m_Animation->GetRootTranslationEnd();
				m_RootRotationEnd = m_Animation->GetRootRotationEnd();

				// seek to current position in new animation
				animationDuration = m_Animation->GetDuration();
				m_Context.seek(m_AnimationTimePos * animationDuration, acl::sample_rounding_policy::none);

				// set up track writer for new animation, and sample at current time position
				// this ensures that "previous" root position will be correct when we start playing the new animation
				if (m_Animation->GetSkeleton() != m_Skeleton)
				{
					m_BoneMap = utils::GetBoneMap(m_Animation->GetSkeleton(), m_Skeleton);
					m_PoseOther = GetPoseValue(m_Animation->GetSkeleton()->GetNumBones());
					utils::SetPoseToSkeletonRestPose(static_cast<Pose*>(m_PoseOther.getRawData()), m_Animation->GetSkeleton());
					m_TrackWriterOther = std::make_unique<PoseTrackWriter>(static_cast<Pose*>(m_PoseOther.getRawData()));
					m_Context.decompress_tracks(*m_TrackWriterOther);
					utils::Retarget(static_cast<Pose*>(m_PoseOther.getRawData())->GetBoneTransforms(), poseBoneTransforms, *m_Animation->GetSkeleton(), *m_Skeleton, *m_BoneMap);
				}
				else
				{
					m_TrackWriterOther.reset();
					m_Context.decompress_tracks(m_TrackWriter);
				}

			}
			m_AnimationTimePos = *in_Offset;
			m_PreviousAnimationTimePos = m_AnimationTimePos;
			m_PreviousAnimation = *in_Animation;
			m_IsFinished = false;
		}

		if (m_Animation)
		{
			glm::vec3 previousRootTranslation = poseBoneTransforms[0].Translation;
			glm::quat previousRootRotation = poseBoneTransforms[0].Rotation;
			animationDuration = m_Animation->GetDuration();

			if (!m_IsFinished)
			{
				// start offset is 0 = beginning of anim, 1 = end of anim.
				// wrapping outside of [0, 1] due to offset changing is allowed, and does not ping looped events.
				m_AnimationTimePos += *in_Offset - m_PreviousOffset;
				m_PreviousOffset = *in_Offset;
				m_AnimationTimePos -= floorf(m_AnimationTimePos);

				// timestep is in seconds, and needs to be normalized to the animation duration.
				HZ_CORE_ASSERT(animationDuration > 0.0f, "Animation duration must be greater than zero!"); // Duration > 0 is ensured on animation load.  Go check that code.
				m_AnimationTimePos += timestep * *in_PlaybackSpeed / animationDuration;

				if (*in_Loop)
				{
					int loopCount;
					if (*in_PlaybackSpeed >= 0.0f)
					{
						loopCount = static_cast<int>(std::floor(m_AnimationTimePos));
						m_AnimationTimePos -= loopCount;
					}
					else
					{
						loopCount = static_cast<int>(-std::floor(m_AnimationTimePos));
						m_AnimationTimePos += loopCount;
					}
					HZ_CORE_ASSERT(loopCount < 100, "Greater than 100 animation loops detected!"); // This could be legit, but it seems like a bad idea.  Check what's going on.
					for (int i = 0; i < loopCount; ++i)
					{
						out_OnLoop(IDs::Loop);
					}
				}
				else
				{
					if (m_AnimationTimePos > 1.0f)
					{
						m_AnimationTimePos = 1.0f;
						m_IsFinished = true;
						out_OnFinish(IDs::Finish);
					}
					else if (m_AnimationTimePos < 0.0f)
					{
						m_AnimationTimePos = 0.0f;
						m_IsFinished = true;
						out_OnFinish(IDs::Finish);
					}
				}
			}

			m_Context.seek(m_AnimationTimePos * animationDuration, acl::sample_rounding_policy::none);
			if (m_TrackWriterOther)
			{
				m_Context.decompress_tracks(*m_TrackWriterOther);
				utils::Retarget(static_cast<Pose*>(m_PoseOther.getRawData())->GetBoneTransforms(), poseBoneTransforms, *m_Animation->GetSkeleton(), *m_Skeleton, *m_BoneMap);
			}
			else
			{
				m_Context.decompress_tracks(m_TrackWriter);
			}

			// Work out root motion by looking at change in pose of root bone.
			// Bear in mind some tricky cases:
			// 1) The animation might have looped back around to the beginning.
			// 2) We might be playing the animation backwards.
			// 3) We might have paused the animation, and be "debugging" it, stepping backwards (or forwards) deliberately.
			glm::vec3 newRootTranslation = poseBoneTransforms[0].Translation;
			glm::quat newRootRotation = poseBoneTransforms[0].Rotation;
			if (*in_PlaybackSpeed >= 0.0f)
			{
				if (m_AnimationTimePos >= m_PreviousAnimationTimePos)
				{
					// Animation playing forwards, and has not looped
					pose->RootMotion.Translation = newRootTranslation - previousRootTranslation;
					pose->RootMotion.Rotation = glm::conjugate(previousRootRotation) * newRootRotation;
				}
				else
				{
					// Animation playing forwards, and has looped
					pose->RootMotion.Translation = m_RootTranslationEnd - previousRootTranslation + newRootTranslation;
					pose->RootMotion.Rotation = glm::conjugate(previousRootRotation) * m_RootRotationEnd * newRootRotation;
				}
			}
			else
			{
				if (m_AnimationTimePos <= m_PreviousAnimationTimePos)
				{
					// Animation playing backwards, and has not looped
					pose->RootMotion.Translation = newRootTranslation - previousRootTranslation;
					pose->RootMotion.Rotation = glm::conjugate(previousRootRotation) * newRootRotation;
				}
				else
				{
					// Animation playing backwards, and has looped
					pose->RootMotion.Translation = -previousRootTranslation + newRootTranslation - m_RootTranslationEnd;
					pose->RootMotion.Rotation = glm::conjugate(previousRootRotation) * glm::conjugate(m_RootRotationEnd) * newRootRotation;
				}
			}

			m_PreviousAnimationTimePos = m_AnimationTimePos;
		}
		pose->AnimationTimePos = m_AnimationTimePos;
		if (auto absPlaybackSpeed = fabs(*in_PlaybackSpeed); absPlaybackSpeed > 0.0001f)
		{
			pose->AnimationDuration = animationDuration / absPlaybackSpeed;
		}
		else
		{
			// kind-of doesn't matter what duration we return here.
			// if playback speed is zero, the animation isnt going to progress anyway
			pose->AnimationDuration = animationDuration;
		}

		return 0.0f;
	}


	void AnimationPlayer::SetAnimationTimePos(float timePos)
	{
		HZ_CORE_ASSERT(timePos >= 0.0f && timePos <= 1.0f, "Animation time position must be in range [0,1]!");
		m_PreviousAnimationTimePos = timePos;
		m_AnimationTimePos = timePos;
		m_IsFinished = false;

		// Sample at new time position to set root position
		// (so for next sample, root motion will be correct)
		if (m_Animation)
		{
			m_Context.seek(m_AnimationTimePos * m_Animation->GetDuration(), acl::sample_rounding_policy::none);
			if (m_TrackWriterOther)
			{
				m_Context.decompress_tracks(*m_TrackWriterOther);
				utils::Retarget(static_cast<Pose*>(m_PoseOther.getRawData())->GetBoneTransforms(), static_cast<Pose*>(out_Pose.getRawData())->GetBoneTransforms(), *m_Animation->GetSkeleton(), *m_Skeleton, *m_BoneMap);
			}
			else
			{
				m_Context.decompress_tracks(m_TrackWriter);
			}
		}
	}


	SampleAnimation::SampleAnimation(const char* dbgName, UUID id, uint32_t poseSize)
	: NodeProcessor(dbgName, id)
	, out_Pose(GetPoseValue(poseSize))
	, m_TrackWriter(static_cast<Pose*>(out_Pose.getRawData()))
	{
		EndpointUtilities::RegisterEndpoints(this);
	}


	void SampleAnimation::Init(const Skeleton* skeleton)
	{
		EndpointUtilities::InitializeInputs(this);
		m_PreviousAnimation = 0;
		m_Animation = nullptr;
		m_Skeleton = skeleton;

		// Initialise pose to skeleton rest pose
		// This is important because sampling from animation data will only populate the bones that were animated
		utils::SetPoseToSkeletonRestPose(static_cast<Pose*>(out_Pose.getRawData()), m_Skeleton);

		Process(0.0f);
	}


	float SampleAnimation::Process(float timestep)
	{
		HZ_PROFILE_FUNC();

		Pose* pose = static_cast<Pose*>(out_Pose.getRawData());
		auto* poseBoneTransforms = pose->GetBoneTransforms();

		if (m_PreviousAnimation != *in_Animation)
		{
			if (auto animationAsset = AssetManager::GetAsset<AnimationAsset>(*in_Animation); animationAsset)
			{
				m_Animation = animationAsset->GetAnimation();
			}
			if (m_Animation)
			{
				// Reset pose to skeleton rest pose
				// This is important because sampling from animation data will only populate the bones that were animated
				utils::SetPoseToSkeletonRestPose(static_cast<Pose*>(out_Pose.getRawData()), m_Skeleton);

				m_Context.initialize(*static_cast<const acl::compressed_tracks*>(m_Animation->GetData()));
				pose->AnimationDuration = m_Animation->GetDuration();

				if (m_Animation->GetSkeleton() != m_Skeleton)
				{
					m_BoneMap = utils::GetBoneMap(m_Animation->GetSkeleton(), m_Skeleton);
					m_PoseOther = GetPoseValue(m_Animation->GetSkeleton()->GetNumBones());
					utils::SetPoseToSkeletonRestPose(static_cast<Pose*>(m_PoseOther.getRawData()), m_Animation->GetSkeleton());
					m_TrackWriterOther = std::make_unique<PoseTrackWriter>(static_cast<Pose*>(m_PoseOther.getRawData()));
				}
				else
				{
					m_TrackWriterOther.reset();
				}
			}
			m_PreviousAnimation = *in_Animation;
		}

		float timePos = glm::clamp(*in_Ratio, 0.0f, 1.0f);
		if (m_Animation)
		{
			m_Context.seek(timePos * pose->AnimationDuration, acl::sample_rounding_policy::none);
			if (m_TrackWriterOther)
			{
				m_Context.decompress_tracks(*m_TrackWriterOther);
				utils::Retarget(static_cast<Pose*>(m_PoseOther.getRawData())->GetBoneTransforms(), poseBoneTransforms, *m_Animation->GetSkeleton(), *m_Skeleton, *m_BoneMap);
			}
			else
			{
				m_Context.decompress_tracks(m_TrackWriter);
			}
		}
		pose->AnimationTimePos = timePos;
		return 0.0f;
	}

} // namespace Hazel::AnimationGraph

