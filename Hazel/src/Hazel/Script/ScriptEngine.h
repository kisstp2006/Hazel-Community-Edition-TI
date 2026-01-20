#pragma once

#include "CSharpObject.h"
#include "ScriptEntityStorage.hpp"

#include "Hazel/Core/Application.h"
#include "Hazel/Core/Ref.h"
#include "Hazel/Networking/Server.h"
#include "Hazel/Renderer/SceneRenderer.h"

#include <Coral/Assembly.hpp>
#include <Coral/Type.hpp>
#include <Coral/StableVector.hpp>
#include <Coral/Attribute.hpp>
#include <Coral/Array.hpp>

namespace Coral {

	class HostInstance;
	class ManagedAssembly;
	class AssemblyLoadContext;

}

namespace Hazel {

	class Scene;
	class SceneRenderer;
	class Project;

	namespace Net {
		class ServerLayer;
	}

	struct AssemblyData
	{
		Coral::ManagedAssembly* Assembly;
		std::unordered_map<UUID, Coral::Type*> CachedTypes;
	};

	struct FieldMetadata
	{
		std::string Name;
		DataType Type;
		Coral::Type* ManagedType;

		Buffer DefaultValue;

	private:
		template<typename T>
		void SetDefaultValue(Coral::ManagedObject& temp)
		{
			if (ManagedType->IsSZArray())
			{
				auto value = temp.GetFieldValue<Coral::Array<T>>(Name);
				DefaultValue = Buffer::Copy(value.Data(), value.ByteLength());
				Coral::Array<T>::Free(value);
			}
			else if (Type == DataType::String)
			{
				auto value = temp.GetFieldValue<std::string>(Name);
				DefaultValue = Buffer::Copy(value.data(), value.size() + 1);
			}
			else
			{
				DefaultValue.Allocate(sizeof(T));
				auto value = temp.GetFieldValue<T>(Name);
				DefaultValue.Write(&value, sizeof(T));
			}
		}

		friend class ScriptEngine;
	};

	struct ScriptMetadata
	{
		std::string FullName;
		std::unordered_map<uint32_t, FieldMetadata> Fields;
	};

	class ScriptEngine
	{
	public:
		using ScriptMetadataMap = std::unordered_map<UUID, ScriptMetadata>;
	public:
		Ref<Scene> GetCurrentScene() const { return m_CurrentScene; }
		void SetCurrentScene(Ref<Scene> scene) { m_CurrentScene = scene; }

		Ref<SceneRenderer> GetSceneRenderer() const { return m_SceneRenderer; }
		void SetSceneRenderer(Ref<SceneRenderer> sceneRenderer) { m_SceneRenderer = sceneRenderer; }

		static Net::Client* GetActiveClient() { return GetMutable().m_ActiveClient; }
		static Net::Server* GetActiveServer() { return GetMutable().m_ActiveServer; }
		static void SetActiveClient(Net::Client* activeClient) { GetMutable().m_ActiveClient = activeClient; }
		static void SetActiveServer(Net::Server* activeServer) { GetMutable().m_ActiveServer = activeServer; }

		bool IsValidScript(EntityDomain domain, UUID scriptID) const;
		bool IsValidClientScript(UUID scriptID) const;
		bool IsValidServerScript(UUID scriptID) const;
		const AssemblyData* GetAssemblyData(EntityDomain entityDomain, UUID scriptID) const;

		const ScriptMetadata& GetScriptMetadata(UUID scriptID) const;
		const ScriptMetadataMap& GetAllScripts() const { return m_ClientScriptMetadata; }
		const ScriptMetadataMap& GetAllServerScripts() const { return m_ServerScriptMetadata; }
			
		const Coral::Type* GetTypeByName(std::string_view name) const;

	public:
		static const ScriptEngine& GetInstance();

	private:
		void InitializeHost();
		void ShutdownHost();

		void Initialize(Ref<Project> project);
		void Shutdown();

		void LoadProjectAssembly();
		void LoadProjectAssemblyClientRuntime(Buffer data);
		void LoadProjectAssemblyServerRuntime(Buffer data);
		void LoadProjectAssemblyRuntime(Buffer data, Scope<AssemblyData>& assemblyData, ScriptMetadataMap& metadata);
		bool LoadProjectAssembly(const std::filesystem::path& assemblyPath, Scope<AssemblyData>& assemblyData, ScriptMetadataMap& scriptMetadata);

		void BuildAssemblyCache(AssemblyData* assemblyData, ScriptMetadataMap& scriptMetadata);

		template<typename... TArgs>
		CSharpObject Instantiate(UUID entityID, ScriptStorage& storage,  TArgs&&... args)
		{
			HZ_CORE_VERIFY(storage.EntityStorage.contains(entityID));

			auto& entityStorage = storage.EntityStorage.at(entityID);

			Entity entity = m_CurrentScene->GetEntityWithUUID(entityID);
			HZ_CORE_VERIFY(entity.IsValid());
			if (!IsValidScript(entity.Domain(), entityStorage.ScriptID))
				return {};

			auto* type = GetAssemblyData(entity.Domain(), entityStorage.ScriptID)->CachedTypes.at(entityStorage.ScriptID);
			auto instance = type->CreateInstance(std::forward<TArgs>(args)...);
			auto[index, handle] = m_ManagedObjects.Insert(std::move(instance));

			entityStorage.Instance = &handle;

			for (auto&[fieldID, fieldStorage] : entityStorage.Fields)
			{
				auto& scriptMetadata = Application::IsServer() ? m_ServerScriptMetadata : m_ClientScriptMetadata;
				HZ_CORE_VERIFY(scriptMetadata.contains(entityStorage.ScriptID),
					"Could not instantiate entity {} ({}), script ID {} not found in script metadata.", entity.Name(), entity.GetUUID(), entityStorage.ScriptID);
				HZ_CORE_VERIFY(scriptMetadata.at(entityStorage.ScriptID).Fields.contains(fieldID),
					"Could not instantiate entity {} ({}), field ID {} not found in script metadata.", entity.Name(), entity.GetUUID(), fieldID);
				const auto& fieldMetadata = scriptMetadata.at(entityStorage.ScriptID).Fields.at(fieldID);

				auto& editorAssignableAttribType = m_CoreAssemblyData->Assembly->GetType("Hazel.EditorAssignableAttribute");
				if (fieldMetadata.ManagedType->HasAttribute(editorAssignableAttribType))
				{
					auto storedValue = fieldStorage.GetValue<uint64_t>();

					// If the field is an entity reference, only set it if the stored UUID refers to a valid entity.
					// This ensures tests against null on nullable Entity objects in game scripts work as expected.
					//
					// TOOD (0x): Potentially we should be checking all EditorAssignable types here and only assigning
					//			if the stored value is valid for that type.
					//
					if ((fieldMetadata.ManagedType->GetFullName() != "Hazel.Entity") || m_CurrentScene->TryGetEntityWithUUID(storedValue))
					{
						Coral::ManagedObject value = fieldMetadata.ManagedType->CreateInstance(storedValue);
						handle.SetFieldValue(fieldStorage.GetName(), value);
						value.Destroy();
					}
				}
				else if (fieldMetadata.ManagedType->IsSZArray())
				{
					if (fieldMetadata.ManagedType->GetElementType().HasAttribute(editorAssignableAttribType))
					{
						Coral::Array<Coral::ManagedObject> arr = Coral::Array<Coral::ManagedObject>::New(fieldStorage.GetLength());

						for (int32_t i = 0; i < fieldStorage.GetLength(); i++)
						{
							arr[i] = fieldMetadata.ManagedType->GetElementType().CreateInstance(fieldStorage.GetValue<uint64_t>(i));
						}

						handle.SetFieldValue(fieldStorage.GetName(), arr);

						for (int32_t i = 0; i < fieldStorage.GetLength(); i++)
							arr[i].Destroy();

						Coral::Array<Coral::ManagedObject>::Free(arr);
					}
					else
					{
						struct ArrayContainer
						{
							void* Data;
							int32_t Length;
						} array;

						array.Data = fieldStorage.m_ValueBuffer.Data;
						array.Length = static_cast<int32_t>(fieldStorage.GetLength());

						handle.SetFieldValueRaw(fieldStorage.GetName(), &array);
					}
				}
				else if (fieldMetadata.Type == DataType::String)
				{
					auto s = Coral::String::New(static_cast<const char*>(fieldStorage.m_ValueBuffer.Data));
					handle.SetFieldValueRaw(fieldStorage.GetName(), &s);
					Coral::String::Free(s);
				}
				else
				{
					handle.SetFieldValueRaw(fieldStorage.GetName(), fieldStorage.m_ValueBuffer.Data);
				}

				fieldStorage.m_Instance = &handle;
			}

			CSharpObject result;
			result.m_Handle = &handle;
			return result;
		}

		void DestroyInstance(UUID entityID, ScriptStorage& storage)
		{
			HZ_CORE_VERIFY(storage.EntityStorage.contains(entityID));
			
			auto& entityStorage = storage.EntityStorage.at(entityID);

			Entity entity = m_CurrentScene->GetEntityWithUUID(entityID);
			HZ_CORE_VERIFY(entity.IsValid());
			HZ_CORE_VERIFY(IsValidScript(entity.Domain(), entityStorage.ScriptID));

			for (auto& [fieldID, fieldStorage] : entityStorage.Fields)
				fieldStorage.m_Instance = nullptr;

			entityStorage.Instance->Destroy();
			entityStorage.Instance = nullptr;

			// TODO(Peter): Free-list
		}

	private:
		static ScriptEngine& GetMutable();

	private:
		ScriptEngine() = default;

		ScriptEngine(const ScriptEngine&) = delete;
		ScriptEngine(ScriptEngine&&) = delete;

		ScriptEngine& operator=(const ScriptEngine&) = delete;
		ScriptEngine& operator=(ScriptEngine&&) = delete;

	private:
		std::unique_ptr<Coral::HostInstance> m_Host;
		std::unique_ptr<Coral::AssemblyLoadContext> m_LoadContext;
		Scope<AssemblyData> m_CoreAssemblyData = nullptr;
		Scope<AssemblyData> m_CoreServerAssemblyData = nullptr;
		Scope<AssemblyData> m_AppAssemblyData = nullptr;
		Scope<AssemblyData> m_ServerAssemblyData = nullptr;

		ScriptMetadataMap m_ClientScriptMetadata;
		ScriptMetadataMap m_ServerScriptMetadata;

		Ref<Scene> m_CurrentScene = nullptr;
		Ref<SceneRenderer> m_SceneRenderer = nullptr;
		Net::Client* m_ActiveClient = nullptr;
		Net::Server* m_ActiveServer = nullptr;
		Coral::StableVector<Coral::ManagedObject> m_ManagedObjects;

	private:
		friend class Application;
		friend class Project;
		friend class Scene;
		friend class SceneHierarchyPanel;
		friend class SceneSerializer;
		friend class EditorLayer;
		friend class RuntimeLayer;
		friend class Net::ServerLayer;
	};

}
