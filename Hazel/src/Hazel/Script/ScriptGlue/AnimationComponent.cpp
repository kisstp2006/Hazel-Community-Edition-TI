#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Script/ScriptGlue/Types/Transform.h"

#include "Hazel/Reflection/TypeName.h"
#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Coral::Bool32 AnimationComponent_GetInputBool(uint64_t entityID, uint32_t inputID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AnimationComponent>());

		auto& animationComponent = entity.GetComponent<AnimationComponent>();
		if (animationComponent.AnimationGraph)
		{
			try
			{
				return animationComponent.AnimationGraph->Ins.at(inputID).getBool();
			}
			catch (const std::out_of_range&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.GetInputBool() - input with id {0} does not exist!", inputID);
			}
			catch (const choc::value::Error&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.GetInputBool() - input with id {0} is not of boolean type!", inputID);
			}
		}
		return false;
	}


	void AnimationComponent_SetInputBool(uint64_t entityID, uint32_t inputID, Coral::Bool32 value)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AnimationComponent>());

		auto& animationComponent = entity.GetComponent<AnimationComponent>();
		if (animationComponent.AnimationGraph)
		{
			try
			{
				animationComponent.AnimationGraph->Ins.at(inputID).set((bool) value);
			}
			catch (const std::out_of_range&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.SetInputBool() - input with id {0} does not exist!", inputID);
			}
			catch (const choc::value::Error&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.SetInputBool() - input with id {0} is not of boolean type!", inputID);
			}
		}
	}


	int32_t AnimationComponent_GetInputInt(uint64_t entityID, uint32_t inputID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AnimationComponent>());

		auto& animationComponent = entity.GetComponent<AnimationComponent>();
		if (animationComponent.AnimationGraph)
		{
			try
			{
				return animationComponent.AnimationGraph->Ins.at(inputID).getInt32();
			}
			catch (const std::out_of_range&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.GetInputInt() - input with id {0} does not exist!", inputID);
			}
			catch (const choc::value::Error&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.GetInputInt() - input with id {0} is not of integer type!", inputID);
			}
		}
		return false;
	}


	void AnimationComponent_SetInputInt(uint64_t entityID, uint32_t inputID, int32_t value)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AnimationComponent>());

		auto& animationComponent = entity.GetComponent<AnimationComponent>();
		if (animationComponent.AnimationGraph)
		{
			try
			{
				animationComponent.AnimationGraph->Ins.at(inputID).set(value);
			}
			catch (const std::out_of_range&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.SetInputInt() - input with id {0} does not exist!", inputID);
			}
			catch (const choc::value::Error&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.SetInputInt() - input with id {0} is not of integer type!", inputID);
			}
		}
	}


	float AnimationComponent_GetInputFloat(uint64_t entityID, uint32_t inputID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AnimationComponent>());

		auto& animationComponent = entity.GetComponent<AnimationComponent>();
		if (animationComponent.AnimationGraph)
		{
			try
			{
				return animationComponent.AnimationGraph->Ins.at(inputID).getFloat32();
			}
			catch (const std::out_of_range&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.GetInputFloat() - input with id {0} does not exist!", inputID);
			}
			catch (const choc::value::Error&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.GetInputFloat() - input with id {0} is not of float type!", inputID);
			}
		}
		return false;
	}


	void AnimationComponent_SetInputFloat(uint64_t entityID, uint32_t inputID, float value)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AnimationComponent>());

		auto& animationComponent = entity.GetComponent<AnimationComponent>();
		if (animationComponent.AnimationGraph)
		{
			try
			{
				animationComponent.AnimationGraph->Ins.at(inputID).set(value);
			}
			catch (const std::out_of_range&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.SetInputFloat() - input with id {0} does not exist!", inputID);
			}
			catch (const choc::value::Error&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.SetInputFloat() - input with id {0} is not of float type!", inputID);
			}
		}
	}


	void AnimationComponent_GetInputVector3(uint64_t entityID, uint32_t inputID, glm::vec3* value)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AnimationComponent>());

		auto& animationComponent = entity.GetComponent<AnimationComponent>();
		if (animationComponent.AnimationGraph)
		{
			try
			{
				auto& input = animationComponent.AnimationGraph->Ins.at(inputID);
				if (input.isObjectWithClassName(type::type_name<glm::vec3>()))
				{
					memcpy(value, input.getRawData(), sizeof(glm::vec3));
				}
				else
				{
					HZ_CONSOLE_LOG_ERROR("AnimationComponent.GetInputVector3() - input with id {0} is not of Vector3 type!", inputID);
				}
			}
			catch (const std::out_of_range&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.GetInputVector3() - input with id {0} does not exist!", inputID);
			}
		}
	}


	void AnimationComponent_SetInputVector3(uint64_t entityID, uint32_t inputId, const glm::vec3* value)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AnimationComponent>());

		auto& animationComponent = entity.GetComponent<AnimationComponent>();
		if (animationComponent.AnimationGraph)
		{
			try
			{
				auto& input = animationComponent.AnimationGraph->Ins.at(inputId);
				if (input.isObjectWithClassName(type::type_name<glm::vec3>()))
				{
					memcpy(input.getRawData(), value, sizeof(glm::vec3));
				}
				else
				{
					HZ_CONSOLE_LOG_ERROR("AnimationComponent.SetInputVector3() - input with id {0} is not of Vector3 type!", inputId);
				}
			}
			catch (const std::out_of_range&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.SetInputVector3() - input with id {0} does not exist!", inputId);
			}
		}
	}


	void AnimationComponent_SetInputTrigger(uint64_t entityID, uint32_t inputID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AnimationComponent>());

		auto& animationComponent = entity.GetComponent<AnimationComponent>();
		if (animationComponent.AnimationGraph)
		{
			try
			{
				animationComponent.AnimationGraph->InEvs.at(inputID).Event(inputID);
			}
			catch (const std::out_of_range&)
			{
				HZ_CONSOLE_LOG_ERROR("AnimationComponent.SetInputTrigger() - input with id {0} does not exist!", inputID);
			}
		}
	}


	void AnimationComponent_GetRootMotion(uint64_t entityID, Transform* outTransform)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AnimationComponent>());
		auto& animationComponent = entity.GetComponent<AnimationComponent>();
		if (animationComponent.AnimationGraph)
		{
			// RootMotion is at [0]th index of the pose
			Pose* pose = reinterpret_cast<Pose*>(animationComponent.AnimationGraph->EndpointOutputStreams.InValue(AnimationGraph::IDs::Pose).getRawData());
			outTransform->Translation = pose->RootMotion.Translation;
			outTransform->Rotation = glm::eulerAngles(pose->RootMotion.Rotation);
			outTransform->Scale = glm::vec3{ pose->RootMotion.Scale };
		}
	}
}
