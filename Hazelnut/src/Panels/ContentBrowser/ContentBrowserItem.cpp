#include "ContentBrowserItem.h"

#include "Panels/ContentBrowserPanel.h"

#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Core/Input.h"
#include "Hazel/Editor/AssetEditorPanel.h"
#include "Hazel/Editor/EditorApplicationSettings.h"
#include "Hazel/Editor/EditorResources.h"
#include "Hazel/Editor/SelectionManager.h"
#include "Hazel/ImGui/ImGuiEx.h"
#include "Hazel/Utilities/FileSystem.h"

// TEMP
#include "Hazel/Asset/MeshRuntimeSerializer.h"

#include <imgui_internal.h>

#include <cstdint>
#include <format>

namespace Hazel {

	static char s_RenameBuffer[MAX_INPUT_BUFFER_LENGTH];

	ContentBrowserItem::ContentBrowserItem(ItemType type, AssetHandle id, const std::string& name, const Ref<Texture2D>& icon)
		: m_Type(type), m_ID(id), m_FileName(name), m_Icon(icon)
	{
		m_DisplayName = m_FileName;
		if (m_FileName.size() > 25)
			m_DisplayName = m_FileName.substr(0, 25) + "...";
	}

	void ContentBrowserItem::OnRenderBegin()
	{
		ImGui::PushID(&m_ID);
		ImGui::BeginGroup();
	}

	CBItemActionResult ContentBrowserItem::OnRender(Ref<ContentBrowserPanel> context)
	{
		CBItemActionResult result;

		const auto& editorSettings = EditorApplicationSettings::Get();
		const float thumbnailSize = float(editorSettings.ContentBrowserThumbnailSize);
		const bool displayAssetType = editorSettings.ContentBrowserShowAssetTypes;

		SetDisplayNameFromFileName();

		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

		const float edgeOffset = 4.0f;

		const float textLineHeight = ImGui::GetTextLineHeightWithSpacing() * 2.0f + edgeOffset * 2.0f;
		const float infoPanelHeight = std::max(displayAssetType ? thumbnailSize * 0.5f : textLineHeight, textLineHeight);

		const ImVec2 topLeft = ImGui::GetCursorScreenPos();
		const ImVec2 thumbBottomRight = { topLeft.x + thumbnailSize, topLeft.y + thumbnailSize };
		const ImVec2 infoTopLeft = { topLeft.x,				 topLeft.y + thumbnailSize };
		const ImVec2 bottomRight = { topLeft.x + thumbnailSize, topLeft.y + thumbnailSize + infoPanelHeight };

		auto drawShadow = [](const ImVec2& topLeft, const ImVec2& bottomRight, bool directory)
		{
			auto* drawList = ImGui::GetWindowDrawList();
			const ImRect itemRect = ImGuiEx::RectOffset(ImRect(topLeft, bottomRight), 1.0f, 1.0f);
			drawList->AddRect(itemRect.Min, itemRect.Max, Colors::Theme::propertyField, 6.0f, directory ? 0 : ImDrawFlags_RoundCornersBottom, 2.0f);
		};

		const bool isFocused = ImGui::IsWindowFocused();

		const bool isSelected = SelectionManager::IsSelected(context->GetUUID(), m_ID);

		// Fill background
		//----------------

		if (m_Type != ItemType::Directory)
		{
			auto* drawList = ImGui::GetWindowDrawList();

			// Draw shadow
			drawShadow(topLeft, bottomRight, false);

			// Draw background
			drawList->AddRectFilled(topLeft, thumbBottomRight, Colors::Theme::backgroundDark);
			drawList->AddRectFilled(infoTopLeft, bottomRight, Colors::Theme::groupHeader, 6.0f, ImDrawFlags_RoundCornersBottom);
		}
		else if (ImGui::ItemHoverable(ImRect(topLeft, bottomRight), ImGui::GetID(&m_ID)) || isSelected)
		{
			// If hovered or selected directory

			// Draw shadow
			drawShadow(topLeft, bottomRight, true);

			auto* drawList = ImGui::GetWindowDrawList();
			drawList->AddRectFilled(topLeft, bottomRight, Colors::Theme::groupHeader, 6.0f);
		}


		// Thumbnail
		//==========
		// TODO: replace with actual Asset Thumbnail interface

		Ref<ThumbnailCache> thumbnailCache = context->GetThumbnailCache();
		ImGui::InvisibleButton("##thumbnailButton", ImVec2{ thumbnailSize, thumbnailSize });
		if (thumbnailCache->HasThumbnail(m_ID))
		{
			ImVec2 uv0{ 0, 1 }, uv1{ 1, 0 };
			if (AssetManager::GetAssetType(m_ID) == AssetType::Texture)
			{
				uv0 = { 0, 0 };
				uv1 = { 1, 1 };
			}

			Ref<Image2D> thumbnailImage = thumbnailCache->GetThumbnailImage(m_ID);
			uint32_t textureWidth = thumbnailImage->GetWidth();
			uint32_t textureHeight = thumbnailImage->GetHeight();

			float widthDiff = 0.0f, heightDiff = 0.0f;
			if (textureWidth > textureHeight)
			{
				float verticalAspectRatio = (float)thumbnailImage->GetHeight() / (float)thumbnailImage->GetWidth();
				heightDiff = (thumbnailSize - thumbnailSize * verticalAspectRatio);
			}
			else
			{
				float horizontalAspectRatio = (float)thumbnailImage->GetWidth() / (float)thumbnailImage->GetHeight();
				widthDiff = (thumbnailSize - thumbnailSize * horizontalAspectRatio);
			}
			
			ImRect thumbnailRect = ImGuiEx::RectExpanded(ImGuiEx::GetItemRect(), -widthDiff * 0.5f, -heightDiff * 0.5f);

			ImGuiEx::DrawButtonImage(thumbnailImage,
				IM_COL32(255, 255, 255, 225),
				IM_COL32(255, 255, 255, 255),
				IM_COL32(255, 255, 255, 255),
				ImGuiEx::RectExpanded(thumbnailRect, -6.0f, -6.0f), uv0, uv1);

#if 0
			std::string memoryUsage = Utils::BytesToString(thumbnailImage->GetGPUMemoryUsage());
			if (ImGui::IsItemHovered())
			{
				ImGui::BeginTooltip();
				ImGui::Text("Thumbnail mem: %s", memoryUsage.c_str());
				ImGui::EndTooltip();
			}
#endif
		}
		else
		{
			ImGuiEx::DrawButtonImage(m_Icon, IM_COL32(255, 255, 255, 225),
				IM_COL32(255, 255, 255, 255),
				IM_COL32(255, 255, 255, 255),
				ImGuiEx::RectExpanded(ImGuiEx::GetItemRect(), -6.0f, -6.0f));
		}

		// Info Panel
		//-----------

		auto renamingWidget = [&]
		{
			ImGui::SetKeyboardFocusHere();
			ImGui::InputText("##rename", s_RenameBuffer, MAX_INPUT_BUFFER_LENGTH);

			if (ImGui::IsItemDeactivatedAfterEdit() || Input::IsKeyDown(KeyCode::Enter))
			{
				Rename(s_RenameBuffer);
				m_IsRenaming = false;
				SetDisplayNameFromFileName();
				result.Set(ContentBrowserAction::Renamed, true);
			}
		};

		ImGuiEx::ShiftCursor(edgeOffset, edgeOffset);
		if (m_Type == ItemType::Directory)
		{
			ImGui::BeginVertical((std::string("InfoPanel") + m_DisplayName).c_str(), ImVec2(thumbnailSize - edgeOffset * 2.0f, infoPanelHeight - edgeOffset));
			{
				// Centre align directory name
				ImGui::BeginHorizontal(m_FileName.c_str(), ImVec2(thumbnailSize - 2.0f, 0.0f));
				ImGui::Spring();
				{
					ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + (thumbnailSize - edgeOffset * 3.0f));
					const float textWidth = std::min(ImGui::CalcTextSize(m_DisplayName.c_str()).x, thumbnailSize);
					if (m_IsRenaming)
					{
						ImGui::SetNextItemWidth(thumbnailSize - edgeOffset * 3.0f);
						renamingWidget();
					}
					else
					{
						ImGui::SetNextItemWidth(textWidth);
						ImGui::Text(m_DisplayName.c_str());
					}
					ImGui::PopTextWrapPos();
				}
				ImGui::Spring();
				ImGui::EndHorizontal();

				ImGui::Spring();
			}
			ImGui::EndVertical();
		}
		else
		{
			ImGui::BeginVertical((std::string("InfoPanel") + m_DisplayName).c_str(), ImVec2(thumbnailSize - edgeOffset * 3.0f, infoPanelHeight - edgeOffset));
			{
				ImGui::BeginHorizontal("label", ImVec2(0.0f, 0.0f));

				ImGui::SuspendLayout();
				ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + (thumbnailSize - edgeOffset * 2.0f));
				if (m_IsRenaming)
				{
					ImGui::SetNextItemWidth(thumbnailSize - edgeOffset * 3.0f);
					renamingWidget();
				}
				else
				{
					ImGui::Text(m_DisplayName.c_str());
				}
				ImGui::PopTextWrapPos();
				ImGui::ResumeLayout();

				ImGui::Spring();
				ImGui::EndHorizontal();
			}
			ImGui::Spring();
			if (displayAssetType)
			{
				ImGuiEx::ShiftCursorX(edgeOffset);
				ImGui::BeginHorizontal("assetType", ImVec2(0.0f, 0.0f));
				ImGui::Spring();
				{
					const AssetMetadata& metadata = Project::GetEditorAssetManager()->GetMetadata(m_ID);
					auto assetType = Utils::String::ToUpperCopy(Utils::AssetTypeToString(metadata.Type));
					ImGuiEx::ScopedColour textColour(ImGuiCol_Text, Colors::Theme::textDarker);
					if (thumbnailSize < 128)
					{
						ImGuiEx::Fonts::PushFont("ExtraSmall");
						if (metadata.Type == AssetType::AnimationGraph) // because it isn't guaranteed to fit on all thumb sizes
							assetType = "ANIMGRAPH";
					}
					else
						ImGuiEx::Fonts::PushFont("Small");
					ImGui::TextUnformatted(assetType.c_str());
					ImGuiEx::Fonts::PopFont();
				}
				ImGui::EndHorizontal();

				ImGui::Spring(-1.0f, edgeOffset);
			}
			ImGui::EndVertical();
		}
		ImGuiEx::ShiftCursor(-edgeOffset, -edgeOffset);

		if (!m_IsRenaming)
		{
			if (Input::IsKeyDown(KeyCode::F2) && isSelected && isFocused)
				StartRenaming();
		}
		
		ImGui::PopStyleVar(); // ItemSpacing

		// End of the Item Group
		//======================
		ImGui::EndGroup();

		// Draw outline
		//-------------

		if (isSelected || ImGui::IsItemHovered())
		{
			ImRect itemRect = ImGuiEx::GetItemRect();
			auto* drawList = ImGui::GetWindowDrawList();

			if (isSelected)
			{
				const bool mouseDown = ImGui::IsMouseDown(ImGuiMouseButton_Left) && ImGui::IsItemHovered();
				ImColor colTransition = ImGuiEx::ColourWithMultipliedValue(Colors::Theme::selection, 0.8f);

				drawList->AddRect(itemRect.Min, itemRect.Max,
								  mouseDown ? ImColor(colTransition) : ImColor(Colors::Theme::selection), 6.0f,
								  m_Type == ItemType::Directory ? 0 : ImDrawFlags_RoundCornersBottom, 1.0f);
			}
			else // isHovered
			{
				if (m_Type != ItemType::Directory)
				{
					drawList->AddRect(itemRect.Min, itemRect.Max,
									  Colors::Theme::muted, 6.0f,
									  ImDrawFlags_RoundCornersBottom, 1.0f);
				}
			}
		}


		// Mouse Events handling
		//======================

		UpdateDrop(context, result);

		bool dragging = false;
		if (dragging = ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
		{
			m_IsDragging = true;

			const auto& selectionStack = SelectionManager::GetSelections(context->GetUUID());
			if (!SelectionManager::IsSelected(context->GetUUID(), m_ID))
				result.Set(ContentBrowserAction::ClearSelections, true);

			auto& currentItems = ContentBrowserPanel::Get().GetCurrentItems();

			if (!selectionStack.empty())
			{
				for (const auto& selectedItemHandles : selectionStack)
				{
					size_t index = currentItems.FindItem(selectedItemHandles);
					if (index == ContentBrowserItemList::InvalidItem)
						continue;

					const auto& item = currentItems[index];
					ImGuiEx::Image(item->GetIcon(), ImVec2(20, 20));
					ImGui::SameLine();
					const auto& name = item->GetName();
					ImGui::TextUnformatted(name.c_str());
				}

				ImGui::SetDragDropPayload("asset_payload", selectionStack.data(), sizeof(AssetHandle) * selectionStack.size());
			}

			result.Set(ContentBrowserAction::Selected, true);
			ImGui::EndDragDropSource();
		}

		if (ImGui::IsItemHovered())
		{
			result.Set(ContentBrowserAction::Hovered, true);

			if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && !m_IsRenaming)
			{
				result.Set(ContentBrowserAction::Activated, true);
			}
			else
			{
				bool action = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
				const bool isSelected = SelectionManager::IsSelected(context->GetUUID(), m_ID);
				bool skipBecauseDragging = m_IsDragging && isSelected;
				if (action && !skipBecauseDragging)
				{
					if (m_JustSelected)
						m_JustSelected = false;

					if (isSelected && Input::IsKeyDown(KeyCode::LeftControl) && !m_JustSelected)
					{
						result.Set(ContentBrowserAction::Deselected, true);
					}

					if (!isSelected)
					{
						result.Set(ContentBrowserAction::Selected, true);
						m_JustSelected = true;
					}

					if (!Input::IsKeyDown(KeyCode::LeftControl) && !Input::IsKeyDown(KeyCode::LeftShift) && m_JustSelected)
						result.Set(ContentBrowserAction::ClearSelections, true);

					if (Input::IsKeyDown(KeyCode::LeftShift))
						result.Set(ContentBrowserAction::SelectToHere, true);
				}
			}
		}

		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 4.0f));
		if (ImGui::BeginPopupContextItem("CBItemContextMenu"))
		{
			result.Set(ContentBrowserAction::Selected, true);
			OnContextMenuOpen(context, result);
			ImGui::EndPopup();
		}
		ImGui::PopStyleVar();

		m_IsDragging = dragging;

		return result;
	}

	void ContentBrowserItem::OnRenderEnd()
	{
		ImGui::PopID();
		ImGui::NextColumn();
	}

	void ContentBrowserItem::StartRenaming()
	{
		if (m_IsRenaming)
			return;

		memset(s_RenameBuffer, 0, MAX_INPUT_BUFFER_LENGTH);
		memcpy(s_RenameBuffer, m_FileName.c_str(), m_FileName.size());
		m_IsRenaming = true;
	}

	void ContentBrowserItem::StopRenaming()
	{
		m_IsRenaming = false;
		SetDisplayNameFromFileName();
		memset(s_RenameBuffer, 0, MAX_INPUT_BUFFER_LENGTH);
	}

	void ContentBrowserItem::Rename(const std::string& newName)
	{
		OnRenamed(newName);
	}

	void ContentBrowserItem::SetDisplayNameFromFileName()
	{
		const auto& editorSettings = EditorApplicationSettings::Get();
		const float thumbnailSize = static_cast<float>(editorSettings.ContentBrowserThumbnailSize);

		int maxCharacters = static_cast<int>(0.00152587f * (thumbnailSize * thumbnailSize)); // 0.00152587f is a magic number that is gained from graphing this equation in desmos and setting the y=25 at x=128

		if (m_FileName.size() > maxCharacters)
			m_DisplayName = m_FileName.substr(0, maxCharacters) + " ...";
		else
			m_DisplayName = m_FileName;
	}

	void ContentBrowserItem::OnContextMenuOpen(Ref<ContentBrowserPanel> context, CBItemActionResult& actionResult)
	{
		if (ImGui::MenuItem("Reload"))
			actionResult.Set(ContentBrowserAction::Reload, true);

		if (SelectionManager::GetSelectionCount(context->GetUUID()) == 1 && ImGui::MenuItem("Rename"))
			actionResult.Set(ContentBrowserAction::StartRenaming, true);

		if (ImGui::MenuItem("Copy"))
			actionResult.Set(ContentBrowserAction::Copy, true);

		if (ImGui::MenuItem("Duplicate"))
			actionResult.Set(ContentBrowserAction::Duplicate, true);

		if (ImGui::MenuItem("Delete"))
			actionResult.Set(ContentBrowserAction::OpenDeleteDialog, true);

		ImGui::Separator();

		if (ImGui::MenuItem("Show In Explorer"))
			actionResult.Set(ContentBrowserAction::ShowInExplorer, true);

		if (ImGui::MenuItem("Open Externally"))
			actionResult.Set(ContentBrowserAction::OpenExternal, true);

		RenderCustomContextItems();
	}

	ContentBrowserDirectory::ContentBrowserDirectory(const Ref<DirectoryInfo>& directoryInfo)
		: ContentBrowserItem(ContentBrowserItem::ItemType::Directory, directoryInfo->Handle, directoryInfo->FilePath.filename().string(), EditorResources::FolderIcon), m_DirectoryInfo(directoryInfo)
	{
	}

	ContentBrowserDirectory::~ContentBrowserDirectory()
	{
	}

	void ContentBrowserDirectory::OnRenamed(const std::string& newName)
	{
		auto target = Project::GetActive()->GetAssetDirectory() / m_DirectoryInfo->FilePath;
		auto destination = Project::GetActive()->GetAssetDirectory() / m_DirectoryInfo->FilePath.parent_path() / newName;

		if (Utils::String::ToLowerCopy(newName) == Utils::String::ToLowerCopy(target.filename().string()))
		{
			auto tmp = Project::GetActive()->GetAssetDirectory() / m_DirectoryInfo->FilePath.parent_path() / "TempDir";
			FileSystem::Rename(target, tmp);
			target = tmp;
		}

		if (!FileSystem::Rename(target, destination))
		{
			HZ_CORE_ERROR("Couldn't rename {0} to {1}!", m_DirectoryInfo->FilePath.filename().string(), newName);
		}
	}

	void ContentBrowserDirectory::UpdateDrop(Ref<ContentBrowserPanel> context, CBItemActionResult& actionResult)
	{
		if (SelectionManager::IsSelected(context->GetUUID(), m_ID))
			return;

		if (ImGui::BeginDragDropTarget())
		{
			const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("asset_payload");

			if (payload)
			{
				auto& currentItems = ContentBrowserPanel::Get().GetCurrentItems();
				uint32_t count = payload->DataSize / sizeof(AssetHandle);

				for (uint32_t i = 0; i < count; i++)
				{
					AssetHandle assetHandle = *(((AssetHandle*)payload->Data) + i);
					size_t index = currentItems.FindItem(assetHandle);
					if (index != ContentBrowserItemList::InvalidItem)
					{
						if (currentItems[index]->Move(m_DirectoryInfo->FilePath))
						{
							actionResult.Set(ContentBrowserAction::Refresh, true);
							currentItems.erase(assetHandle);
						}
					}
				}
			}

			ImGui::EndDragDropTarget();
		}
	}

	void ContentBrowserDirectory::Delete()
	{
		ContentBrowserPanel::Get().DeleteDirectory(m_DirectoryInfo);
	}

	bool ContentBrowserDirectory::Move(const std::filesystem::path& destination)
	{
		bool wasMoved = FileSystem::MoveFile(Project::GetActive()->GetAssetDirectory() / m_DirectoryInfo->FilePath, Project::GetActive()->GetAssetDirectory() / destination);
		if (!wasMoved)
			return false;

		return true;
	}

	ContentBrowserAsset::ContentBrowserAsset(const AssetMetadata& assetInfo, const Ref<Texture2D>& icon)
		: ContentBrowserItem(ContentBrowserItem::ItemType::Asset, assetInfo.Handle, assetInfo.FilePath.stem().string(), icon), m_AssetInfo(assetInfo)
	{
	}

	ContentBrowserAsset::~ContentBrowserAsset()
	{

	}

	void ContentBrowserAsset::Delete()
	{
		auto filepath = Project::GetEditorAssetManager()->GetFileSystemPath(m_AssetInfo);
		bool deleted = FileSystem::DeleteFile(filepath);
		if (!deleted)
		{
			HZ_CORE_ERROR("Couldn't delete {0}", m_AssetInfo.FilePath);
			return;
		}

		auto currentDirectory = ContentBrowserPanel::Get().GetDirectory(m_AssetInfo.FilePath.parent_path());
		currentDirectory->Assets.erase(std::remove(currentDirectory->Assets.begin(), currentDirectory->Assets.end(), m_AssetInfo.Handle), currentDirectory->Assets.end());

		Project::GetEditorAssetManager()->OnAssetDeleted(m_AssetInfo.Handle);
	}

	bool ContentBrowserAsset::Move(const std::filesystem::path& destination)
	{
		auto filepath = Project::GetEditorAssetManager()->GetFileSystemPath(m_AssetInfo);
		bool wasMoved = FileSystem::MoveFile(filepath, Project::GetActive()->GetAssetDirectory() / destination);
		if (!wasMoved)
		{
			HZ_CORE_ERROR("Couldn't move {0} to {1}", m_AssetInfo.FilePath, destination);
			return false;
		}

		Project::GetEditorAssetManager()->OnAssetRenamed(m_AssetInfo.Handle, destination / filepath.filename());
		return true;
	}

	void ContentBrowserAsset::OnRenamed(const std::string& newName)
	{
		auto filepath = Project::GetEditorAssetManager()->GetFileSystemPath(m_AssetInfo);
		const std::string extension = filepath.extension().string();
		std::filesystem::path newFilepath = std::format("{0}\\{1}{2}", filepath.parent_path().string(), newName, extension);

		std::string targetName = std::format("{0}{1}", newName, extension);
		if (Utils::String::ToLowerCopy(targetName) == Utils::String::ToLowerCopy(filepath.filename().string()))
		{
			FileSystem::RenameFilename(filepath, "temp-rename");
			filepath = std::format("{0}\\temp-rename{1}", filepath.parent_path().string(), extension);
		}

		if (FileSystem::RenameFilename(filepath, newName))
		{
			// Update AssetManager with new name
			Project::GetEditorAssetManager()->OnAssetRenamed(m_AssetInfo.Handle, newFilepath);
		}
		else
		{
			HZ_CORE_ERROR("Couldn't rename {0} to {1}!", filepath.filename().string(), newName);
		}
	}

}
