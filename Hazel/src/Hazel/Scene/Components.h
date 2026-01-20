#pragma once

#include "Hazel/Animation/AnimationGraph.h"
#include "Hazel/Asset/Asset.h"
#include "Hazel/Asset/MeshColliderAsset.h"
#include "Hazel/Core/UUID.h"
#include "Hazel/Math/Math.h"
#include "Hazel/Physics/PhysicsTypes.h"
#include "Hazel/Renderer/MaterialAsset.h"
#include "Hazel/Renderer/Mesh.h"
#include "Hazel/Renderer/SceneEnvironment.h"
#include "Hazel/Renderer/Texture.h"
#include "Hazel/Reflection/TypeRegistry.h"
#include "Hazel/Reflection/TypeDescriptor.h"
#include "Hazel/Scene/SceneCamera.h"
#include "Hazel/Scene/EntityDomain.h"
#include "Hazel/Script/CSharpObject.h"

#ifndef HZ_HEADLESS
#include "Hazel/Audio/Audio.h"
#include "Hazel/Audio/AudioComponent.h"
#include "Hazel/Audio/SoundObject.h"
#include "Hazel/Audio/DSP/Reverb/ReverbParameters.h"
#endif

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/norm.hpp>
#include <glm/gtx/quaternion.hpp>

#include <limits>

// ADDING A NEW COMPONENT
// ----------------------
// If you add a new type of component, there are several pieces of code that need updating:
// 1) Add new component here (obviously).
// 2) If appropriate, update SceneHierarchy panel to render the new component, and to allow new component to be added (via "Add Component" menu).
// 3) Update SceneSerializer to (de)serialize the new component.
// 4) Add component to Hazel::CopyableComponents registry (CopyableComponents.h) as appropriate.
//    If you do NOT add to CopyableComponents, then you need to explicitly handle component copying in
//       - Scene::DuplicateEntity()
//       - Scene::CreatePrefabEntity()
//       - Scene::CopyTo()
//       - Prefab::CreatePrefabFromEntity()
// 5) If you want "reflection" for the component (e.g. so you can use that for serialization or building UI), then "describe" the component in the Hazel::Type namespace at the bottom of this file.
// 6) If the component is to be accessible from C# go to https://docs.hazelengine.com/Scripting/Extending/ExposingComponents.html and follow the steps outlined there

#if HZ_HAS_SPATIAL_AUDIO
namespace Hazel::SpatialAudio::BeamTracing {
	class PartitionedGeometry;
}
#endif // HZ_HAS_SPATIAL_AUDIO


namespace Hazel {

	struct IDComponent
	{
		UUID ID = 0;
	};

	struct DomainComponent
	{
		EntityDomain Domain = EntityDomain::Client;

		DomainComponent() = default;
		DomainComponent(const DomainComponent& other) = default;
		DomainComponent(EntityDomain domain)
			: Domain(domain) {}

		operator EntityDomain& () { return Domain; }
		operator const EntityDomain () const { return Domain; }
	};

	struct TagComponent
	{
		std::string Tag;

		TagComponent() = default;
		TagComponent(const TagComponent& other) = default;
		TagComponent(const std::string& tag)
			: Tag(tag) {}

		operator std::string& () { return Tag; }
		operator const std::string& () const { return Tag; }
	};

	struct RelationshipComponent
	{
		UUID ParentHandle = 0;
		std::vector<UUID> Children;

		RelationshipComponent() = default;
		RelationshipComponent(const RelationshipComponent& other) = default;
		RelationshipComponent(UUID parent)
			: ParentHandle(parent) {}
	};

	struct PrefabComponent
	{
		UUID PrefabID = 0;
		UUID EntityID = 0;
	};

	struct TransformComponent
	{
		glm::vec3 Translation = { 0.0f, 0.0f, 0.0f };
		glm::vec3 Scale = { 1.0f, 1.0f, 1.0f };
	private:
		// These are private so that you are forced to set them via
		// SetRotation() or SetRotationEuler()
		// This avoids situation where one of them gets set and the other is forgotten.
		//
		// Why do we need both a quat and Euler angle representation for rotation?
		// Because Euler suffers from gimbal lock -> rotations should be stored as quaternions.
		//
		// BUT: quaternions are confusing, and humans like to work with Euler angles.
		// We cannot store just the quaternions and translate to/from Euler because the conversion
		// Euler -> quat -> Euler is not invariant.
		//
		// It's also sometimes useful to be able to store rotations > 360 degrees which
		// quats do not support.
		//
		// Accordingly, we store Euler for "editor" stuff that humans work with, 
		// and quats for everything else.  The two are maintained in-sync via the SetRotation()
		// methods.
		glm::vec3 RotationEuler = { 0.0f, 0.0f, 0.0f };
		glm::quat Rotation = { 1.0f, 0.0f, 0.0f, 0.0f };

	public:
		TransformComponent() = default;
		TransformComponent(const TransformComponent& other) = default;
		TransformComponent(const glm::vec3& translation)
			: Translation(translation)
		{
		}

		glm::mat4 GetTransform() const
		{
			return glm::translate(glm::mat4(1.0f), Translation)
				* glm::toMat4(Rotation)
				* glm::scale(glm::mat4(1.0f), Scale);
		}

		void SetTransform(const glm::mat4& transform)
		{
			Math::DecomposeTransform(transform, Translation, Rotation, Scale);
			RotationEuler = glm::eulerAngles(Rotation);
		}

		glm::vec3 GetRotationEuler() const
		{
			return RotationEuler;
		}

		void SetRotationEuler(const glm::vec3& euler)
		{
			RotationEuler = euler;
			Rotation = glm::quat(RotationEuler);
		}

		glm::quat GetRotation() const
		{
			return Rotation;
		}

		void SetRotation(const glm::quat& quat)
		{
			// wrap given euler angles to range [-pi, pi]
			auto wrapToPi = [](glm::vec3 v)
			{
				return glm::mod(v + glm::pi<float>(), 2.0f * glm::pi<float>()) - glm::pi<float>();
			};

			auto originalEuler = RotationEuler;
			Rotation = quat;
			RotationEuler = glm::eulerAngles(Rotation);

			// A given quat can be represented by many Euler angles (technically infinitely many),
			// and glm::eulerAngles() can only give us one of them which may or may not be the one we want.
			// Here we have a look at some likely alternatives and pick the one that is closest to the original Euler angles.
			// This is an attempt to avoid sudden 180deg flips in the Euler angles when we SetRotation(quat).

			glm::vec3 alternate1 = { RotationEuler.x - glm::pi<float>(), glm::pi<float>() - RotationEuler.y, RotationEuler.z - glm::pi<float>() };
			glm::vec3 alternate2 = { RotationEuler.x + glm::pi<float>(), glm::pi<float>() - RotationEuler.y, RotationEuler.z - glm::pi<float>() };
			glm::vec3 alternate3 = { RotationEuler.x + glm::pi<float>(), glm::pi<float>() - RotationEuler.y, RotationEuler.z + glm::pi<float>() };
			glm::vec3 alternate4 = { RotationEuler.x - glm::pi<float>(), glm::pi<float>() - RotationEuler.y, RotationEuler.z + glm::pi<float>() };

			// We pick the alternative that is closest to the original value.
			float distance0 = glm::length2(wrapToPi(RotationEuler - originalEuler));
			float distance1 = glm::length2(wrapToPi(alternate1 - originalEuler));
			float distance2 = glm::length2(wrapToPi(alternate2 - originalEuler));
			float distance3 = glm::length2(wrapToPi(alternate3 - originalEuler));
			float distance4 = glm::length2(wrapToPi(alternate4 - originalEuler));

			float best = distance0;
			if (distance1 < best)
			{
				best = distance1;
				RotationEuler = alternate1;
			}
			if (distance2 < best)
			{
				best = distance2;
				RotationEuler = alternate2;
			}
			if (distance3 < best)
			{
				best = distance3;
				RotationEuler = alternate3;
			}
			if (distance4 < best)
			{
				best = distance4;
				RotationEuler = alternate4;
			}

			RotationEuler = wrapToPi(RotationEuler);
		}

		friend class SceneSerializer;
	};

	// Entity with this component is the "root" of a dynamic mesh
	struct MeshComponent
	{
		AssetHandle Mesh;
	};

	// Tags entities that are part of a dynamic mesh hierarchy
	struct MeshTagComponent
	{
		UUID MeshEntity;
	};

	// The actual (sub)meshes of a dynamic mesh
	struct SubmeshComponent
	{
		AssetHandle Mesh;
		Ref<Hazel::MaterialTable> MaterialTable = Ref<Hazel::MaterialTable>::Create();
		std::vector<UUID> BoneEntityIds; // TODO: (0x) BoneEntityIds should be a separate component (not all meshes need this).  If mesh is rigged, these are the entities whose transforms will used to "skin" the rig.
		uint32_t SubmeshIndex = 0;
		bool Visible = true;

		SubmeshComponent() = default;
		SubmeshComponent(const SubmeshComponent& other)
			: Mesh(other.Mesh), MaterialTable(Ref<Hazel::MaterialTable>::Create(other.MaterialTable)), BoneEntityIds(other.BoneEntityIds), SubmeshIndex(other.SubmeshIndex), Visible(other.Visible)
		{}
		SubmeshComponent(AssetHandle mesh, uint32_t submeshIndex = 0)
			: Mesh(mesh), SubmeshIndex(submeshIndex)
		{}
	};

	struct StaticMeshComponent
	{
		AssetHandle StaticMesh;
		Ref<Hazel::MaterialTable> MaterialTable = Ref<Hazel::MaterialTable>::Create();
		bool Visible = true;

		StaticMeshComponent() = default;
		StaticMeshComponent(const StaticMeshComponent& other)
			: StaticMesh(other.StaticMesh), MaterialTable(Ref<Hazel::MaterialTable>::Create(other.MaterialTable)), Visible(other.Visible)
		{
		}
		StaticMeshComponent(AssetHandle staticMesh)
			: StaticMesh(staticMesh) {}
	};

	struct AnimationComponent
	{
		AssetHandle AnimationGraphHandle;
		std::vector<UUID> BoneEntityIds; // AnimationGraph refers to a skeleton.  Skeleton has a collection of bones.  Each bone affects the transform of an entity. These are those entities.
		glm::mat3 RootBoneTransform; // Transform of the animated root bone relative to the entity that this AnimationComponent belongs to.  This is used to rotate/scale root motion before applying it to the entity.
		Ref<AnimationGraph::AnimationGraph> AnimationGraph;

		// Note: generally if you copy an AnimationComponent, then you will need to:
		// a) Reset the bone entity ids (e.g.to point to copied entities that the copied component belongs to).  See Scene::DuplicateEntity()
		// b) Create a new independent AnimationGraph instance.  See Scene::DuplicateEntity()
	};

	struct ScriptComponent
	{
		UUID ScriptID = 0;
		CSharpObject Instance;
		std::vector<uint32_t> FieldIDs;

		// NOTE(Peter): Gets set to true when OnCreate has been called for this entity
		bool IsRuntimeInitialized = false;
	};

	struct CameraComponent
	{
		enum class Type { None = -1, Perspective, Orthographic };
		Type ProjectionType;

		SceneCamera Camera;
		bool Primary = true;

		CameraComponent() = default;
		CameraComponent(const CameraComponent& other) = default;

		operator SceneCamera& () { return Camera; }
		operator const SceneCamera& () const { return Camera; }
	};

	struct SpriteRendererComponent
	{
		glm::vec4 Color = { 1.0f, 1.0f, 1.0f, 1.0f };
		AssetHandle Texture = 0;
		float TilingFactor = 1.0f;
		glm::vec2 UVStart{ 0.0f, 0.0f };
		glm::vec2 UVEnd{ 1.0f, 1.0f };
		bool ScreenSpace = false;

		SpriteRendererComponent() = default;
		SpriteRendererComponent(const SpriteRendererComponent& other) = default;
	};

	struct TextComponent
	{
		std::string TextString = "";
		size_t TextHash = 0;

		// Font
		AssetHandle FontHandle;
		glm::vec4 Color = { 1.0f, 1.0f, 1.0f, 1.0f };
		float LineSpacing = 0.0f;
		float Kerning = 0.0f;

		// Layout
		float MaxWidth = 10.0f;

		bool ScreenSpace = false;
		bool DropShadow = false;
		float ShadowDistance = 0.0f;
		glm::vec4 ShadowColor = { 0.0f, 0.0f, 0.0f, 1.0f };

		TextComponent() = default;
		TextComponent(const TextComponent& other) = default;
	};

	struct RigidBody2DComponent
	{
		enum class Type { None = -1, Static, Dynamic, Kinematic };
		Type BodyType;
		bool FixedRotation = false;
		float Mass = 1.0f;
		float LinearDrag = 0.01f;
		float AngularDrag = 0.05f;
		float GravityScale = 1.0f;
		bool IsBullet = false;
		// Storage for runtime
		void* RuntimeBody = nullptr;

		RigidBody2DComponent() = default;
		RigidBody2DComponent(const RigidBody2DComponent& other) = default;
	};

	struct BoxCollider2DComponent
	{
		glm::vec2 Offset = { 0.0f,0.0f };
		glm::vec2 Size = { 0.5f, 0.5f };

		float Density = 1.0f;
		float Friction = 1.0f;

		// Storage for runtime
		void* RuntimeFixture = nullptr;

		BoxCollider2DComponent() = default;
		BoxCollider2DComponent(const BoxCollider2DComponent& other) = default;
	};

	struct CircleCollider2DComponent
	{
		glm::vec2 Offset = { 0.0f,0.0f };
		float Radius = 1.0f;

		float Density = 1.0f;
		float Friction = 1.0f;

		// Storage for runtime
		void* RuntimeFixture = nullptr;

		CircleCollider2DComponent() = default;
		CircleCollider2DComponent(const CircleCollider2DComponent& other) = default;
	};

	struct RigidBodyComponent
	{
		EBodyType BodyType = EBodyType::Static;
		uint32_t LayerID = 0;
		bool EnableDynamicTypeChange = false;

		float Mass = 1.0f;
		float LinearDrag = 0.01f;
		float AngularDrag = 0.05f;
		bool DisableGravity = false;
		bool IsTrigger = false;
		ECollisionDetectionType CollisionDetection = ECollisionDetectionType::Discrete;

		glm::vec3 InitialLinearVelocity = glm::vec3(0.0f);
		glm::vec3 InitialAngularVelocity = glm::vec3(0.0f);

		float MaxLinearVelocity = 500.0f;
		float MaxAngularVelocity = 50.0f;

		EActorAxis LockedAxes = EActorAxis::None;

		RigidBodyComponent() = default;
		RigidBodyComponent(const RigidBodyComponent& other) = default;
	};

	// A physics actor specifically tailored to character movement
	// For now we support capsule character volume only
	struct CharacterControllerComponent
	{
		float SlopeLimitDeg;
		float StepOffset;
		uint32_t LayerID = 0;
		bool DisableGravity = false;
		bool ControlMovementInAir = false;
		bool ControlRotationInAir = false;
	};

	struct CompoundColliderComponent
	{
		bool IncludeStaticChildColliders = true;
		bool IsImmutable = true;

		std::vector<UUID> CompoundedColliderEntities;
	};

	struct BoxColliderComponent
	{
		glm::vec3 HalfSize = { 0.5f, 0.5f, 0.5f };
		glm::vec3 Offset = { 0.0f, 0.0f, 0.0f };
		
		ColliderMaterial Material;
	};

	struct SphereColliderComponent
	{
		float Radius = 0.5f;
		glm::vec3 Offset = { 0.0f, 0.0f, 0.0f };
		
		ColliderMaterial Material;
	};

	struct CapsuleColliderComponent
	{
		float Radius = 0.5f;
		float HalfHeight = 0.5f;
		glm::vec3 Offset = { 0.0f, 0.0f, 0.0f };
		
		ColliderMaterial Material;
	};

	struct MeshColliderComponent
	{
		AssetHandle ColliderAsset = 0;
		uint32_t SubmeshIndex = 0;
		bool UseSharedShape = false;
		ColliderMaterial Material;
		ECollisionComplexity CollisionComplexity = ECollisionComplexity::Default;

		MeshColliderComponent() = default;
		MeshColliderComponent(const MeshColliderComponent& other) = default;
		MeshColliderComponent(AssetHandle colliderAsset, uint32_t submeshIndex = 0)
			: ColliderAsset(colliderAsset), SubmeshIndex(submeshIndex)
		{
		}
	};

	enum class LightType
	{
		None = 0, Directional = 1, Point = 2, Spot = 3
	};

	struct DirectionalLightComponent
	{
		glm::vec3 Radiance = { 1.0f, 1.0f, 1.0f };
		float Intensity = 1.0f;
		bool CastShadows = true;
		bool SoftShadows = true;
		float LightSize = 0.5f; // For PCSS
		float ShadowAmount = 1.0f;
	};

	struct PointLightComponent
	{
		glm::vec3 Radiance = { 1.0f, 1.0f, 1.0f };
		float Intensity = 1.0f;
		float LightSize = 0.5f; // For PCSS
		float MinRadius = 1.f;
		float Radius = 10.f;
		bool CastsShadows = true;
		bool SoftShadows = true;
		float Falloff = 1.f;
	};

	struct SpotLightComponent
	{
		glm::vec3 Radiance{ 1.0f };
		float Intensity = 1.0f;
		float Range = 10.0f;
		float Angle = 60.0f;
		float AngleAttenuation = 5.0f;
		bool CastsShadows = false;
		bool SoftShadows = false;
		float Falloff = 1.0f;
	};

	struct SkyLightComponent
	{
		AssetHandle SceneEnvironment;
		float Intensity = 1.0f;
		float Lod = 0.0f;

		bool DynamicSky = false;
		glm::vec3 TurbidityAzimuthInclination = { 2.0, 0.0, 0.0 };
	};

	struct TileRendererComponent
	{
		AssetHandle StaticMesh;
		uint32_t Width = 128;
		uint32_t Height = 128;

		std::vector<Ref<Hazel::MaterialTable>> Materials{ 1 }; // Width * Height material IDs
		std::vector<uint8_t> MaterialIDs{ 1 }; // Width * Height material IDs

		TileRendererComponent()
		{
			Materials[0] = Ref<Hazel::MaterialTable>::Create();
		}
	};

#ifndef HZ_HEADLESS
	struct AudioListenerComponent
	{
		//int ListenerID = -1;
		bool Active = false;
		float ConeInnerAngleInRadians = 6.283185f; /* 360 degrees. */;
		float ConeOuterAngleInRadians = 6.283185f; /* 360 degrees. */;
		float ConeOuterGain = 0.0f;

		// Trnsient. Caching transform to check if it has changed
		Audio::Transform CachedTransform;
	};

#if HZ_HAS_SPATIAL_AUDIO
	struct SourceReflectionComponent
	{
		// TODO: can be transient, or serialized but validated when deserialized and/or scene play starts
		// TODO: potentially replace by Room ID for faster lookups
		// Transient
		UUID RoomEntity = 0;

		// TODO: per submesh
		uint32_t AcousticMaterialID = 0;

		// TODO: convex polygon cache?
		// TODO: handle submeshes
	};

	inline bool operator==(const SourceReflectionComponent& lhs, const SourceReflectionComponent& rhs)
	{
		return lhs.RoomEntity == rhs.RoomEntity && lhs.AcousticMaterialID == rhs.AcousticMaterialID;
	}

	struct RoomSpaceComponent
	{
		// Transient
		SpatialAudio::BeamTracing::PartitionedGeometry* Geometry;
		Flag NeedUpdate;

		// TODO
		// ER Bus
		// Static vs Dynamic reflections
	};

	struct LateReverbComponent
	{
		float SendLevel = 1.0f;
		float FadeRate = 1.0f;
		float Priority = 1.0f;

		// TODO: reverb presets (when we have a proper reverb)
		Audio::ReverbParameters ReverbParameters;

		// TODO: move these to AuxBus object, and add AuxBus ref property here instead of this and ReverbParameters
		bool SpatializationEnabled = true;
		Ref<SpatializationConfig> Spatialization{ nullptr };
	};
#endif // HZ_HAS_SPATIAL_AUDIO
#endif // HZ_HEADLESS

	namespace Type
	{
#ifndef HZ_HEADLESS
#if HZ_HAS_SPATIAL_AUDIO
		DESCRIBED(SourceReflectionComponent,
			&SourceReflectionComponent::RoomEntity,
			&SourceReflectionComponent::AcousticMaterialID);

		DESCRIBED(RoomSpaceComponent);

		DESCRIBED(LateReverbComponent,
			&LateReverbComponent::SendLevel,
			&LateReverbComponent::FadeRate,
			&LateReverbComponent::Priority,
			&LateReverbComponent::ReverbParameters,
			&LateReverbComponent::SpatializationEnabled,
			&LateReverbComponent::Spatialization);
#endif // HZ_HAS_SPATIAL_AUDIO

		DESCRIBED(AudioListenerComponent,
			&AudioListenerComponent::Active,
			&AudioListenerComponent::ConeInnerAngleInRadians,
			&AudioListenerComponent::ConeOuterAngleInRadians,
			&AudioListenerComponent::ConeOuterGain);
#endif // HZ_HEADLESS
	}

	//==============================================================================
	// This can be transformed into a class with internal TypeRegistry
	// NOTE: JP. this registry is used for things requiring the types to be "DESCRIBED"
	using ComponentTypeRegistry = TypeRegistry<
#ifndef HZ_HEADLESS
		AudioComponent
		, AudioListenerComponent
#if HZ_HAS_SPATIAL_AUDIO
		, RoomSpaceComponent
		, SourceReflectionComponent
		, LateReverbComponent
#endif // HZ_HAS_SPATIAL_AUDIO
#endif // HZ_HEADLESS
	>;

}
