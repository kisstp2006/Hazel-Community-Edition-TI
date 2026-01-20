#pragma once

#include "Hazel/Animation/NodeDescriptor.h"
#include "Hazel/Animation/NodeProcessor.h"

#include <glm/vec3.hpp>

namespace Hazel::AnimationGraph {

	struct AimIK final : public NodeProcessor
	{
		AimIK(const char* dbgName, UUID id, uint32_t poseSize);

		void Init(const Skeleton* skeleton) override;
		float Process(float timestemp) override;

		// WARNING: changing the names of these variables will break saved graphs
		Pose* in_Pose = nullptr;
		glm::vec3* in_Target = &DefaultTarget;         // target (model space) to aim at
		Bone* in_Bone = &DefaultBone;
		glm::vec3* in_AimOffset = &DefaultAimOffset;   // offset (bone local space) from bone of point that should be aimed at target.  e.g this could be the tip of a weapon.
		glm::vec3* in_AimAxis = &DefaultAimAxis;       // AimIK seeks to aim this vector (bone local space) at the target.
		glm::vec3* in_PoleVector = &DefaultPoleVector; // Pole vector to rotate around
		int* in_ChainLength = &DefaultChainLength;     // Number of bones in the IK chain.  1 = just the bone specified by Bone, 2 = Bone and its parent, 3 = Bone, its parent, and its grandparent, etc.
		float* in_ChainFactor = &DefaultChainFactor;   // Controls how much of the rotation needed to aim at target is transferred along the IK chain. 0 = nothing is transferred (effectively same as having chain length = 1), 1 = everything is transferred to the root of the chain)

		inline static glm::vec3 DefaultTarget = { 0.0f, 0.0f, 0.0f };
		inline static Bone DefaultBone;
		inline static glm::vec3 DefaultAimOffset = { 0.0f, 0.0f, 0.0f };
		inline static glm::vec3 DefaultAimAxis = { 0.0f, 0.0f, 1.0f };
		inline static float DefaultTwistDegrees = 0.0f;
		inline static glm::vec3 DefaultPoleVector = { 0.0f, 1.0f, 0.0f };
		inline static int DefaultChainLength = 1;
		inline static float DefaultChainFactor = 0.5f;

		choc::value::Value out_Pose;

	private:
		const Skeleton* m_Skeleton = nullptr;
	};


	struct LimbIK final : public NodeProcessor
	{
		LimbIK(const char* dbgName, UUID id, uint32_t poseSize);

		void Init(const Skeleton* skeleton) override;
		float Process(float timestemp) override;

		// WARNING: changing the names of these variables will break saved graphs
		Pose* in_Pose = nullptr;
		glm::vec3* in_Target = &DefaultTarget;         // target (model space) to aim at
		Bone* in_Bone = &DefaultBone;                   // Which bone to endeavour to move to the target
		int* in_ChainLength = &DefaultChainLength;     // Number of bones in the IK chain.  1 = just the bone specified by Bone, 2 = Bone and its parent, 3 = Bone, its parent, and its grandparent, etc.

		inline static glm::vec3 DefaultTarget = { 0.0f, 0.0f, 0.0f };
		inline static Bone DefaultBone;
		inline static int DefaultChainLength = 1;

		choc::value::Value out_Pose;

	private:
		const Skeleton* m_Skeleton = nullptr;
		uint32_t m_PreviousBoneIndex = Skeleton::NullIndex;
		uint32_t m_ChainLength = 0;                 // number of joints in the chain = in_ChainLength (bones) + 1
		std::vector<uint32_t> m_BoneIndices;        // indices of bones at each joint.  Last 2 joints are tip and tail of end-effector bone
		std::vector<float> m_BoneLengths;           // lengths of bones in the chain
		std::vector<glm::vec3> m_BoneTranslations;  // positions (model space) of joints in the chain

		static constexpr uint32_t m_MaxIterations = 15;
		static constexpr float m_ConvergenceThreshold = 0.00001f;
	};

} // namespace Hazel::AnimationGraph


DESCRIBE_NODE(Hazel::AnimationGraph::AimIK,
	NODE_INPUTS(
		&Hazel::AnimationGraph::AimIK::in_Pose,
		&Hazel::AnimationGraph::AimIK::in_Target,
		&Hazel::AnimationGraph::AimIK::in_Bone,
		&Hazel::AnimationGraph::AimIK::in_AimOffset,
		&Hazel::AnimationGraph::AimIK::in_AimAxis,
		&Hazel::AnimationGraph::AimIK::in_PoleVector,
		&Hazel::AnimationGraph::AimIK::in_ChainLength,
		&Hazel::AnimationGraph::AimIK::in_ChainFactor
	),
	NODE_OUTPUTS(
		&Hazel::AnimationGraph::AimIK::out_Pose)
);

DESCRIBE_NODE(Hazel::AnimationGraph::LimbIK,
	NODE_INPUTS(
		&Hazel::AnimationGraph::LimbIK::in_Pose,
		&Hazel::AnimationGraph::LimbIK::in_Target,
		&Hazel::AnimationGraph::LimbIK::in_Bone,
		&Hazel::AnimationGraph::LimbIK::in_ChainLength
	),
	NODE_OUTPUTS(
		&Hazel::AnimationGraph::LimbIK::out_Pose)
);
