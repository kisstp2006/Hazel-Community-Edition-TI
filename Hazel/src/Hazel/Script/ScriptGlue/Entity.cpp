#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/Asset.h"
#include "Hazel/Asset/AssetManager.h"

#include "Hazel/Scene/Prefab.h"

#include "Hazel/Core/Application.h"
#include "Hazel/Core/Events/EditorEvents.h"

#include "Hazel/Project/Project.h"

#include <Coral/Type.hpp>
#include <Coral/String.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	uint64_t Entity_GetParent(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		return entity.GetParentUUID();
	}

	void Entity_SetParent(uint64_t entityID, uint64_t parentID)
	{
		Entity child = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(child, entityID);

		if (parentID == 0)
		{
			ScriptEngine::GetInstance().GetCurrentScene()->UnparentEntity(child);
		}
		else
		{
			Entity parent = GetEntity(parentID);
			HZ_ICALL_VALIDATE_PARAM_V(parent, parentID);
			child.SetParent(parent);
		}
	}

	Coral::Array<uint64_t> Entity_GetChildren(uint64_t entityID)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		const auto& children = entity.Children();
		auto result = Coral::Array<uint64_t>::New(int32_t(children.size()));
		for (uint32_t i = 0; i < children.size(); i++)
			result[i] = children[i];

		return result;
	}

	void Entity_CreateComponent(uint64_t entityID, Coral::ReflectionType componentType)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (!entity)
			return;

		Coral::Type& type = componentType;

		if (!type)
			return;

		//Coral::ScopedString typeName = type.GetFullName();

		if (auto it = s_HasComponentFuncs.find(type.GetTypeId()); it != s_HasComponentFuncs.end() && it->second(entity))
		{
			//WarnWithTrace("Attempting to add duplicate component '{}' to entity '{}', ignoring.", std::string(typeName), entity.Name());
			return;
		}

		if (auto it = s_CreateComponentFuncs.find(type.GetTypeId()); it != s_CreateComponentFuncs.end())
		{
			return it->second(entity);
		}

		//ErrorWithTrace("Cannot create component of type '{}' for entity '{}'. That component hasn't been registered with the engine.", std::string(typeName), entity.Name());
	}

	Coral::Bool32 Entity_HasComponent(uint64_t entityID, Coral::ReflectionType componentType)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (!entity)
			return false;

		Coral::Type& type = componentType;

		if (!type)
			return false;

		//Coral::ScopedString typeName = type.GetFullName();

		if (auto it = s_HasComponentFuncs.find(type.GetTypeId()); it != s_HasComponentFuncs.end())
		{
			// Note (0x): compiler bug?  if you return it->second(entity) directly, it does not return the correct result
			// e.g. evaluating the function returns false, but then the caller receives true ??!!
			// Copying the function first, then calling it works as expected.
			auto func = it->second;
			return func(entity);
		}

		//ErrorWithTrace("Cannot check if entity '{}' has a component of type '{}'. That component hasn't been registered with the engine.", entity.Name(), std::string(typeName));
		return false;
	}

	Coral::Bool32 Entity_RemoveComponent(uint64_t entityID, Coral::ReflectionType componentType)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (!entity)
			return false;

		Coral::Type& type = componentType;

		if (!type)
			return false;

		//Coral::ScopedString typeName = type.GetFullName();

		if (auto it = s_HasComponentFuncs.find(type.GetTypeId()); it == s_HasComponentFuncs.end() || !it->second(entity))
		{
			//WarnWithTrace("Tried to remove component '{}' from entity '{}' even though it doesn't have that component.", std::string(typeName), entity.Name());
			return false;
		}

		if (auto it = s_RemoveComponentFuncs.find(type.GetTypeId()); it != s_RemoveComponentFuncs.end())
		{
			it->second(entity);
			return true;
		}

		//ErrorWithTrace("Cannot remove component of type '{}' from entity '{}'. That component hasn't been registered with the engine.", std::string(typeName), entity.Name());
		return false;
	}
}
