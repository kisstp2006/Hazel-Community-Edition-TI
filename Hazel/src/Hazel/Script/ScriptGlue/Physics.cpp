#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Script/ScriptGlue/Types/Physics.h"

#include "Hazel/Scene/Scene.h"
#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Physics2D/Physics2D.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Coral::Bool32 Physics_CastRay(RaycastData* inRaycastData, SceneQueryHitInterop* outHit)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_ASSERT(scene, "No active scene!");

		if (scene->IsEditorScene())
		{
			return false;
		}

		RayCastInfo rayCastInfo;
		rayCastInfo.Origin = inRaycastData->Origin;
		rayCastInfo.Direction = inRaycastData->Direction;
		rayCastInfo.MaxDistance = inRaycastData->MaxDistance;

		if (!inRaycastData->ExcludeEntities.IsEmpty())
		{
			size_t excludeEntitiesCount = inRaycastData->ExcludeEntities.Length();

			rayCastInfo.ExcludedEntities.clear();
			rayCastInfo.ExcludedEntities.resize(inRaycastData->ExcludeEntities.Length());

			for (size_t i = 0; i < excludeEntitiesCount; i++)
				rayCastInfo.ExcludedEntities.emplace_back(inRaycastData->ExcludeEntities[i]);
		}

		SceneQueryHit tempHit;
		bool success = scene->GetPhysicsScene()->CastRay(&rayCastInfo, tempHit);

		if (success && !inRaycastData->RequiredComponentTypes.IsEmpty())
		{
			Entity entity = scene->GetEntityWithUUID(tempHit.HitEntity);
			size_t requiredComponentsCount = inRaycastData->RequiredComponentTypes.Length();

			bool foundRequiredComponent = false;
			for (size_t i = 0; i < requiredComponentsCount; i++)
			{
				Coral::Type& reflectionType = inRaycastData->RequiredComponentTypes[i];
				if (!reflectionType)
				{
					ErrorWithTrace("Physics.Raycast - Why did you feel the need to pass a \"null\" as a required component?");
					success = false;
					break;
				}

#ifdef HZ_DEBUG
				auto& baseType = reflectionType.GetBaseType();

				bool validComponentFilter = false;

				if (baseType)
				{
					Coral::ScopedString parentNameStr = baseType.GetFullName();
					std::string parentName = parentNameStr;
					validComponentFilter = parentName.find("Hazel.") != std::string::npos && parentName.find("Component") != std::string::npos;
				}

				if (!validComponentFilter)
				{
					Coral::ScopedString typeName = reflectionType.GetFullName();
					ErrorWithTrace("Physics.Raycast - {0} does not inherit from Hazel.Component!", std::string(typeName));
					success = false;
					break;
				}
#endif

				if (s_HasComponentFuncs[reflectionType.GetTypeId()](entity))
				{
					foundRequiredComponent = true;
					break;
				}
			}

			success = foundRequiredComponent;
		}

		if (success)
		{
			outHit->HitEntity = tempHit.HitEntity;
			outHit->Position = tempHit.Position;
			outHit->Normal = tempHit.Normal;
			outHit->Distance = tempHit.Distance;

			if (tempHit.HitCollider)
			{
				const auto& scriptEngine = ScriptEngine::GetInstance();

				Coral::ManagedObject shapeInstance;
				glm::vec3 offset(0.0f);

				auto createMeshShape = [&scriptEngine](std::string_view meshShapeClass, const MeshColliderComponent& colliderComp) -> Coral::ManagedObject
				{
					const auto colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(colliderComp.ColliderAsset);
					const auto colliderMesh = AssetManager::GetAsset<Asset>(colliderAsset->ColliderMesh);

					if (colliderMesh->GetAssetType() == AssetType::StaticMesh)
					{
						const auto* staticMeshType = scriptEngine.GetTypeByName("Hazel.StaticMesh");
						auto staticMeshInstance = staticMeshType->CreateInstance(uint64_t(colliderComp.ColliderAsset));

						const auto* convexMeshShapeType = scriptEngine.GetTypeByName(meshShapeClass);
						return convexMeshShapeType->CreateInstance(staticMeshInstance);
					}
					else if (colliderMesh->GetAssetType() == AssetType::Mesh)
					{
						const auto* meshType = scriptEngine.GetTypeByName("Hazel.Mesh");
						auto meshInstance = meshType->CreateInstance(uint64_t(colliderComp.ColliderAsset));

						const auto* convexMeshShapeType = scriptEngine.GetTypeByName(meshShapeClass);
						return convexMeshShapeType->CreateInstance(meshInstance);
					}

					return {};
				};

				switch (tempHit.HitCollider->GetType())
				{
					case ShapeType::Box:
					{
						Entity hitEntity = GetEntity(tempHit.HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<BoxColliderComponent>();
						offset = colliderComp.Offset;

						glm::vec3 halfSize = tempHit.HitCollider.As<BoxShape>()->GetHalfSize();

						const auto* boxShape = scriptEngine.GetTypeByName("Hazel.BoxShape");
						shapeInstance = boxShape->CreateInstance(halfSize);
						break;
					}
					case ShapeType::Sphere:
					{
						Entity hitEntity = GetEntity(tempHit.HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<SphereColliderComponent>();
						offset = colliderComp.Offset;

						float radius = tempHit.HitCollider.As<SphereShape>()->GetRadius();
						const auto* sphereShape = scriptEngine.GetTypeByName("Hazel.SphereShape");
						shapeInstance = sphereShape->CreateInstance(radius);
						break;
					}
					case ShapeType::Capsule:
					{
						Entity hitEntity = GetEntity(tempHit.HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<CapsuleColliderComponent>();
						offset = colliderComp.Offset;

						Ref<CapsuleShape> capsuleShape = tempHit.HitCollider.As<CapsuleShape>();
						float height = capsuleShape->GetHeight();
						float radius = capsuleShape->GetRadius();
						const auto* sphereShape = scriptEngine.GetTypeByName("Hazel.CapsuleShape");
						shapeInstance = sphereShape->CreateInstance(height, radius);
						break;
					}
					case ShapeType::ConvexMesh:
					{
						Entity hitEntity = GetEntity(tempHit.HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<MeshColliderComponent>();
						shapeInstance = createMeshShape("Hazel.ConvexMeshShape", colliderComp);
						break;
					}
					case ShapeType::TriangleMesh:
					{
						Entity hitEntity = GetEntity(tempHit.HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<MeshColliderComponent>();
						shapeInstance = createMeshShape("Hazel.TriangleMeshShape", colliderComp);
						break;
					}
				}

				if (shapeInstance.IsValid())
				{
					const auto* colliderType = scriptEngine.GetTypeByName("Hazel.Collider");
					outHit->HitCollider = colliderType->CreateInstance(tempHit.HitEntity, shapeInstance, offset);
				}
			}
		}
		else
		{
			*outHit = SceneQueryHitInterop();
		}

		return success;
	}

	Coral::Bool32 Physics_CastShape(ShapeQueryData* inShapeCastData, SceneQueryHitInterop* outHit)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_ASSERT(scene, "No active scene!");

		if (scene->IsEditorScene())
		{
			return false;
		}

		const auto& shapeInstanceType = inShapeCastData->ShapeDataInstance.GetType();

		HZ_CORE_VERIFY(shapeInstanceType);

		const auto* shapeBaseType = ScriptEngine::GetInstance().GetTypeByName("Hazel.Shape");

		if (!shapeInstanceType.IsSubclassOf(*shapeBaseType))
		{
			HZ_CORE_VERIFY(false);
			return false;
		}

		ShapeCastInfo* shapeCastInfo = nullptr;
		ShapeType shapeType = inShapeCastData->ShapeDataInstance.GetPropertyValue<ShapeType>("ShapeType");

		switch (shapeType)
		{
			case ShapeType::Box:
			{
				BoxCastInfo* boxCastInfo = hnew BoxCastInfo();
				boxCastInfo->HalfExtent = inShapeCastData->ShapeDataInstance.GetPropertyValue<glm::vec3>("HalfExtent");
				shapeCastInfo = boxCastInfo;
				break;
			}
			case ShapeType::Sphere:
			{
				SphereCastInfo* sphereCastInfo = hnew SphereCastInfo();
				sphereCastInfo->Radius = inShapeCastData->ShapeDataInstance.GetPropertyValue<float>("Radius");
				shapeCastInfo = sphereCastInfo;
				break;
			}
			case ShapeType::Capsule:
			{
				CapsuleCastInfo* capsuleCastInfo = hnew CapsuleCastInfo();
				capsuleCastInfo->HalfHeight = inShapeCastData->ShapeDataInstance.GetPropertyValue<float>("HalfHeight");
				capsuleCastInfo->Radius = inShapeCastData->ShapeDataInstance.GetPropertyValue<float>("Radius");
				shapeCastInfo = capsuleCastInfo;
				break;
			}
			case ShapeType::ConvexMesh:
			case ShapeType::TriangleMesh:
			case ShapeType::CompoundShape:
			case ShapeType::MutableCompoundShape:
			{
				WarnWithTrace("Can't do a shape cast with Convex, Triangle or Compound shapes!");
				return false;
			}
		}

		if (shapeCastInfo == nullptr)
			return false;

		shapeCastInfo->Origin = inShapeCastData->Origin;
		shapeCastInfo->Direction = inShapeCastData->Direction;
		shapeCastInfo->MaxDistance = inShapeCastData->MaxDistance;

		if (!inShapeCastData->ExcludeEntities.IsEmpty())
		{
			shapeCastInfo->ExcludedEntities.clear();
			shapeCastInfo->ExcludedEntities.resize(inShapeCastData->ExcludeEntities.Length());

			for (uint64_t entityID : inShapeCastData->ExcludeEntities)
				shapeCastInfo->ExcludedEntities.emplace_back(entityID);
		}

		SceneQueryHit tempHit;
		bool success = scene->GetPhysicsScene()->CastShape(shapeCastInfo, tempHit);

		if (success && !inShapeCastData->RequiredComponentTypes.IsEmpty())
		{
			Entity entity = scene->GetEntityWithUUID(tempHit.HitEntity);

			for (auto reflectionType : inShapeCastData->RequiredComponentTypes)
			{
				Coral::Type& componentType = reflectionType;

				if (!componentType)
				{
					ErrorWithTrace("Why did you feel the need to pass a \"null\" as a required component?");
					success = false;
					break;
				}

#ifdef HZ_DEBUG
				auto& baseType = componentType.GetBaseType();

				bool validComponentFilter = false;

				if (baseType)
				{
					Coral::ScopedString parentNameStr = baseType.GetFullName();
					std::string parentName = parentNameStr;
					validComponentFilter = parentName.find("Hazel.") != std::string::npos && parentName.find("Component") != std::string::npos;
				}

				if (!validComponentFilter)
				{
					Coral::ScopedString typeName = componentType.GetFullName();
					ErrorWithTrace("Physics.CastShape - {0} does not inherit from Hazel.Component!", std::string(typeName));
					success = false;
					break;
				}
#endif

				if (!s_HasComponentFuncs[componentType](entity))
				{
					success = false;
					break;
				}
			}
		}

		if (success)
		{
			outHit->HitEntity = tempHit.HitEntity;
			outHit->Position = tempHit.Position;
			outHit->Normal = tempHit.Normal;
			outHit->Distance = tempHit.Distance;

			if (tempHit.HitCollider)
			{
				const auto& scriptEngine = ScriptEngine::GetInstance();

				Coral::ManagedObject shapeInstance;
				glm::vec3 offset(0.0f);

				auto createMeshShape = [&scriptEngine](std::string_view meshShapeClass, const MeshColliderComponent& colliderComp) -> Coral::ManagedObject
				{
					const auto colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(colliderComp.ColliderAsset);
					const auto colliderMesh = AssetManager::GetAsset<Asset>(colliderAsset->ColliderMesh);

					if (colliderMesh->GetAssetType() == AssetType::StaticMesh)
					{
						const auto* staticMeshType = scriptEngine.GetTypeByName("Hazel.StaticMesh");
						auto staticMeshInstance = staticMeshType->CreateInstance(uint64_t(colliderComp.ColliderAsset));

						const auto* convexMeshShapeType = scriptEngine.GetTypeByName(meshShapeClass);
						return convexMeshShapeType->CreateInstance(staticMeshInstance);
					}
					else if (colliderMesh->GetAssetType() == AssetType::Mesh)
					{
						const auto* meshType = scriptEngine.GetTypeByName("Hazel.Mesh");
						auto meshInstance = meshType->CreateInstance(uint64_t(colliderComp.ColliderAsset));

						const auto* convexMeshShapeType = scriptEngine.GetTypeByName(meshShapeClass);
						return convexMeshShapeType->CreateInstance(meshInstance);
					}

					return {};
				};

				switch (tempHit.HitCollider->GetType())
				{
					case ShapeType::Box:
					{
						Entity hitEntity = GetEntity(tempHit.HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<BoxColliderComponent>();
						offset = colliderComp.Offset;

						glm::vec3 halfSize = tempHit.HitCollider.As<BoxShape>()->GetHalfSize();

						const auto* boxShape = scriptEngine.GetTypeByName("Hazel.BoxShape");
						shapeInstance = boxShape->CreateInstance(halfSize);
						break;
					}
					case ShapeType::Sphere:
					{
						Entity hitEntity = GetEntity(tempHit.HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<SphereColliderComponent>();
						offset = colliderComp.Offset;

						float radius = tempHit.HitCollider.As<SphereShape>()->GetRadius();
						const auto* sphereShape = scriptEngine.GetTypeByName("Hazel.SphereShape");
						shapeInstance = sphereShape->CreateInstance(radius);
						break;
					}
					case ShapeType::Capsule:
					{
						Entity hitEntity = GetEntity(tempHit.HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<CapsuleColliderComponent>();
						offset = colliderComp.Offset;

						Ref<CapsuleShape> capsuleShape = tempHit.HitCollider.As<CapsuleShape>();
						float height = capsuleShape->GetHeight();
						float radius = capsuleShape->GetRadius();
						const auto* sphereShape = scriptEngine.GetTypeByName("Hazel.CapsuleShape");
						shapeInstance = sphereShape->CreateInstance(height, radius);
						break;
					}
					case ShapeType::ConvexMesh:
					{
						Entity hitEntity = GetEntity(tempHit.HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<MeshColliderComponent>();
						shapeInstance = createMeshShape("Hazel.ConvexMeshShape", colliderComp);
						break;
					}
					case ShapeType::TriangleMesh:
					{
						Entity hitEntity = GetEntity(tempHit.HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<MeshColliderComponent>();
						shapeInstance = createMeshShape("Hazel.TriangleMeshShape", colliderComp);
						break;
					}
				}

				if (shapeInstance.IsValid())
				{
					const auto* colliderType = scriptEngine.GetTypeByName("Hazel.Collider");
					outHit->HitCollider = colliderType->CreateInstance(tempHit.HitEntity, shapeInstance, offset);
				}
			}
		}
		else
		{
			*outHit = SceneQueryHitInterop();
		}

		hdelete shapeCastInfo;
		return success;
	}

	Coral::Array<ScriptRaycastHit2D> Physics_Raycast2D(RaycastData2D* inRaycastData)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_ASSERT(scene, "No active scene!");

		if (scene->IsEditorScene())
		{
			return {};
		}

		std::vector<Raycast2DResult> raycastResults = Physics2D::Raycast(scene, inRaycastData->Origin, inRaycastData->Origin + inRaycastData->Direction * inRaycastData->MaxDistance);

		auto result = Coral::Array<ScriptRaycastHit2D>::New(raycastResults.size());

		for (size_t i = 0; i < raycastResults.size(); i++)
		{
			result[i] = {
					.EntityID = raycastResults[i].HitEntity.GetUUID(),
					.Position = raycastResults[i].Point,
					.Normal = raycastResults[i].Normal,
					.Distance = raycastResults[i].Distance,
			};
		}

		return result;
	}

	int32_t Physics_OverlapShape(ShapeQueryData* inOverlapData, Coral::Array<SceneQueryHitInterop>* outHits)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_ASSERT(scene, "No active scene!");

		const auto& shapeInstanceType = inOverlapData->ShapeDataInstance.GetType();

		HZ_CORE_VERIFY(shapeInstanceType);

		const auto* shapeBaseType = ScriptEngine::GetInstance().GetTypeByName("Hazel.Shape");

		if (!shapeInstanceType.IsSubclassOf(*shapeBaseType))
		{
			HZ_CORE_VERIFY(false);
			return false;
		}

		ShapeOverlapInfo* shapeOverlapInfo = nullptr;

		ShapeType shapeType = inOverlapData->ShapeDataInstance.GetPropertyValue<ShapeType>("ShapeType");

		switch (shapeType)
		{
			case ShapeType::Box:
			{
				BoxOverlapInfo* boxOverlapInfo = hnew BoxOverlapInfo();
				boxOverlapInfo->HalfExtent = inOverlapData->ShapeDataInstance.GetPropertyValue<glm::vec3>("HalfExtent");
				shapeOverlapInfo = boxOverlapInfo;
				break;
			}
			case ShapeType::Sphere:
			{
				SphereOverlapInfo* sphereOverlapInfo = hnew SphereOverlapInfo();
				sphereOverlapInfo->Radius = inOverlapData->ShapeDataInstance.GetPropertyValue<float>("Radius");
				shapeOverlapInfo = sphereOverlapInfo;
				break;
			}
			case ShapeType::Capsule:
			{
				CapsuleOverlapInfo* capsuleOverlapInfo = hnew CapsuleOverlapInfo();
				capsuleOverlapInfo->HalfHeight = inOverlapData->ShapeDataInstance.GetPropertyValue<float>("HalfHeight");
				capsuleOverlapInfo->Radius = inOverlapData->ShapeDataInstance.GetPropertyValue<float>("Radius");
				shapeOverlapInfo = capsuleOverlapInfo;
				break;
			}
			case ShapeType::ConvexMesh:
			case ShapeType::TriangleMesh:
			case ShapeType::CompoundShape:
			case ShapeType::MutableCompoundShape:
			{
				WarnWithTrace("Can't do a shape overlap with Convex, Triangle or Compound shapes!");
				return false;
			}
		}

		if (shapeOverlapInfo == nullptr)
			return false;

		shapeOverlapInfo->Origin = inOverlapData->Origin;

		if (!inOverlapData->ExcludeEntities.IsEmpty())
		{
			shapeOverlapInfo->ExcludedEntities.clear();
			shapeOverlapInfo->ExcludedEntities.resize(inOverlapData->ExcludeEntities.Length());

			for (uint64_t entityID : inOverlapData->ExcludeEntities)
				shapeOverlapInfo->ExcludedEntities.emplace_back(entityID);
		}

		SceneQueryHit* hitArray;
		int32_t overlapCount = GetPhysicsScene()->OverlapShape(shapeOverlapInfo, &hitArray);

		if (overlapCount == 0)
			return 0;

		if (overlapCount > 0 && !inOverlapData->RequiredComponentTypes.IsEmpty())
		{
			for (size_t i = 0; i < size_t(overlapCount); i++)
			{
				Entity entity = scene->GetEntityWithUUID(hitArray[i].HitEntity);

				for (auto reflectionType : inOverlapData->RequiredComponentTypes)
				{
					Coral::Type& componentType = reflectionType;

					if (!componentType)
					{
						ErrorWithTrace("Why did you feel the need to pass a \"null\" as a required component?");
						overlapCount = 0;
						break;
					}

#ifdef HZ_DEBUG
					auto& baseType = componentType.GetBaseType();

					bool validComponentFilter = false;

					if (baseType)
					{
						Coral::ScopedString parentNameStr = baseType.GetFullName();
						std::string parentName = parentNameStr;
						validComponentFilter = parentName.find("Hazel.") != std::string::npos && parentName.find("Component") != std::string::npos;
					}

					if (!validComponentFilter)
					{
						Coral::ScopedString typeName = componentType.GetFullName();
						ErrorWithTrace("Physics.OverlapShape - {0} does not inherit from Hazel.Component!", std::string(typeName));
						overlapCount = 0;
						break;
					}
#endif

					if (!s_HasComponentFuncs[componentType](entity))
					{
						overlapCount = 0;
						break;
					}
				}
			}
		}

		if (overlapCount != 0 && (outHits->IsEmpty() || outHits->Length() < overlapCount))
			*outHits = Coral::Array<SceneQueryHitInterop>::New(overlapCount);

		for (size_t i = 0; i < overlapCount; i++)
		{
			SceneQueryHitInterop hitData;
			hitData.HitEntity = hitArray[i].HitEntity;
			hitData.Position = hitArray[i].Position;
			hitData.Normal = hitArray[i].Normal;
			hitData.Distance = hitArray[i].Distance;

			const auto& scriptEngine = ScriptEngine::GetInstance();

			auto createMeshShape = [&scriptEngine](std::string_view meshShapeClass, const MeshColliderComponent& colliderComp) -> Coral::ManagedObject
			{
				const auto colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(colliderComp.ColliderAsset);
				const auto colliderMesh = AssetManager::GetAsset<Asset>(colliderAsset->ColliderMesh);

				if (colliderMesh->GetAssetType() == AssetType::StaticMesh)
				{
					const auto* staticMeshType = scriptEngine.GetTypeByName("Hazel.StaticMesh");
					auto staticMeshInstance = staticMeshType->CreateInstance(uint64_t(colliderComp.ColliderAsset));

					const auto* convexMeshShapeType = scriptEngine.GetTypeByName(meshShapeClass);
					return convexMeshShapeType->CreateInstance(staticMeshInstance);
				}
				else if (colliderMesh->GetAssetType() == AssetType::Mesh)
				{
					const auto* meshType = scriptEngine.GetTypeByName("Hazel.Mesh");
					auto meshInstance = meshType->CreateInstance(uint64_t(colliderComp.ColliderAsset));

					const auto* convexMeshShapeType = scriptEngine.GetTypeByName(meshShapeClass);
					return convexMeshShapeType->CreateInstance(meshInstance);
				}

				return {};
			};

			if (hitArray[i].HitCollider)
			{
				Coral::ManagedObject shapeInstance;
				glm::vec3 offset(0.0f);

				switch (hitArray[i].HitCollider->GetType())
				{
					case ShapeType::Box:
					{
						Entity hitEntity = GetEntity(hitArray[i].HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<BoxColliderComponent>();
						offset = colliderComp.Offset;

						glm::vec3 halfSize = hitArray[i].HitCollider.As<BoxShape>()->GetHalfSize();
						const auto* boxShape = scriptEngine.GetTypeByName("Hazel.BoxShape");
						shapeInstance = boxShape->CreateInstance(halfSize);
						break;
					}
					case ShapeType::Sphere:
					{
						Entity hitEntity = GetEntity(hitArray[i].HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<SphereColliderComponent>();
						offset = colliderComp.Offset;

						float radius = hitArray[i].HitCollider.As<SphereShape>()->GetRadius();
						const auto* sphereShape = scriptEngine.GetTypeByName("Hazel.SphereShape");
						shapeInstance = sphereShape->CreateInstance(radius);
						break;
					}
					case ShapeType::Capsule:
					{
						Entity hitEntity = GetEntity(hitArray[i].HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<CapsuleColliderComponent>();
						offset = colliderComp.Offset;

						Ref<CapsuleShape> capsuleShape = hitArray[i].HitCollider.As<CapsuleShape>();
						float height = capsuleShape->GetHeight();
						float radius = capsuleShape->GetRadius();
						const auto* sphereShape = scriptEngine.GetTypeByName("Hazel.CapsuleShape");
						shapeInstance = sphereShape->CreateInstance(height, radius);
						break;
					}
					case ShapeType::ConvexMesh:
					{
						Entity hitEntity = GetEntity(hitArray[i].HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<MeshColliderComponent>();
						shapeInstance = createMeshShape("Hazel.ConvexMeshShape", colliderComp);
						break;
					}
					case ShapeType::TriangleMesh:
					{
						Entity hitEntity = GetEntity(hitArray[i].HitEntity);
						const auto& colliderComp = hitEntity.GetComponent<MeshColliderComponent>();
						shapeInstance = createMeshShape("Hazel.TriangleMeshShape", colliderComp);
						break;
					}
				}

				if (shapeInstance.IsValid())
				{
					const auto* colliderType = scriptEngine.GetTypeByName("Hazel.Collider");
					hitData.HitCollider = colliderType->CreateInstance(hitArray[i].HitEntity, shapeInstance, offset);
				}

				(*outHits)[i] = hitData;
			}
		}

		hdelete shapeOverlapInfo;
		return overlapCount;
	}

	void Physics_GetGravity(glm::vec3* outGravity)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_ASSERT(scene, "No active scene!");
		*outGravity = scene->GetPhysicsScene()->GetGravity();
	}

	void Physics_SetGravity(glm::vec3* inGravity)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_ASSERT(scene, "No active scene!");
		scene->GetPhysicsScene()->SetGravity(*inGravity);
	}

	void Physics_AddRadialImpulse(glm::vec3* inOrigin, float radius, float strength, EFalloffMode falloff, Coral::Bool32 velocityChange)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_ASSERT(scene, "No active scene!");
		scene->GetPhysicsScene()->AddRadialImpulse(*inOrigin, radius, strength, falloff, velocityChange);
	}
}
