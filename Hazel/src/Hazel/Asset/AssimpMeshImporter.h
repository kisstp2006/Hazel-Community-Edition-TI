#pragma once

#include "Hazel/Renderer/Mesh.h"

#include <filesystem>

namespace Hazel {

#if defined(HZ_DIST) || defined(HZ_HEADLESS)
	class AssimpMeshImporter
	{
	public:
		AssimpMeshImporter(const std::filesystem::path& path) {}

		Ref<MeshSource> ImportToMeshSource() { return nullptr; }
		bool ImportSkeleton(Scope<Skeleton>& skeleton) { return false; }
		bool ImportAnimation(const std::string_view animationName, const Skeleton& skeleton, const bool extractRootMotion, uint32_t rootBoneIndex, const glm::bvec3& rootTranslationMask, const glm::bvec3& rootRotationMask, bool discardRootMotion, Scope<Animation>& animation) { return false; }
		bool IsCompatibleSkeleton(const std::string_view animationName, const Skeleton& skeleton) { return false; }
		uint32_t GetAnimationCount() { return 0; }
	private:
		void TraverseNodes(Ref<MeshSource> meshSource, void* assimpNode, uint32_t nodeIndex, const glm::mat4& parentTransform = glm::mat4(1.0f), uint32_t level = 0) {}
	private:
		const std::filesystem::path m_Path;
	};
#else
	class AssimpMeshImporter
	{
	public:
		AssimpMeshImporter(const std::filesystem::path& path);

		Ref<MeshSource> ImportToMeshSource();
		bool ImportAnimation(const std::string_view animationName, const Skeleton& skeleton, const bool extractRootMotion, uint32_t rootBoneIndex, const glm::bvec3& rootTranslationMask, const glm::bvec3& rootRotationMask, bool discardRootMotion, Scope<Animation>& animation);
		bool IsCompatibleSkeleton(const std::string_view animationName, const Skeleton& skeleton);
		uint32_t GetAnimationCount();
	private:
		void TraverseNodes(Ref<MeshSource> meshSource, void* assimpNode, uint32_t nodeIndex, const glm::mat4& parentTransform = glm::mat4(1.0f), uint32_t level = 0);
	private:
		const std::filesystem::path m_Path;
	};
#endif
}
