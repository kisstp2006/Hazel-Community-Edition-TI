#include "SceneRendererPanel.h"

#include "Hazel/Core/Application.h"
#include "Hazel/Debug/Profiler.h"
#include "Hazel/ImGui/ImGuiEx.h"
#include "Hazel/Renderer/Renderer.h"

#include <imgui/imgui.h>

#include <format>

namespace Hazel {

	void SceneRendererPanel::OnImGuiRender(bool& isOpen)
	{
		HZ_PROFILE_FUNC();

		if (ImGui::Begin("Scene Renderer", &isOpen) && m_Context)
		{
			auto& options = m_Context->m_Options;

			ImGui::Text("Viewport Size: %d, %d", m_Context->m_ViewportWidth, m_Context->m_ViewportHeight);

			bool vsync = Application::Get().GetWindow()->IsVSync();
			if (ImGuiEx::Checkbox("Vsync", &vsync))
				Application::Get().GetWindow()->SetVSync(vsync);

			const float headerSpacingOffset = -(ImGui::GetStyle().ItemSpacing.y + 1.0f);
			const bool shadersTreeNode = ImGuiEx::PropertyGridHeader("Shaders", false);

			// TODO(Karim): Better placement of the button?
			const float lineHeight = GImGui->Font->FontSize + GImGui->Style.FramePadding.y * 2.0f;
			ImGui::SameLine(ImGui::GetWindowWidth() - lineHeight * 4.0f);
			if (ImGuiEx::Button("Reload All"))
			{
				auto& shaders = Renderer::GetShaderLibrary()->GetShaders();
				for (auto& [name, shader] : shaders)
					shader->Reload(true);
			}
			if (shadersTreeNode)
			{
				static std::string searchedString;
				ImGuiEx::Widgets::SearchWidget(searchedString);
				ImGui::Indent();
				auto& shaders = Renderer::GetShaderLibrary()->GetShaders();
				for (auto& [name, shader] : shaders)
				{
					if (!ImGuiEx::IsMatchingSearch(name, searchedString))
						continue;

					ImGui::Columns(2);
					ImGui::Text(name.c_str());
					ImGui::NextColumn();
					std::string buttonName = std::format("Reload##{0}", name);
					if (ImGui::Button(buttonName.c_str()))
						shader->Reload(true);
					ImGui::Columns(1);
				}
				ImGui::Unindent();
				ImGuiEx::EndTreeNode();
				ImGuiEx::ShiftCursorY(18.0f);
			}
			else
				ImGuiEx::ShiftCursorY(headerSpacingOffset);

			if (ImGuiEx::PropertyGridHeader("Render Statistics"))
			{
				const auto& commandBuffer = m_Context->m_CommandBuffer;
				const auto& gpuTimeQueries = m_Context->m_GPUTimeQueries;

				uint32_t frameIndex = Renderer::RT_GetCurrentFrameIndex();
				ImGui::Text("GPU time: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex));

				ImGui::Text("Dir Shadow Map Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.DirShadowMapPassQuery));
				ImGui::Text("Spot Shadow Map Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.SpotShadowMapPassQuery));
				ImGui::Text("Depth Pre-Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.DepthPrePassQuery));
				ImGui::Text("Hierarchical Depth: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.HierarchicalDepthQuery));
				ImGui::Text("Pre-Integration: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.PreIntegrationQuery));
				ImGui::Text("Light Culling Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.LightCullingPassQuery));
				ImGui::Text("Geometry Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.GeometryPassQuery));
				ImGui::Text("Pre-Convoluted Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.PreConvolutionQuery));
				ImGui::Text("GTAO Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.GTAOPassQuery));
				ImGui::Text("GTAO Denoise Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.GTAODenoisePassQuery));
				ImGui::Text("AO Composite Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.AOCompositePassQuery));
				ImGui::Text("Bloom Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.BloomComputePassQuery));
				ImGui::Text("SSR Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.SSRQuery));
				ImGui::Text("SSR Composite Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.SSRCompositeQuery));
				ImGui::Text("Jump Flood Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.JumpFloodPassQuery));
				ImGui::Text("Composite Pass: %.3fms", commandBuffer->GetExecutionGPUTime(frameIndex, gpuTimeQueries.CompositePassQuery));

				if (ImGuiEx::BeginTreeNode("Pipeline Statistics"))
				{
					const PipelineStatistics& pipelineStats = commandBuffer->GetPipelineStatistics(frameIndex);
					ImGui::Text("Input Assembly Vertices: %llu", pipelineStats.InputAssemblyVertices);
					ImGui::Text("Input Assembly Primitives: %llu", pipelineStats.InputAssemblyPrimitives);
					ImGui::Text("Vertex Shader Invocations: %llu", pipelineStats.VertexShaderInvocations);
					ImGui::Text("Clipping Invocations: %llu", pipelineStats.ClippingInvocations);
					ImGui::Text("Clipping Primitives: %llu", pipelineStats.ClippingPrimitives);
					ImGui::Text("Fragment Shader Invocations: %llu", pipelineStats.FragmentShaderInvocations);
					ImGui::Text("Compute Shader Invocations: %llu", pipelineStats.ComputeShaderInvocations);
					ImGuiEx::EndTreeNode();
				}

				ImGuiEx::EndTreeNode();
			}
			else
				ImGuiEx::ShiftCursorY(headerSpacingOffset);

			if (ImGuiEx::PropertyGridHeader("Visualization"))
			{
				ImGuiEx::BeginPropertyGrid();
				ImGuiEx::Property("Show Light Complexity", m_Context->RendererDataUB.ShowLightComplexity);
				ImGuiEx::Property("Show Shadow Cascades", m_Context->RendererDataUB.ShowCascades);
				// static int maxDrawCall = 1000;
				// UI::PropertySlider("Selected Draw", VulkanRenderer::GetSelectedDrawCall(), -1, maxDrawCall);
				// UI::Property("Max Draw Call", maxDrawCall);
				ImGuiEx::EndPropertyGrid();
				ImGuiEx::EndTreeNode();
			}
			else
				ImGuiEx::ShiftCursorY(headerSpacingOffset);

#if 0
			if (UI::PropertyGridHeader("Edge Detection"))
			{
				const float size = ImGui::GetContentRegionAvail().x;
				UI::Image(m_Context->m_EdgeDetectionPipeline->GetSpecification().RenderPass->GetSpecification().TargetFramebuffer->GetImage(), { size, size * (0.9f / 1.6f) }, { 0, 1 }, { 1, 0 });

				UI::EndTreeNode();
			}
#endif

			if (ImGuiEx::PropertyGridHeader("Ambient Occlusion"))
			{
				ImGuiEx::BeginPropertyGrid();
				ImGuiEx::Property("ShadowTolerance", options.AOShadowTolerance, 0.001f, 0.0f, 1.0f);
				ImGuiEx::EndPropertyGrid();

				if (ImGuiEx::BeginTreeNode("Ground-Truth Ambient Occlusion"))
				{
					ImGuiEx::BeginPropertyGrid();
					if (ImGuiEx::Property("Enable", options.EnableGTAO))
					{
						if (!options.EnableGTAO)
							*(int*)&options.ReflectionOcclusionMethod &= ~(int)ShaderDef::AOMethod::GTAO;

						// NOTE(Yan): updating shader defines causes Vulkan render pass issues, and we don't need them here any more,
						//            but probably worth looking into at some point
						// Renderer::SetGlobalMacroInShaders("__HZ_AO_METHOD", std::format("{}", ShaderDef::GetAOMethod(options.EnableGTAO)));
						// Renderer::SetGlobalMacroInShaders("__HZ_REFLECTION_OCCLUSION_METHOD", std::to_string((int)options.ReflectionOcclusionMethod));
					}
				
					ImGuiEx::Property("Radius", m_Context->GTAODataCB.EffectRadius, 0.001f, 0.1f, 10000.f);
					ImGuiEx::Property("Falloff Range", m_Context->GTAODataCB.EffectFalloffRange, 0.001f, 0.01f, 1.0f);
					ImGuiEx::Property("Radius Multiplier", m_Context->GTAODataCB.RadiusMultiplier, 0.001f, 0.3f, 3.0f);
					ImGuiEx::Property("Sample Distribution Power", m_Context->GTAODataCB.SampleDistributionPower, 0.001f, 1.0f, 3.0f);
					ImGuiEx::Property("Thin Occluder Compensation", m_Context->GTAODataCB.ThinOccluderCompensation, 0.001f, 0.0f, 0.7f);
					ImGuiEx::Property("Final Value Power", m_Context->GTAODataCB.FinalValuePower, 0.001f, 0.0f, 5.f);
					ImGuiEx::Property("Denoise Blur Beta", m_Context->GTAODataCB.DenoiseBlurBeta, 0.001f, 0.0f, 30.f);
					ImGuiEx::Property("Depth MIP Sampling Offset", m_Context->GTAODataCB.DepthMIPSamplingOffset, 0.005f, 0.0f, 30.f);
					ImGuiEx::PropertySlider("Denoise Passes", options.GTAODenoisePasses, 0, 8);
					if (ImGuiEx::Property("Half Resolution", m_Context->GTAODataCB.HalfRes))
						m_Context->m_NeedsResize = true;
					ImGuiEx::EndPropertyGrid();

					ImGuiEx::EndTreeNode();
				}
				
				ImGuiEx::EndTreeNode();
			}
			else
				ImGuiEx::ShiftCursorY(headerSpacingOffset);

			if (ImGuiEx::PropertyGridHeader("SSR"))
			{
				auto& ssrOptions = m_Context->m_SSROptions;

				ImGuiEx::BeginPropertyGrid();
				ImGuiEx::Property("Enable SSR", options.EnableSSR);
				ImGuiEx::Property("Enable Cone Tracing", ssrOptions.EnableConeTracing, "Enable rough reflections.");

				const static char* aoMethods[4] = { "Disabled", "Ground-Truth Ambient Occlusion", "Horizon-Based Ambient Occlusion", "All" };

				//TODO(Karim): Disable disabled methods in ImGui
				int methodIndex = ShaderDef::GetMethodIndex(options.ReflectionOcclusionMethod);
				if (ImGuiEx::PropertyDropdown("Reflection Occlusion method", aoMethods, 4, methodIndex))
				{
					options.ReflectionOcclusionMethod = ShaderDef::ROMETHODS[methodIndex];
					if ((int)options.ReflectionOcclusionMethod & (int)ShaderDef::AOMethod::GTAO)
						options.EnableGTAO = true;
					Renderer::SetGlobalMacroInShaders("__HZ_REFLECTION_OCCLUSION_METHOD", std::format("{}", (int)options.ReflectionOcclusionMethod));
					Renderer::SetGlobalMacroInShaders("__HZ_AO_METHOD", std::format("{}", (int)ShaderDef::GetAOMethod(options.EnableGTAO)));
				}

				ImGuiEx::Property("Brightness", ssrOptions.Brightness, 0.001f, 0.0f, 1.0f);
				ImGuiEx::Property("Depth Tolerance", ssrOptions.DepthTolerance, 0.01f, 0.0f, std::numeric_limits<float>::max());
				ImGuiEx::Property("Roughness Depth Tolerance", ssrOptions.RoughnessDepthTolerance, 0.33f, 0.0f, std::numeric_limits<float>::max(),
					"The higher the roughness the higher the depth tolerance.\nWorks best with cone tracing enabled.\nReduce as much as possible.");
				ImGuiEx::Property("Horizontal Fade In", ssrOptions.FadeIn.x, 0.005f, 0.0f, 10.0f);
				ImGuiEx::Property("Vertical Fade In", ssrOptions.FadeIn.y, 0.005f, 0.0f, 10.0f);
				ImGuiEx::Property("Facing Reflections Fading", ssrOptions.FacingReflectionsFading, 0.01f, 0.0f, 2.0f);
				ImGuiEx::Property("Luminance Factor", ssrOptions.LuminanceFactor, 0.001f, 0.0f, 2.0f, "Can break energy conservation law!");
				ImGuiEx::PropertySlider("Maximum Steps", ssrOptions.MaxSteps, 1, 200);
				if (ImGuiEx::Property("Half Resolution", ssrOptions.HalfRes))
					m_Context->m_NeedsResize = true;
				ImGuiEx::EndPropertyGrid();

				if (ImGuiEx::BeginTreeNode("Debug Views", false))
				{
					if (m_Context->m_ResourcesCreated)
					{
						const float size = ImGui::GetContentRegionAvail().x;
						ImGuiEx::Image(m_Context->m_SSRImage, { size, size * (0.9f / 1.6f) }, { 0, 1 }, { 1, 0 });
						static int32_t mip = 0;
						ImGuiEx::PropertySlider("Pre-convoluted Mip", mip, 0, (int)m_Context->m_PreConvolutedTexture.Texture->GetMipLevelCount() - 1);
						ImGuiEx::ImageMip(m_Context->m_PreConvolutedTexture.Texture->GetImage(), mip, { size, size * (0.9f / 1.6f) }, { 0, 1 }, { 1, 0 });

					}
					ImGuiEx::EndTreeNode();
				}
				ImGuiEx::EndTreeNode();
			}
			else
				ImGuiEx::ShiftCursorY(headerSpacingOffset);

			if (ImGuiEx::PropertyGridHeader("Bloom Settings"))
			{
				auto& bloomSettings = m_Context->m_BloomSettings;

				ImGuiEx::BeginPropertyGrid();
				ImGuiEx::Property("Bloom Enabled", bloomSettings.Enabled);
				ImGuiEx::Property("Threshold", bloomSettings.Threshold);
				ImGuiEx::Property("Knee", bloomSettings.Knee);
				ImGuiEx::Property("Upsample Scale", bloomSettings.UpsampleScale);
				ImGuiEx::Property("Intensity", bloomSettings.Intensity, 0.05f, 0.0f, 20.0f);
				ImGuiEx::Property("Dirt Intensity", bloomSettings.DirtIntensity, 0.05f, 0.0f, 20.0f);

				// TODO(Yan): move this to somewhere else
				ImGuiEx::Image(m_Context->m_BloomDirtTexture, ImVec2(64, 64));
				if (ImGui::IsItemHovered())
				{
					if (ImGui::IsItemClicked())
					{
						std::string filename = FileSystem::OpenFileDialog().string();
						if (!filename.empty())
						{
							m_Context->m_BloomDirtTexture = Texture2D::Create(TextureSpecification(), filename);
							m_Context->m_CompositePass->SetInput("u_BloomDirtTexture", m_Context->m_BloomDirtTexture);
						}
					}
				}

				ImGuiEx::EndPropertyGrid();
				ImGuiEx::EndTreeNode();
			}
			else
				ImGuiEx::ShiftCursorY(headerSpacingOffset);

			if (ImGuiEx::PropertyGridHeader("Depth of Field"))
			{
				auto& dofSettings = m_Context->m_DOFSettings;

				ImGuiEx::BeginPropertyGrid();
				ImGuiEx::Property("DOF Enabled", dofSettings.Enabled);
				if (ImGuiEx::Property("Focus Distance", dofSettings.FocusDistance, 0.1f, 0.0f, std::numeric_limits<float>::max()))
					dofSettings.FocusDistance = glm::max(dofSettings.FocusDistance, 0.0f);
				if (ImGuiEx::Property("Blur Size", dofSettings.BlurSize, 0.025f, 0.0f, 20.0f))
					dofSettings.BlurSize = glm::clamp(dofSettings.BlurSize, 0.0f, 20.0f);
				ImGuiEx::EndPropertyGrid();

				ImGuiEx::EndTreeNode();
			}

			if (ImGuiEx::PropertyGridHeader("Shadows"))
			{
				auto& rendererDataUB = m_Context->RendererDataUB;

				ImGuiEx::BeginPropertyGrid();
				ImGuiEx::Property("Soft Shadows", rendererDataUB.SoftShadows);
				ImGuiEx::Property("DirLight Size", rendererDataUB.Range, 0.01f);
				ImGuiEx::Property("Max Shadow Distance", rendererDataUB.MaxShadowDistance, 1.0f);
				ImGuiEx::Property("Shadow Fade", rendererDataUB.ShadowFade, 5.0f);
				ImGuiEx::EndPropertyGrid();
				if (ImGuiEx::BeginTreeNode("Cascade Settings"))
				{
					ImGuiEx::BeginPropertyGrid();
					ImGuiEx::Property("Cascade Fading", rendererDataUB.CascadeFading);
					ImGuiEx::Property("Cascade Transition Fade", rendererDataUB.CascadeTransitionFade, 0.05f, 0.0f, FLT_MAX);
					ImGuiEx::Property("Cascade Split", m_Context->CascadeSplitLambda, 0.01f);
					ImGuiEx::Property("CascadeNearPlaneOffset", m_Context->CascadeNearPlaneOffset, 0.1f, -FLT_MAX, 0.0f);
					ImGuiEx::Property("CascadeFarPlaneOffset", m_Context->CascadeFarPlaneOffset, 0.1f, 0.0f, FLT_MAX);
					ImGuiEx::Property("ScaleShadowToOrigin", m_Context->m_ScaleShadowCascadesToOrigin, 0.025f, 0.0f, 1.0f);
					ImGuiEx::Property("Use manual cascade splits", m_Context->m_UseManualCascadeSplits);
					if (m_Context->m_UseManualCascadeSplits)
					{
						ImGuiEx::Property("Cascade 0", m_Context->m_ShadowCascadeSplits[0], 0.025f, 0.0f);
						ImGuiEx::Property("Cascade 1", m_Context->m_ShadowCascadeSplits[1], 0.025f, 0.0f);
						ImGuiEx::Property("Cascade 2", m_Context->m_ShadowCascadeSplits[2], 0.025f, 0.0f);
						ImGuiEx::Property("Cascade 3", m_Context->m_ShadowCascadeSplits[3], 0.025f, 0.0f);

					}
					ImGuiEx::EndPropertyGrid();
					ImGuiEx::EndTreeNode();
				}
				if (ImGuiEx::BeginTreeNode("Shadow Map", false))
				{
					static int cascadeIndex = 0;
					auto fb = m_Context->m_DirectionalShadowMapPass[cascadeIndex]->GetTargetFramebuffer();
					auto image = fb->GetDepthImage();

					float size = ImGui::GetContentRegionAvail().x; // (float)fb->GetWidth() * 0.5f, (float)fb->GetHeight() * 0.5f
					ImGuiEx::BeginPropertyGrid();
					ImGuiEx::PropertySlider("Cascade Index", cascadeIndex, 0, 3);
					ImGuiEx::EndPropertyGrid();
					if (m_Context->m_ResourcesCreated)
					{
						ImGuiEx::Image(image, (uint32_t)cascadeIndex, { size, size }, { 0, 1 }, { 1, 0 });
					}
					ImGuiEx::EndTreeNode();
				}

				if (ImGuiEx::BeginTreeNode("Spotlight Shadow Map", false))
				{
					auto fb = m_Context->m_SpotShadowPass->GetTargetFramebuffer();
					auto image = fb->GetDepthImage();

					float size = ImGui::GetContentRegionAvail().x; // (float)fb->GetWidth() * 0.5f, (float)fb->GetHeight() * 0.5f
					if (m_Context->m_ResourcesCreated)
					{
						ImGuiEx::Image(image, { size, size }, { 0, 1 }, { 1, 0 });
					}
					ImGuiEx::EndTreeNode();
				}

				ImGuiEx::EndTreeNode();
			}
			else
				ImGuiEx::ShiftCursorY(headerSpacingOffset);

#if 0
			if (UI::BeginTreeNode("Compute Bloom"))
			{
				float size = ImGui::GetContentRegionAvailWidth();
				if (m_ResourcesCreated)
				{
					static int tex = 0;
					UI::PropertySlider("Texture", tex, 0, 2);
					static int mip = 0;
					auto [mipWidth, mipHeight] = m_BloomComputeTextures[tex]->GetMipSize(mip);
					std::string label = std::format("Mip ({0}x{1})", mipWidth, mipHeight);
					UI::PropertySlider(label.c_str(), mip, 0, m_BloomComputeTextures[tex]->GetMipLevelCount() - 1);
					UI::ImageMip(m_BloomComputeTextures[tex]->GetImage(), mip, { size, size * (1.0f / m_BloomComputeTextures[tex]->GetImage()->GetAspectRatio()) }, { 0, 1 }, { 1, 0 });
				}
				UI::EndTreeNode();
			}
#endif

			if (ImGuiEx::BeginTreeNode("Pipeline Resources", false))
			{
				if (m_Context->m_ResourcesCreated)
				{
					const float size = ImGui::GetContentRegionAvail().x;
					static int32_t mip = 0;
					ImGuiEx::PropertySlider("HZB Mip", mip, 0, (int)m_Context->m_HierarchicalDepthTexture.Texture->GetMipLevelCount() - 1);
					ImGuiEx::ImageMip(m_Context->m_HierarchicalDepthTexture.Texture->GetImage(), mip, { size, size * (0.9f / 1.6f) }, { 0, 1 }, { 1, 0 });

				}
				ImGuiEx::EndTreeNode();
			}

		}

		ImGui::End();
	}

}
