#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Physics/PhysicsLayer.h"
#include "Hazel/Physics/PhysicsTypes.h"

#include <Coral/Type.hpp>

#include <glm/glm.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	void RigidBodyComponent_AddForce(uint64_t entityID, glm::vec3* inForce, EForceMode forceMode)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);

		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->AddForce(*inForce, forceMode);
	}

	void RigidBodyComponent_AddForceAtLocation(uint64_t entityID, glm::vec3* inForce, glm::vec3* inLocation, EForceMode forceMode)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->AddForce(*inForce, *inLocation, forceMode);
	}

	void RigidBodyComponent_AddTorque(uint64_t entityID, glm::vec3* inTorque, EForceMode forceMode)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->AddTorque(*inTorque);
	}

	void RigidBodyComponent_GetLinearVelocity(uint64_t entityID, glm::vec3* outVelocity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		*outVelocity = rigidBody->GetLinearVelocity();
	}

	void RigidBodyComponent_SetLinearVelocity(uint64_t entityID, glm::vec3* inVelocity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		if (inVelocity == nullptr)
		{
			ErrorWithTrace("Cannot set linear velocity of RigidBody to null. Entity: '{}'", entity.Name());
			return;
		}

		rigidBody->SetLinearVelocity(*inVelocity);
	}

	void RigidBodyComponent_GetAngularVelocity(uint64_t entityID, glm::vec3* outVelocity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		*outVelocity = rigidBody->GetAngularVelocity();
	}

	void RigidBodyComponent_SetAngularVelocity(uint64_t entityID, glm::vec3* inVelocity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		if (inVelocity == nullptr)
		{
			ErrorWithTrace("Cannot set angular velocity to null for RigidBody '{}'", entity.Name());
			return;
		}

		rigidBody->SetAngularVelocity(*inVelocity);
	}

	float RigidBodyComponent_GetMaxLinearVelocity(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return 0.0f;
		}

		return rigidBody->GetMaxLinearVelocity();
	}

	void RigidBodyComponent_SetMaxLinearVelocity(uint64_t entityID, float maxVelocity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->SetMaxLinearVelocity(maxVelocity);
		rigidBody->GetEntity().GetComponent<RigidBodyComponent>().MaxLinearVelocity = maxVelocity;
	}

	float RigidBodyComponent_GetMaxAngularVelocity(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return 0.0f;
		}

		return rigidBody->GetMaxAngularVelocity();
	}

	void RigidBodyComponent_SetMaxAngularVelocity(uint64_t entityID, float maxVelocity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->SetMaxAngularVelocity(maxVelocity);
		rigidBody->GetEntity().GetComponent<RigidBodyComponent>().MaxAngularVelocity = maxVelocity;
	}

	float RigidBodyComponent_GetLinearDrag(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());
		return entity.GetComponent<RigidBodyComponent>().LinearDrag;
	}

	void RigidBodyComponent_SetLinearDrag(uint64_t entityID, float linearDrag)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->SetLinearDrag(linearDrag);

		entity.GetComponent<RigidBodyComponent>().LinearDrag = linearDrag;
	}

	float RigidBodyComponent_GetAngularDrag(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());
		return entity.GetComponent<RigidBodyComponent>().AngularDrag;
	}

	void RigidBodyComponent_SetAngularDrag(uint64_t entityID, float angularDrag)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->SetAngularDrag(angularDrag);

		entity.GetComponent<RigidBodyComponent>().AngularDrag = angularDrag;
	}

	void RigidBodyComponent_Rotate(uint64_t entityID, glm::vec3* inRotation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		auto rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Can't rotate RigidBody because entity {} doesn't have a RigidBody!", entity.Name());
			return;
		}

		if (inRotation == nullptr)
		{
			ErrorWithTrace("Cannot rotate by 'null' rotation!");
			return;
		}

		rigidBody->Rotate(*inRotation);
	}

	uint32_t RigidBodyComponent_GetLayer(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());
		return entity.GetComponent<RigidBodyComponent>().LayerID;
	}

	void RigidBodyComponent_SetLayer(uint64_t entityID, uint32_t layerID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		if (!PhysicsLayerManager::IsLayerValid(layerID))
		{
			ErrorWithTrace("Invalid layer ID '{}'!", layerID);
			return;
		}

		rigidBody->SetCollisionLayer(layerID);
		auto& component = entity.GetComponent<RigidBodyComponent>();
		component.LayerID = layerID;
	}

	Coral::String RigidBodyComponent_GetLayerName(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		const auto& component = entity.GetComponent<RigidBodyComponent>();

		if (!PhysicsLayerManager::IsLayerValid(component.LayerID))
		{
			ErrorWithTrace("Can't find a layer with ID '{0}'!", component.LayerID);
			return Coral::String();
		}

		const auto& layer = PhysicsLayerManager::GetLayer(component.LayerID);
		return Coral::String::New(layer.Name);
	}

	void RigidBodyComponent_SetLayerByName(uint64_t entityID, Coral::String inName)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);

		if (rigidBody == nullptr)
		{
			ErrorWithTrace("Failed to find physics body for entity {}", entity.Name());
			return;
		}

		if (inName == Coral::String())
		{
			ErrorWithTrace("Name is null!");
			return;
		}

		if (!PhysicsLayerManager::IsLayerValid(inName))
		{
			ErrorWithTrace("Invalid layer name '{0}'!", std::string(inName));
			return;
		}

		const auto& layer = PhysicsLayerManager::GetLayer(inName);

		rigidBody->SetCollisionLayer(layer.LayerID);

		auto& component = entity.GetComponent<RigidBodyComponent>();
		component.LayerID = layer.LayerID;
	}

	float RigidBodyComponent_GetMass(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return 0.0f;
		}

		return rigidBody->GetMass();
	}

	void RigidBodyComponent_SetMass(uint64_t entityID, float mass)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->SetMass(mass);
	}

	EBodyType RigidBodyComponent_GetBodyType(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());
		return entity.GetComponent<RigidBodyComponent>().BodyType;
	}

	void RigidBodyComponent_SetBodyType(uint64_t entityID, EBodyType type)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		auto& rigidbodyComponent = entity.GetComponent<RigidBodyComponent>();

		// Don't bother doing anything if the type hasn't changed. It can be very expensive to recreate bodies.
		if (rigidbodyComponent.BodyType == type)
			return;

		if (!rigidbodyComponent.EnableDynamicTypeChange)
		{
			ErrorWithTrace("Cannot change the body type of a RigidBody during runtime. Please check \"Enable Dynamic Type Change\" in the component properties for entity {}", entity.Name());
			return;
		}

		rigidbodyComponent.BodyType = type;

		auto physicsScene = Scene::GetScene(entity.GetSceneUUID())->GetPhysicsScene();
		physicsScene->SetBodyType(entity, type);
	}

	Coral::Bool32 RigidBodyComponent_IsTrigger(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return false;
		}

		return rigidBody->IsTrigger();
	}

	void RigidBodyComponent_SetTrigger(uint64_t entityID, Coral::Bool32 isTrigger)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->ChangeTriggerState(isTrigger);
	}

	void RigidBodyComponent_MoveKinematic(uint64_t entityID, glm::vec3* inTargetPosition, glm::vec3* inTargetRotation, float inDeltaSeconds)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		if (inTargetPosition == nullptr || inTargetRotation == nullptr)
		{
			ErrorWithTrace("targetPosition or targetRotation is null!");
			return;
		}

		rigidBody->MoveKinematic(*inTargetPosition, glm::quat(*inTargetRotation), inDeltaSeconds);
	}

	void RigidBodyComponent_SetAxisLock(uint64_t entityID, EActorAxis axis, Coral::Bool32 value, Coral::Bool32 forceWake)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->SetAxisLock(axis, value, forceWake);
	}

	Coral::Bool32 RigidBodyComponent_IsAxisLocked(uint64_t entityID, EActorAxis axis)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return false;
		}

		return rigidBody->IsAxisLocked(axis);
	}

	uint32_t RigidBodyComponent_GetLockedAxes(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return 0;
		}

		return static_cast<uint32_t>(rigidBody->GetLockedAxes());
	}

	Coral::Bool32 RigidBodyComponent_IsSleeping(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return false;
		}

		return rigidBody->IsSleeping();
	}

	void RigidBodyComponent_SetIsSleeping(uint64_t entityID, Coral::Bool32 isSleeping)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->SetSleepState(isSleeping);
	}

	Coral::Bool32 RigidBodyComponent_IsGravityEnabled(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return false;
		}

		return rigidBody->GetGravityEnabled();
	}

	void RigidBodyComponent_SetIsGravityEnabled(uint64_t entityID, Coral::Bool32 enabled)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->SetGravityEnabled(enabled);
	}

	void RigidBodyComponent_AddRadialImpulse(uint64_t entityID, glm::vec3* inOrigin, float radius, float strength, EFalloffMode falloff, Coral::Bool32 velocityChange)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBodyComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		if (!rigidBody)
		{
			ErrorWithTrace("Couldn't find RigidBody for entity '{}'", entity.Name());
			return;
		}

		rigidBody->AddRadialImpulse(*inOrigin, radius, strength, falloff, velocityChange);
	}
}
