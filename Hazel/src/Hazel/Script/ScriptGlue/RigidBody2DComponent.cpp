#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

#include <box2d/box2d.h>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	RigidBody2DComponent::Type RigidBody2DComponent_GetBodyType(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());
		return entity.GetComponent<RigidBody2DComponent>().BodyType;
	}

	void RigidBody2DComponent_SetBodyType(uint64_t entityID, RigidBody2DComponent::Type inType)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());
		entity.GetComponent<RigidBody2DComponent>().BodyType = inType;
	}

	void RigidBody2DComponent_GetTranslation(uint64_t entityID, glm::vec2* outTranslation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		const auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			*outTranslation = glm::vec2(0.0f);
			return;
		}

		b2Body* body = (b2Body*)component.RuntimeBody;
		const b2Vec2& translation = body->GetPosition();
		outTranslation->x = translation.x;
		outTranslation->y = translation.y;
	}

	void RigidBody2DComponent_SetTranslation(uint64_t entityID, glm::vec2* inTranslation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		const auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return;
		}

		b2Body* body = (b2Body*)component.RuntimeBody;
		body->SetTransform(b2Vec2(inTranslation->x, inTranslation->y), body->GetAngle());
	}

	float RigidBody2DComponent_GetRotation(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		const auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return 0.0f;
		}

		return ((b2Body*)component.RuntimeBody)->GetAngle();
	}

	void RigidBody2DComponent_SetRotation(uint64_t entityID, float rotation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		const auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return;
		}

		b2Body* body = (b2Body*)component.RuntimeBody;
		body->SetTransform(body->GetPosition(), rotation);
	}

	float RigidBody2DComponent_GetMass(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		const auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return 0.0f;
		}

		return ((b2Body*)component.RuntimeBody)->GetMass();
	}

	void RigidBody2DComponent_SetMass(uint64_t entityID, float mass)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return;
		}

		b2Body* body = (b2Body*)component.RuntimeBody;
		b2MassData massData;
		body->GetMassData(&massData);
		massData.mass = mass;
		body->SetMassData(&massData);

		component.Mass = mass;
	}

	void RigidBody2DComponent_GetLinearVelocity(uint64_t entityID, glm::vec2* outVelocity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		const auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return;
		}

		b2Body* body = (b2Body*)component.RuntimeBody;
		const b2Vec2& linearVelocity = body->GetLinearVelocity();
		outVelocity->x = linearVelocity.x;
		outVelocity->y = linearVelocity.y;
	}

	void RigidBody2DComponent_SetLinearVelocity(uint64_t entityID, glm::vec2* inVelocity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return;
		}

		b2Body* body = (b2Body*)component.RuntimeBody;
		body->SetLinearVelocity(b2Vec2(inVelocity->x, inVelocity->y));
	}

	float RigidBody2DComponent_GetGravityScale(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		const auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return 0.0f;
		}

		return ((b2Body*)component.RuntimeBody)->GetGravityScale();
	}

	void RigidBody2DComponent_SetGravityScale(uint64_t entityID, float gravityScale)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return;
		}

		b2Body* body = (b2Body*)component.RuntimeBody;
		body->SetGravityScale(gravityScale);
		component.GravityScale = gravityScale;
	}

	void RigidBody2DComponent_ApplyLinearImpulse(uint64_t entityID, glm::vec2* inImpulse, glm::vec2* inOffset, Coral::Bool32 wake)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return;
		}

		if (component.BodyType != RigidBody2DComponent::Type::Dynamic)
		{
			ErrorWithTrace("Cannot add linear impulse to non-dynamic body!");
			return;
		}

		b2Body* body = (b2Body*)component.RuntimeBody;
		body->ApplyLinearImpulse(*(const b2Vec2*)inImpulse, body->GetWorldCenter() + *(const b2Vec2*)inOffset, wake);
	}

	void RigidBody2DComponent_ApplyAngularImpulse(uint64_t entityID, float impulse, Coral::Bool32 wake)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return;
		}

		if (component.BodyType != RigidBody2DComponent::Type::Dynamic)
		{
			ErrorWithTrace("Cannot add angular impulse to non-dynamic body!");
			return;
		}

		b2Body* body = (b2Body*)component.RuntimeBody;
		body->ApplyAngularImpulse(impulse, wake);
	}

	void RigidBody2DComponent_AddForce(uint64_t entityID, glm::vec2* inForce, glm::vec2* inOffset, Coral::Bool32 wake)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return;
		}

		if (component.BodyType != RigidBody2DComponent::Type::Dynamic)
		{
			ErrorWithTrace("Cannot apply force to non-dynamic body!");
			return;
		}

		b2Body* body = (b2Body*)component.RuntimeBody;
		body->ApplyForce(*(const b2Vec2*)inForce, body->GetWorldCenter() + *(const b2Vec2*)inOffset, wake);
	}

	void RigidBody2DComponent_AddTorque(uint64_t entityID, float torque, Coral::Bool32 wake)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<RigidBody2DComponent>());

		auto& component = entity.GetComponent<RigidBody2DComponent>();
		if (component.RuntimeBody == nullptr)
		{
			ErrorWithTrace("No b2Body exists for this entity!");
			return;
		}

		if (component.BodyType != RigidBody2DComponent::Type::Dynamic)
		{
			ErrorWithTrace("Cannot apply torque to non-dynamic body!");
			return;
		}

		b2Body* body = (b2Body*)component.RuntimeBody;
		body->ApplyTorque(torque, wake);
	}
}
