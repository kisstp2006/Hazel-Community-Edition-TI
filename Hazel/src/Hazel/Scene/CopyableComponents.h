#pragma once

#include "Components.h"

#include "Hazel/Reflection/TypeRegistry.h"

namespace Hazel {
	// Add here any components that can be copied independently of any others.
	// Scene::DuplicateEntity() and Scene::CreatePrefabEntity() invokes copy on the component types
	// listed here.
	// If a component depends on other components (which, ideally should be avoided),
	// you cannot add it here, and must handle duplication explicitly
	// in Scene::DuplicateEntity() and Scene::CreatePrefabEntity()
	using CopyableComponents = TypeRegistry
	<
		// IDComponent,                 // This one not copyable. Is auto-generated and is always unique.
		// RelationshipComponent,       // This one not copyable. It's a bit special and is explicitly maintained by DuplicateEntity(), CreatePrefabEntity(), etc.
		TagComponent,
		DomainComponent,
		TransformComponent,
		MeshComponent,
		MeshTagComponent,
		SubmeshComponent,
		StaticMeshComponent,
		AnimationComponent,
		ScriptComponent,
		CameraComponent,
		SpriteRendererComponent,
		TileRendererComponent,
		TextComponent,
		RigidBody2DComponent,
		BoxCollider2DComponent,
		CircleCollider2DComponent,
		//RigidBodyComponent,           // RigidBodyComponent must be copied after Transform and Colliders have been set
		//CharacterControllerComponent, // CharacterControllerComponent must be copied after Transform and Colliders have been set
		CompoundColliderComponent,
		BoxColliderComponent,
		SphereColliderComponent,
		CapsuleColliderComponent,
		MeshColliderComponent,
		DirectionalLightComponent,
		PointLightComponent,
		SpotLightComponent,
		SkyLightComponent,
#ifndef HZ_HEADLESS	
		AudioComponent,
		AudioListenerComponent,
#if HZ_HAS_SPATIAL_AUDIO
		* SourceReflectionComponent,
		* RoomSpaceComponent,
		* LateReverbComponent,
#endif // HZ_HAS_SPATIAL_AUDIO
#endif HZ_HEADLESS
		PrefabComponent                // Excluded from copy in DuplicateEntity()
	> ;
}
