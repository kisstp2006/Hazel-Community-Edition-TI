#include "hzpch.h"
#include "StateMachineNodes.h"

#include "Hazel/Animation/Animation.h"
#include "Hazel/Animation/BlendUtils.h"
#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Debug/Profiler.h"

#include <glm/common.hpp>
#include <glm/ext/quaternion_common.hpp>

namespace Hazel::AnimationGraph {

	namespace utils = Utils::Animation;

	TransitionGraph::TransitionGraph(std::string_view dbgName, UUID id)
	: Graph(dbgName, id)
	{
		out_Transition.AddDestination(std::make_shared<InputEvent>([&](Identifier)
		{
			m_Transition.SetDirty();
		}));

		AddOutEvent(IDs::Transition, out_Transition);
	}

	bool TransitionGraph::ShouldTransition(const StateBase* sourceState, const StateBase* destinationState)
	{
		Process(0.0f);

		bool autoTransition = EndpointOutputStreams.InValue(IDs::Auto).getBool();
		if (autoTransition)
		{
			if (sourceState->GetAnimationTimePos() >= 1.0f - (GetTransitionDuration() / sourceState->GetAnimationDuration()))
			{
				// auto transition is enabled and source state is within transition duration of end
				return true;
			}
		}

		return m_Transition.CheckAndResetIfDirty();
	}


	TransitionNode::TransitionNode(std::string_view dbgName, UUID id, uint32_t poseSize) : StateMachineNodeProcessor(dbgName, id, poseSize)
	{
		EndpointUtilities::RegisterEndpoints(this);
	}


	void TransitionNode::Init(const Skeleton* skeleton)
	{
		HZ_CORE_ASSERT(m_TransitionGraph, "No transition graph set!");
		EndpointUtilities::InitializeInputs(this);
		m_TransitionGraph->Init(skeleton);
	}


	float TransitionNode::Process(float timestep)
	{
		HZ_PROFILE_FUNC();
		HZ_CORE_ASSERT(m_SourceState, "No source state set");
		HZ_CORE_ASSERT(m_DestinationState, "No target state set");

		// Code below does not support negative timesteps and it doesn't make sense anyway.
		// If the graph was playing backwards, you'd need to be on a different transition (e.g. with negated transition criteria)
		HZ_CORE_ASSERT(timestep >= 0.0f, "Timestep must be non-negative!");

		// If update goes beyond end of transition, then we need to change the current node
		// to the target node.
		// We also need to set the update value to the remainder of the update value.
		// (e.g. if the transition is 0.5 seconds long, and the update value is 0.7, then
		// we need to set the update value to 0.2)
		m_TransitionTime += timestep;
		if (m_TransitionTime >= m_Duration)
		{
			m_Parent->SetCurrentState(m_DestinationState);
			timestep -= m_Duration - (m_TransitionTime - timestep);
			return glm::max(0.0f, timestep);
		}

		HZ_CORE_ASSERT(m_Duration > 0.0f); // A transition with zero m_Duration is OK.  However, previous code should have earlied out. Check it.

		float blendWeight = m_TransitionTime / m_Duration;
		if (m_IsSynchronized)
		{
			float blendedDuration = ((1.0f - blendWeight) * m_SourceState->GetAnimationDuration()) + (blendWeight * m_DestinationState->GetAnimationDuration());
			HZ_CORE_ASSERT(blendedDuration > utils::BlendEpsilon, "Blended transition duration must be greater than zero!");
			m_SourceState->ProcessGraph(timestep * m_SourceState->GetAnimationDuration() / blendedDuration);
			m_DestinationState->ProcessGraph(timestep * m_DestinationState->GetAnimationDuration() / blendedDuration);
		}
		else
		{
			m_SourceState->ProcessGraph(timestep);
			m_DestinationState->ProcessGraph(timestep);
		}

		Blend(m_SourceState->GetPose(), m_DestinationState->GetPose(), blendWeight);

		return 0.0f;
	}


	float TransitionNode::GetAnimationDuration() const
	{
		return m_Duration;
	}


	float TransitionNode::GetAnimationTimePos() const
	{
		return m_Duration < utils::BlendEpsilon ? 0.0f : m_TransitionTime / m_Duration;
	}


	void TransitionNode::SetAnimationTimePos(float timePos)
	{
		HZ_CORE_ASSERT(timePos >= 0.0f && timePos <= 1.0f, "Animation time position must be in range [0,1]!");
		m_TransitionTime = timePos * m_Duration;
	}


	void TransitionNode::Blend(const choc::value::ValueView source, const choc::value::ValueView destination, float w)
	{
		const Pose* poseA = static_cast<const Pose*>(source.getRawData());
		const Pose* poseB = static_cast<const Pose*>(destination.getRawData());

		Pose* result = static_cast<Pose*>(out_Pose.getRawData());

		Utils::Animation::BlendBoneTransforms(poseA, poseB, w, result);
		Utils::Animation::BlendRootMotion(poseA, poseB, w, result);

		result->AnimationDuration = glm::mix(poseA->AnimationDuration, poseB->AnimationDuration, w);
		result->AnimationTimePos = glm::mix(poseA->AnimationTimePos, poseB->AnimationTimePos, w);
	}


	bool TransitionNode::ShouldTransition()
	{
		HZ_PROFILE_FUNC();
		HZ_CORE_ASSERT(m_TransitionGraph, "No transition graph set!");

		return m_TransitionGraph->ShouldTransition(m_SourceState, m_DestinationState);
	}


	void TransitionNode::BeginTransition()
	{
		m_TransitionTime = 0.0f;
		m_Duration = m_TransitionGraph->GetTransitionDuration();
		m_IsSynchronized = m_TransitionGraph->IsSynchronized();

		if (m_IsSynchronized)
		{
			// ensure destination state pose is initialised, otherwise later initialisation will overwrite SetAnimationTimePos
			m_DestinationState->ProcessGraph(0.0f);

			// sync destination state to same position as source state
			m_DestinationState->SetAnimationTimePos(m_SourceState->GetAnimationTimePos());
		}
		else
		{
			// not synchronized -> start destination state from beginning.
			m_DestinationState->SetAnimationTimePos(0.0f);
		}
	}


	StateMachine::StateMachine(std::string_view dbgName, UUID id, uint32_t poseSize) : StateBase(dbgName, id, poseSize)
	{
		EndpointUtilities::RegisterEndpoints(this);
	}


	void StateMachine::Init(const Skeleton* skeleton)
	{
		EndpointUtilities::InitializeInputs(this);

		m_CurrentState = m_States.front().get();
		for (auto& transition : m_Transitions)
		{
			transition->Init(skeleton);
		}

		for (auto& state : m_States)
		{
			state->Init(skeleton);
		}

		m_CurrentState->Process(0.0f);
	}


	float StateMachine::Process(float timestep)
	{
		HZ_PROFILE_FUNC();

		// Check for transition out of this state machine
		for (const auto& transition : m_Transitions)
		{
			if (transition->ShouldTransition())
			{
				transition->BeginTransition();
				m_Parent->SetCurrentState(transition.get());
				return timestep;
			}
		}

		return ProcessGraph(timestep);
	}


	float StateMachine::ProcessGraph(float timestep)
	{
		while (timestep > 0.0f)
		{
			HZ_CORE_ASSERT(m_CurrentState, "No current state set");

			timestep = m_CurrentState->Process(timestep);
		}

		// TODO: Can copying pose here be avoided?
		out_Pose = m_CurrentState->GetPose();
		return timestep;
	}


	float StateMachine::GetAnimationDuration() const
	{
		return m_CurrentState->GetAnimationDuration();
	}


	float StateMachine::GetAnimationTimePos() const
	{
		return m_CurrentState->GetAnimationTimePos();
	}


	void StateMachine::SetAnimationTimePos(float timePos)
	{
		m_CurrentState->SetAnimationTimePos(timePos);
	}


	void StateMachine::SetCurrentState(StateMachineNodeProcessor* node)
	{
		m_CurrentState = node;
	}


	State::State(std::string_view dbgName, UUID id, uint32_t poseSize) : StateBase(dbgName, id, poseSize)
	{
		EndpointUtilities::RegisterEndpoints(this);
	}


	void State::Init(const Skeleton* skeleton)
	{
		HZ_CORE_ASSERT(m_AnimationGraph, "No animation graph set");
		EndpointUtilities::InitializeInputs(this);
		for (auto& transition : m_Transitions)
		{
			transition->Init(skeleton);
		}
		m_AnimationGraph->Init();
	}


	float State::Process(float timestep)
	{
		HZ_PROFILE_FUNC();
		HZ_CORE_ASSERT(m_AnimationGraph, "No animation graph set");

		// Check for transition out of this state
		for (const auto& transition : m_Transitions)
		{
			if (transition->ShouldTransition())
			{
				transition->BeginTransition();
				m_Parent->SetCurrentState(transition.get());
				return timestep;
			}
		}

		return ProcessGraph(timestep);
	}


	float State::ProcessGraph(float timestep)
	{
		// Evaluate pose for this state
		timestep = m_AnimationGraph->Process(timestep);

		// TODO: Can copying pose here be avoided?
		out_Pose = m_AnimationGraph->EndpointOutputStreams.InValue(IDs::Pose);
		return timestep;
	}


	float State::GetAnimationDuration() const
	{
		return m_AnimationGraph->GetAnimationDuration();
	}


	float State::GetAnimationTimePos() const
	{
		return m_AnimationGraph->GetAnimationTimePos();
	}


	void State::SetAnimationTimePos(float timePos)
	{
		m_AnimationGraph->SetAnimationTimePos(timePos);
	}


	QuickState::QuickState(std::string_view dbgName, UUID id, uint32_t poseSize)
	: StateBase(dbgName, id, poseSize)
	, m_TrackWriter(static_cast<Pose*>(out_Pose.getRawData()))
	{
		EndpointUtilities::RegisterEndpoints(this);
	}


	float QuickState::Process(float timestep)
	{
		HZ_PROFILE_FUNC();

		// Check for transition out of this state
		for (const auto& transition : m_Transitions)
		{
			if (transition->ShouldTransition())
			{
				transition->BeginTransition();
				m_Parent->SetCurrentState(transition.get());
				return timestep;
			}
		}

		return ProcessGraph(timestep);
	}


	float QuickState::ProcessGraph(float timestep)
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
				m_RootTranslationEnd = m_Animation->GetRootTranslationEnd();
				m_RootRotationEnd = m_Animation->GetRootRotationEnd();
				pose->AnimationDuration = m_Animation->GetDuration();

				m_Context.seek(m_AnimationTimePos * pose->AnimationDuration, acl::sample_rounding_policy::none);

				// set up track writer for new animation, and sample at current time position
				// this ensures that "previous" root position will be correct when we start playing the new animation
				if (m_Animation->GetSkeleton() != m_Skeleton)
				{
					m_BoneMap = utils::GetBoneMap(m_Animation->GetSkeleton(), m_Skeleton);
					m_PoseOther = GetPoseValue(m_Animation->GetSkeleton()->GetNumBones());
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
			m_AnimationTimePos = 0.0f;
			m_PreviousAnimationTimePos = m_AnimationTimePos;
			m_PreviousAnimation = *in_Animation;
		}

		if (m_Animation)
		{
			glm::vec3 previousRootTranslation = poseBoneTransforms[0].Translation;
			glm::quat previousRootRotation = poseBoneTransforms[0].Rotation;

			// m_UpdateValue is in seconds, and needs to be normalized to the animation duration
			HZ_CORE_ASSERT(m_Animation->GetDuration() > 0.0f, "Animation duration must be greater than zero"); // Duration > 0 is ensured on animation load.  Go check that code.
			m_AnimationTimePos += timestep / m_Animation->GetDuration();
			m_AnimationTimePos -= floorf(m_AnimationTimePos);

			m_Context.seek(m_AnimationTimePos * pose->AnimationDuration, acl::sample_rounding_policy::none);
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

			m_PreviousAnimationTimePos = m_AnimationTimePos;
		}
		pose->AnimationTimePos = m_AnimationTimePos;
		return 0.0f;
	}


	float QuickState::GetAnimationDuration() const
	{
		return m_Animation ? m_Animation->GetDuration() : 0.0f;
	}


	float QuickState::GetAnimationTimePos() const
	{
		return m_AnimationTimePos;
	}


	void QuickState::SetAnimationTimePos(float timePos)
	{
		HZ_CORE_ASSERT(timePos >= 0.0f && timePos <= 1.0f, "Animation time position must be between 0 and 1");
		m_PreviousAnimationTimePos = timePos;
		m_AnimationTimePos = timePos;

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


	void QuickState::Init(const Skeleton* skeleton)
	{
		EndpointUtilities::InitializeInputs(this);
		m_PreviousAnimation = 0;
		m_AnimationTimePos = 0.0f;
		m_PreviousAnimationTimePos = m_AnimationTimePos;
		m_Animation = nullptr;
		m_Skeleton = skeleton;

		// Initialise pose to skeleton rest pose
		// This is important because sampling from animation data will only populate the bones that were animated
		utils::SetPoseToSkeletonRestPose(static_cast<Pose*>(out_Pose.getRawData()), m_Skeleton);

		for (auto& transition : m_Transitions)
		{
			transition->Init(skeleton);
		}
	}

} // namespace Hazle::AnimationGraph
