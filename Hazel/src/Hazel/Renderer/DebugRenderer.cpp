#include "hzpch.h"
#include "DebugRenderer.h"

namespace Hazel {

	void DebugRenderer::DrawLine(const glm::vec3& p0, const glm::vec3& p1, const glm::vec4& color, bool onTop)
	{
		m_RenderQueue.emplace_back([p0, p1, color, onTop](Ref<Renderer2D> renderer)
		{
			renderer->DrawLine(p0, p1, color, onTop);
		});
	}

	void DebugRenderer::DrawCircle(const glm::vec3& centre, const glm::vec3& rotation, float radius, const glm::vec4& color, bool onTop)
	{
		m_RenderQueue.emplace_back([centre, rotation, radius, color, onTop](Ref<Renderer2D> renderer)
		{
			renderer->DrawCircle(centre, rotation, radius, color, onTop);
		});
	}

	void DebugRenderer::DrawTransform(const glm::mat4& transform, float scale, bool onTop)
	{
		m_RenderQueue.emplace_back([transform, scale, onTop](Ref<Renderer2D> renderer)
		{
			renderer->DrawTransform(transform, scale, onTop);
		});
	}

	void DebugRenderer::DrawQuadBillboard(const glm::vec3& translation, const glm::vec2& size, const glm::vec4& color)
	{
		m_RenderQueue.emplace_back([translation, size, color](Ref<Renderer2D> renderer)
		{
			renderer->DrawQuadBillboard(translation, size, color);
		});
	}

#if HZ_HAS_SPATIAL_AUDIO
	void DebugRenderer::DrawPlane(const glm::vec3& position, const glm::vec3& normal, const glm::vec2& extent, bool drawNormal, const glm::vec4& color)
	{
		m_RenderQueue.emplace_back([position, normal, extent, drawNormal, color](Ref<Renderer2D> renderer)
		{
			renderer->DrawRotatedQuad(position, extent, normal, color);

			if (drawNormal)
				renderer->DrawLine(position, position + normal * 0.5f, glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
		});
	}

	void DebugRenderer::DrawQuad(const std::array<glm::vec3, 4>& verts, const glm::vec4& color)
	{
		m_RenderQueue.emplace_back([verts, color](Ref<Renderer2D> renderer)
		{
			renderer->DrawQuad(verts, color);
		});
	}

	void DebugRenderer::DrawCircle(const glm::vec3& p0, const glm::vec3& rotation, float radius, const glm::vec4& color)
	{
		m_RenderQueue.emplace_back([p0, rotation, radius, color](Ref<Renderer2D> renderer)
		{
			renderer->DrawCircle(p0, rotation, radius, color);
		});
	}

	void DebugRenderer::DrawAABB(const AABB& aabb, const glm::mat4& transform, const glm::vec4& color /*= glm::vec4(1.0f)*/)
	{
		m_RenderQueue.emplace_back([aabb, transform, color](Ref<Renderer2D> renderer)
		{
			renderer->DrawAABB(aabb, transform, color);
		});
	}

	void DebugRenderer::DrawString(std::string_view string, const glm::vec3& position, float maxWidth, const glm::vec4& color)
	{
		m_RenderQueue.emplace_back([str = std::string(string), position, maxWidth, color](Ref<Renderer2D> renderer)
		{
			renderer->DrawString(str, position, maxWidth, color);
		});
	}
#endif

	void DebugRenderer::SetLineWidth(float thickness)
	{
		m_RenderQueue.emplace_back([thickness](Ref<Renderer2D> renderer)
		{
			renderer->SetLineWidth(thickness);
		});
	}

}
