#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Coral::Bool32 CharacterControllerComponent_GetIsGravityEnabled(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return false;
		}

		return controller->IsGravityEnabled();
	}

	void CharacterControllerComponent_SetIsGravityEnabled(uint64_t entityID, Coral::Bool32 enabled)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return;
		}

		controller->SetGravityEnabled(enabled);
	}

	float CharacterControllerComponent_GetSlopeLimit(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());
		return entity.GetComponent<CharacterControllerComponent>().SlopeLimitDeg;
	}

	void CharacterControllerComponent_SetSlopeLimit(uint64_t entityID, float slopeLimit)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return;
		}

		auto slopeLimitClamped = glm::clamp(slopeLimit, 0.0f, 90.0f);
		entity.GetComponent<CharacterControllerComponent>().SlopeLimitDeg = slopeLimitClamped;
		controller->SetSlopeLimit(slopeLimitClamped);
	}

	float CharacterControllerComponent_GetStepOffset(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());
		return entity.GetComponent<CharacterControllerComponent>().StepOffset;
	}

	void CharacterControllerComponent_SetStepOffset(uint64_t entityID, float stepOffset)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return;
		}

		entity.GetComponent<CharacterControllerComponent>().StepOffset = stepOffset;
		controller->SetStepOffset(stepOffset);
	}

	void CharacterControllerComponent_SetTranslation(uint64_t entityID, glm::vec3* inTranslation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return;
		}

		if (inTranslation == nullptr)
		{
			ErrorWithTrace("Cannot set CharacterControllerComponent translation to a null vector!");
			return;
		}

		controller->SetTranslation(*inTranslation);
	}

	void CharacterControllerComponent_SetRotation(uint64_t entityID, glm::quat* inRotation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return;
		}

		if (inRotation == nullptr)
		{
			ErrorWithTrace("Cannot set CharacterControllerComponent rotation to a null quaternion!");
			return;
		}

		controller->SetRotation(*inRotation);
	}

	void CharacterControllerComponent_Move(uint64_t entityID, glm::vec3* inDisplacement)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return;
		}

		if (inDisplacement == nullptr)
		{
			ErrorWithTrace("Cannot move CharacterControllerComponent by a null displacement!");
			return;
		}

		controller->Move(*inDisplacement);
	}

	void CharacterControllerComponent_Rotate(uint64_t entityID, glm::quat* inRotation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return;
		}

		if (inRotation == nullptr)
		{
			ErrorWithTrace("Cannot rotate CharacterControllerComponent by a null rotation!");
			return;
		}

		controller->Rotate(*inRotation);
	}

	void CharacterControllerComponent_Jump(uint64_t entityID, float jumpPower)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return;
		}

		controller->Jump(jumpPower);
	}

	void CharacterControllerComponent_GetLinearVelocity(uint64_t entityID, glm::vec3* outVelocity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return;
		}

		*outVelocity = controller->GetLinearVelocity();
	}

	void CharacterControllerComponent_SetLinearVelocity(uint64_t entityID, glm::vec3* inVelocity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return;
		}

		controller->SetLinearVelocity(*inVelocity);
	}

	void CharacterControllerComponent_GetAngularVelocity(uint64_t entityID, glm::vec3* outAngularVelocity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());
		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return;
		}
		*outAngularVelocity = controller->GetAngularVelocity();
	}

	void CharacterControllerComponent_SetAngularVelocity(uint64_t entityID, glm::vec3* inAngularVelocity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());
		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return;
		}
		controller->SetAngularVelocity(*inAngularVelocity);
	}

	bool CharacterControllerComponent_IsGrounded(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return false;
		}

		return controller->IsGrounded();
	}

	ECollisionFlags CharacterControllerComponent_GetCollisionFlags(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CharacterControllerComponent>());

		auto controller = GetPhysicsController(entity);
		if (!controller)
		{
			ErrorWithTrace("Could not find CharacterController for entity '{}'!", entity.Name());
			return ECollisionFlags::None;
		}

		return controller->GetCollisionFlags();
	}
}
