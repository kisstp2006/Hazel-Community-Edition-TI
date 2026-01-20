#pragma once

#include "Hazel/Utilities/TypeInfo.h"

#include "Hazel/Scene/Entity.h"
#include "Hazel/Script/ScriptGlue.h"
#include "Hazel/Script/ScriptEngine.h"

#include <Coral/HostInstance.hpp>

#define HZ_ADD_INTERNAL_CALL(icall) coreAssembly.AddInternalCall("Hazel.InternalCalls", #icall, (void*)icall)

#ifdef HZ_DIST
#define HZ_ICALL_VALIDATE_PARAM(param) (void) param
	#define HZ_ICALL_VALIDATE_PARAM_V(param, value) (void) param, (void) value
#else
#define HZ_ICALL_VALIDATE_PARAM_V(param, value) \
		do { \
			if (!(param)) { \
				HZ_CORE_ERROR("{} called with an invalid value ({}) for parameter '{}'.", __func__, value, #param); \
			} \
		} while(0)

#define HZ_ICALL_VALIDATE_PARAM(param) HZ_ICALL_VALIDATE_PARAM_V(param, param)
#endif

namespace Hazel {
	extern std::unordered_map<Coral::TypeId, std::function<void(Entity&)>> s_CreateComponentFuncs;
	extern std::unordered_map<Coral::TypeId, std::function<bool(Entity&)>> s_HasComponentFuncs;
	extern std::unordered_map<Coral::TypeId, std::function<void(Entity&)>> s_RemoveComponentFuncs;

	template<typename TComponent>
	static void RegisterManagedComponent(Coral::ManagedAssembly& coreAssembly)
	{
		// NOTE(Peter): Get the demangled type name of TComponent
		const TypeNameString& componentTypeName = TypeInfo<TComponent, true>().Name();
		std::string componentName = std::format("Hazel.{}", componentTypeName);

		// Backwards compatibility: Submesh component is "Hazel.Mesh" for scripting.
		if constexpr (std::is_same_v<TComponent, SubmeshComponent>)
		{
			componentName = "Hazel.MeshComponent";
		}

		auto& type = coreAssembly.GetType(componentName);

		if (type)
		{
			s_CreateComponentFuncs[type.GetTypeId()] = [](Entity& entity) { entity.AddComponent<TComponent>(); };
			s_HasComponentFuncs[type.GetTypeId()] = [](Entity& entity) { return entity.HasComponent<TComponent>(); };
			s_RemoveComponentFuncs[type.GetTypeId()] = [](Entity& entity) { entity.RemoveComponent<TComponent>(); };
		}
		else
		{
			HZ_CORE_VERIFY(false, "No C# component class found for {}!", componentName);
		}
	}

	template<typename TComponent>
	static void RegisterManagedComponent(std::function<void(Entity&)>&& addFunction, Coral::ManagedAssembly& coreAssembly)
	{
		// NOTE(Peter): Get the demangled type name of TComponent
		const TypeNameString& componentTypeName = TypeInfo<TComponent, true>().Name();
		std::string componentName = std::format("Hazel.{}", componentTypeName);

		auto& type = coreAssembly.GetType(componentName);

		if (type)
		{
			s_CreateComponentFuncs[type.GetTypeId()] = std::move(addFunction);
			s_HasComponentFuncs[type.GetTypeId()] = [](Entity& entity) { return entity.HasComponent<TComponent>(); };
			s_RemoveComponentFuncs[type.GetTypeId()] = [](Entity& entity) { entity.RemoveComponent<TComponent>(); };
		}
		else
		{
			HZ_CORE_VERIFY(false, "No C# component class found for {}!", componentName);
		}
	}

	template<typename... Args>
	static void WarnWithTrace(std::format_string<Args...> format, Args&&... args)
	{
		/*auto stackTrace = ScriptUtils::GetCurrentStackTrace();
		std::string formattedMessage = std::format(inFormat, std::forward<TArgs>(inArgs)...);
		Log::GetEditorConsoleLogger()->warn("{}\nStack Trace: {}", formattedMessage, stackTrace);*/
	}

	template<typename... Args>
	static void ErrorWithTrace(const std::format_string<Args...> format, Args&&... args)
	{
		/*auto stackTrace = ScriptUtils::GetCurrentStackTrace();
		std::string formattedMessage = std::format(inFormat, std::forward<TArgs>(inArgs)...);
		Log::GetEditorConsoleLogger()->error("{}\nStack Trace: {}", formattedMessage, stackTrace);*/
	}

	namespace InternalCallsHelpers {

		// Cannot reliably pass AssetHandle (aka class UUID) across the C#/C++ boundary due to different
		// calling conventions.  Other solutions might be possible (such as forcing cdecl) but for now we just
		// redefine AssetHandle to a plain old uint64_t.
		using Handle = uint64_t;

		// These functions are InternalCalls-specific helpers.
		// They are not intended for general use outside of InternalCalls (and so are not in e.g. the Hazel namespace)
		// They cannot be in the InternalCalls namespace because everything in there is exposed to C# via
		// automatically generated glue code.  These functions are not intended to be exposed to C# scripts.
		Entity GetEntity(uint64_t entityID);
		void TeleportPhysicsBody(Entity& entity);
		Ref<PhysicsBody> GetRigidBody(uint64_t entityID);
		Ref<CharacterController> GetCharacterController(uint64_t entityID);
		Ref<PhysicsScene> GetPhysicsScene();
		Ref<CharacterController> GetPhysicsController(Entity entity);
		Ref<MaterialAsset> GetMaterialAsset(const char* functionName, uint64_t entityID, AssetHandle meshHandle, AssetHandle materialHandle);
	}
}
