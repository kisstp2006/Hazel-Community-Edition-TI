#pragma once

#include "Renderer2D.h"

#include <vector>

namespace Hazel {

	//
	// Utility class which queues rendering work for once-per-frame
	// flushing by Scene (intended to be used for debug graphics)
	//
	class DebugRenderer : public RefCounted
	{
	public:
		using RenderQueue = std::vector<std::function<void(Ref<Renderer2D>)>>;
	public:
		DebugRenderer() = default;
		~DebugRenderer() = default;

		void DrawLine(const glm::vec3& p0, const glm::vec3& p1, const glm::vec4& color = glm::vec4(1.0f), bool onTop = false);
		void DrawCircle(const glm::vec3& centre, const glm::vec3& rotation, float radius, const glm::vec4& color = glm::vec4(1.0f), bool onTop = false);
		void DrawTransform(const glm::mat4& transform, float scale = 1.0f, bool onTop = false);

		void DrawQuadBillboard(const glm::vec3& translation, const glm::vec2& size, const glm::vec4& color = glm::vec4(1.0f));
#if HZ_HAS_SPATIAL_AUDIO
		void DrawPlane(const glm::vec3& position, const glm::vec3& normal, const glm::vec2& extent, bool drawNormal, const glm::vec4& color = glm::vec4(1.0f));
		void DrawQuad(const std::array<glm::vec3, 4>& verts, const glm::vec4& color = glm::vec4(1.0f));
		void DrawCircle(const glm::vec3& p0, const glm::vec3& rotation, float radius, const glm::vec4& color = glm::vec4(1.0f));
		void DrawAABB(const AABB& aabb, const glm::mat4& transform, const glm::vec4& color = glm::vec4(1.0f));
		void DrawString(std::string_view string, const glm::vec3& position, float maxWidth, const glm::vec4& color = glm::vec4(1.0f));
#endif
		
		void SetLineWidth(float thickness);

		RenderQueue& GetRenderQueue() { return m_RenderQueue; }
		void ClearRenderQueue() { m_RenderQueue.clear(); }
	private:
		RenderQueue m_RenderQueue;
	};

}
