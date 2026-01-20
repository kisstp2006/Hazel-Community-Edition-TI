#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	void ScriptComponent_GetInstance(uint64_t entityID, Coral::ManagedObject* outObject)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		//HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<ScriptComponent>());
		if (!entity.HasComponent<ScriptComponent>())
		{
			HZ_CORE_ERROR("ScriptComponent_GetInstance no ScriptComponent apparently, returning null");
			*outObject = Coral::ManagedObject();
			return;
		}

		const auto& component = entity.GetComponent<ScriptComponent>();
#if 0
		if (!ScriptEngine::IsModuleValid(component.ScriptClassHandle))
			{
				ErrorWithTrace("Entity is referencing an invalid C# class!");
				return nullptr;
			}

			if (!ScriptEngine::IsEntityInstantiated(entity))
			{
				// Check if the entity is instantiated WITHOUT checking if the OnCreate method has run
				if (ScriptEngine::IsEntityInstantiated(entity, false))
				{
					// If so, call OnCreate here...
					ScriptEngine::CallMethod(component.ManagedInstance, "OnCreate");

					// NOTE(Peter): Don't use scriptComponent as a reference and modify it here
					//				If OnCreate spawns a lot of entities we would loose our reference
					//				to the script component...
					entity.GetComponent<ScriptComponent>().IsRuntimeInitialized = true;

					return GCManager::GetReferencedObject(component.ManagedInstance);
				}
				else if (component.ManagedInstance == nullptr)
				{
					ScriptEngine::RuntimeInitializeScriptEntity(entity);
					return GCManager::GetReferencedObject(component.ManagedInstance);
				}

				ErrorWithTrace("Entity '{0}' isn't instantiated?", entity.Name());
				return nullptr;
			}
#endif

		if (!component.Instance.IsValid())
		{
			HZ_CORE_ERROR("ScriptComponent_GetInstance returning null managed object");
			*outObject = Coral::ManagedObject();
			return;
		}

		HZ_CORE_VERIFY(component.Instance.IsValid());
		*outObject = *component.Instance.GetHandle();
	}
}
