#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Utilities/AnimationUtils.h"

#include "Hazel/Script/ScriptGlue/Types/Transform.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	void TransformComponent_GetTranslation(uint64_t entityID, glm::vec3* outTranslation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		*outTranslation = entity.GetComponent<TransformComponent>().Translation;
	}


	void TransformComponent_SetTranslation(uint64_t entityID, glm::vec3* inTranslation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (inTranslation == nullptr)
		{
			ErrorWithTrace("Attempting to set null translation for entity '{}'", entity.Name());
			return;
		}

		// Setting translation always "teleports" the entity to the new location.
		// If you want to move it via physics, then use the appropriate method on the physics component.
		// For example:  RigidBodyComponent_AddForce(), CharacterControllerComponent_Move() etc.
		entity.GetComponent<TransformComponent>().Translation = *inTranslation;
		TeleportPhysicsBody(entity);
	}


	void TransformComponent_GetRotation(uint64_t entityID, glm::vec3* outRotation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		*outRotation = entity.GetComponent<TransformComponent>().GetRotationEuler();
	}


	void TransformComponent_SetRotation(uint64_t entityID, glm::vec3* inRotation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (inRotation == nullptr)
		{
			ErrorWithTrace("Attempting to set null rotation for entity '{}'!", entity.Name());
			return;
		}

		auto& tc = entity.GetComponent<TransformComponent>();
		glm::quat rotation = tc.GetRotation();

		// Setting translation always "teleports" the entity to the orientation.
		// If you want to move it via physics, then use the appropriate method on the physics component.
		// For example:  RigidBodyComponent_AddTorque(), CharacterControllerComponent_Move() etc.
		tc.SetRotationEuler(*inRotation);
		TeleportPhysicsBody(entity);

		Utils::ReorientAnimation(entity, rotation, tc.GetRotation());
	}


	void TransformComponent_GetTransform(uint64_t entityID, Transform* outTransform)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		const auto& tc = entity.GetComponent<TransformComponent>();
		outTransform->Translation = tc.Translation;
		outTransform->Rotation = tc.GetRotationEuler();
		outTransform->Scale = tc.Scale;
	}


	void TransformComponent_SetTransform(uint64_t entityID, Transform* inTransform)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (inTransform == nullptr)
		{
			ErrorWithTrace("Attempting to set a null transform for entity '{}'", entity.Name());
			return;
		}

		auto& tc = entity.GetComponent<TransformComponent>();
		// call TransformComponent_Set... methods so that SetTransform(transform) behaves the same way as
		// setting individual components.
		TransformComponent_SetTranslation(entityID, &inTransform->Translation);
		TransformComponent_SetRotation(entityID, &inTransform->Rotation);
		tc.Scale = inTransform->Scale;
	}


	void TransformComponent_GetWorldSpaceTransform(uint64_t entityID, Transform* outTransform)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();

		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		const auto& wt = scene->GetWorldSpaceTransform(entity);
		outTransform->Translation = wt.Translation;
		outTransform->Rotation = wt.GetRotationEuler();
		outTransform->Scale = wt.Scale;
	}


	void TransformComponent_SetWorldSpaceTransform(uint64_t entityID, Transform* inTransform)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();

		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (inTransform == nullptr)
		{
			ErrorWithTrace("Attempting to set a null transform for entity '{}'", entity.Name());
			return;
		}

		// Setting translation always "teleports" the entity to the new location.
		// If you want to move it via physics, then use the appropriate method on the physics component.
		// For example:  RigidBodyComponent_AddForce(), CharacterControllerComponent_Move() etc.
		auto worldTC = scene->GetWorldSpaceTransform(entity);
		worldTC.Translation = inTransform->Translation;
		worldTC.SetRotationEuler(inTransform->Rotation);
		worldTC.Scale = inTransform->Scale;
		scene->SetWorldSpaceTransform(entity, worldTC);
		TeleportPhysicsBody(entity);
	}


	void TransformComponent_GetRotationQuat(uint64_t entityID, glm::quat* outRotation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		*outRotation = entity.GetComponent<TransformComponent>().GetRotation();
	}


	void TransformComponent_SetRotationQuat(uint64_t entityID, glm::quat* inRotation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (inRotation == nullptr)
		{
			ErrorWithTrace("Attempting to set null rotation for entity '{}'!", entity.Name());
			return;
		}

		auto& tc = entity.GetComponent<TransformComponent>();
		glm::quat rotation = tc.GetRotation();

		// Setting translation always "teleports" the entity to the orientation.
		// If you want to move it via physics, then use the appropriate method on the physics component.
		// For example:  RigidBodyComponent_AddTorque(), CharacterControllerComponent_Move() etc.
		tc.SetRotation(*inRotation);
		TeleportPhysicsBody(entity);

		Utils::ReorientAnimation(entity, rotation, tc.GetRotation());
	}


	void TransformComponent_GetScale(uint64_t entityID, glm::vec3* outScale)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		*outScale = entity.GetComponent<TransformComponent>().Scale;
	}


	void TransformComponent_SetScale(uint64_t entityID, glm::vec3* inScale)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (!entity)
			return;

		if (inScale == nullptr)
		{
			ErrorWithTrace("Attempting to set null scale for entity '{}'!", entity.Name());
			return;
		}

		entity.GetComponent<TransformComponent>().Scale = *inScale;
	}


	void TransformComponent_GetTransformMatrix(uint64_t entityID, glm::mat4* outTransform)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		*outTransform = entity.Transform().GetTransform();
	}


	void TransformComponent_SetTransformMatrix(uint64_t entityID, glm::mat4* inTransform)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		auto& tc = entity.GetComponent<TransformComponent>();
		glm::quat rotation = tc.GetRotation();

		tc.SetTransform(*inTransform);

		TeleportPhysicsBody(entity);
		Utils::ReorientAnimation(entity, rotation, tc.GetRotation());
	}


	void TransformComponent_GetWorldTranslation(uint64_t entityID, glm::vec3* outTranslation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		*outTranslation = scene->GetWorldSpaceTransform(entity).Translation;
	}


	void TransformComponent_SetWorldTranslation(uint64_t entityID, glm::vec3* inTranslation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (inTranslation == nullptr)
		{
			ErrorWithTrace("Attempting to set null translation for entity '{}'", entity.Name());
			return;
		}

		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		auto worldTC = scene->GetWorldSpaceTransform(entity);
		worldTC.Translation = *inTranslation;

		// Setting translation always "teleports" the entity to the new location.
		// If you want to move it via physics, then use the appropriate method on the physics component.
		// For example:  RigidBodyComponent_AddForce(), CharacterControllerComponent_Move() etc.
		scene->SetWorldSpaceTransform(entity, worldTC);
		TeleportPhysicsBody(entity);
	}


	void TransformComponent_GetWorldRotation(uint64_t entityID, glm::vec3* outRotation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		*outRotation = scene->GetWorldSpaceTransform(entity).GetRotationEuler();
	}


	void TransformComponent_SetWorldRotation(uint64_t entityID, glm::vec3* inRotation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (inRotation == nullptr)
		{
			ErrorWithTrace("Attempting to set null rotation for entity '{}'!", entity.Name());
			return;
		}

		auto& tc = entity.GetComponent<TransformComponent>();
		glm::quat rotation = tc.GetRotation();

		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		auto worldTC = scene->GetWorldSpaceTransform(entity);
		worldTC.SetRotationEuler(*inRotation);
		scene->SetWorldSpaceTransform(entity, worldTC);

		TeleportPhysicsBody(entity);
		Utils::ReorientAnimation(entity, rotation, tc.GetRotation());
	}


	void TransformComponent_GetWorldRotationQuat(uint64_t entityID, glm::quat* outRotation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		*outRotation = scene->GetWorldSpaceTransform(entity).GetRotation();
	}


	void TransformComponent_SetWorldRotationQuat(uint64_t entityID, glm::quat* inRotation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (inRotation == nullptr)
		{
			ErrorWithTrace("Attempting to set null rotation for entity '{}'!", entity.Name());
			return;
		}

		auto& tc = entity.GetComponent<TransformComponent>();
		glm::quat rotation = tc.GetRotation();

		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		auto worldTC = scene->GetWorldSpaceTransform(entity);
		worldTC.SetRotation(*inRotation);
		scene->SetWorldSpaceTransform(entity, worldTC);

		TeleportPhysicsBody(entity);
		Utils::ReorientAnimation(entity, rotation, tc.GetRotation());
	}


	void TransformComponent_GetWorldScale(uint64_t entityID, glm::vec3* outScale)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		*outScale = scene->GetWorldSpaceTransform(entity).Scale;
	}


	void TransformComponent_SetWorldScale(uint64_t entityID, glm::vec3* inScale)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (inScale == nullptr)
		{
			ErrorWithTrace("Attempting to set null scale for entity '{}'", entity.Name());
			return;
		}

		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		auto worldTC = scene->GetWorldSpaceTransform(entity);
		worldTC.Scale = *inScale;
		scene->SetWorldSpaceTransform(entity, worldTC);
	}


	void TransformComponent_GetWorldTransformMatrix(uint64_t entityID, glm::mat4* outTransform)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		*outTransform = scene->GetWorldSpaceTransform(entity).GetTransform();
	}


	void TransformComponent_SetWorldTransformMatrix(uint64_t entityID, glm::mat4* inTransform)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		auto& tc = entity.GetComponent<TransformComponent>();
		glm::quat rotation = tc.GetRotation();

		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		auto worldTC = scene->GetWorldSpaceTransform(entity);
		worldTC.SetTransform(*inTransform);
		scene->SetWorldSpaceTransform(entity, worldTC);

		TeleportPhysicsBody(entity);
		Utils::ReorientAnimation(entity, rotation, tc.GetRotation());
	}
}
