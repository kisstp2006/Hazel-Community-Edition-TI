#include "AssetManagerPanel.h"

#include "Hazel/Asset/AssetManager.h"
#include "Hazel/ImGui/ImGuiEx.h"

#include <format>

namespace Hazel {

	void AssetManagerPanel::OnImGuiRender(bool& isOpen)
	{
		if (ImGui::Begin("Asset Manager", &isOpen))
		{
			if (ImGuiEx::BeginTreeNode("Registry"))
			{
				static char searchBuffer[256];
				ImGuiEx::BeginPropertyGrid();
				static float regColumnWidth = 0.0f;
				if (regColumnWidth == 0.0f)
				{
					ImVec2 textSize = ImGui::CalcTextSize("Allow editing");
					regColumnWidth = textSize.x * 2.0f;
					ImGui::SetColumnWidth(0, regColumnWidth);
				}

				ImGuiEx::Property("Search", searchBuffer, 256);

				const auto& assetRegistry = Project::GetEditorAssetManager()->GetAssetRegistry();

				static bool s_AllowEditing = false;
				ImGuiEx::Property("Allow editing", s_AllowEditing);
				ImGuiEx::SetTooltip("WARNING! This will directly edit Asset Registry UUIDs - only use this if you know what you're doing");
				ImGuiEx::EndPropertyGrid();

				ImGui::BeginChild("RegistryEntries");
				{
					ImGuiEx::BeginPropertyGrid();
					static float columnWidth = 0.0f;
					if (columnWidth == 0.0f)
					{
						ImVec2 textSize = ImGui::CalcTextSize("File Path");
						columnWidth = textSize.x * 2.0f;
						ImGui::SetColumnWidth(0, columnWidth);
					}

					int id = 0;
					for (const auto& [h, metadata] : assetRegistry)
					{
						ImGui::PushID(id++);

						std::string handle = std::format("{0}", metadata.Handle);
						std::string filepath = metadata.FilePath.string();
						std::string type = Utils::AssetTypeToString(metadata.Type);
						if (searchBuffer[0] != 0)
						{
							std::string searchString = searchBuffer;
							Utils::String::ToLower(searchString);
							if (Utils::String::ToLowerCopy(handle).find(searchString) != std::string::npos
								|| Utils::String::ToLowerCopy(filepath).find(searchString) != std::string::npos
								|| Utils::String::ToLowerCopy(type).find(searchString) != std::string::npos)
							{
								if (s_AllowEditing)
									ImGuiEx::PropertyInput("Handle", (uint64_t&)metadata.Handle);
								else
									ImGuiEx::Property("Handle", (const std::string&)std::format("{}", metadata.Handle));
								ImGuiEx::Property("File Path", (const std::string&)filepath);
								ImGuiEx::Property("Type", (const std::string&)type);
								ImGuiEx::Separator();
							}
						}
						else
						{
							if (s_AllowEditing)
								ImGuiEx::PropertyInput("Handle", (uint64_t&)metadata.Handle);
							else
								ImGuiEx::Property("Handle", (const std::string&)std::format("{}", metadata.Handle));
							ImGuiEx::Property("File Path", (const std::string&)metadata.FilePath.string());
							ImGuiEx::Property("Type", (const std::string&)Utils::AssetTypeToString(metadata.Type));
							ImGuiEx::Separator();
						}

						ImGui::PopID();
					}
					ImGuiEx::EndPropertyGrid();
				}
				ImGui::EndChild();

				ImGuiEx::EndTreeNode();
			}
		}

		ImGui::End();
	}

}
