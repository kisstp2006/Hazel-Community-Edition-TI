#include "hzpch.h"
#include "GenericPropertyEdit.h"

namespace Hazel::Properties
{
	PropertyEditGroup::PropertyEditGroup(std::string_view groupName)
		: GroupName(groupName)
	{
	}

	PropertyEditGroup::~PropertyEditGroup()
	{
		if (m_PropertySet)
			m_PropertySetDeleter(m_PropertySet);
	}

	bool PropertyEditGroup::DisplayEdit(Flags<EEditOptions> transientFlags)
	{
		bool modified = false;

		if (m_IsSubgroup)
			ImGui::Columns(1);

		const bool inlineInner = Options.IsSet(EEditGroupOptions::InlineInner);

		auto drawProps = [&]
		{
			ImGuiEx::BeginPropertyGrid();

			for (auto& prop : Properties)
			{
				modified |= prop->DisplayEdit(transientFlags);
			}

			ImGuiEx::EndPropertyGrid();
		};
		
		if (inlineInner)
		{
			drawProps();
		}
		else if (ImGuiEx::PropertyGridHeader(GroupName))
		{
			drawProps();
			ImGuiEx::EndTreeNode();
		}

		if (m_IsSubgroup)
			ImGui::Columns(2);

		return modified;
	}

	bool PropertyEditGroup::DisplayGroupEdit(Flags<EEditGroupOptions> transientGroupFlags, Flags<EEditOptions> transientFlags)
	{
		Options = transientGroupFlags;
		return DisplayEdit(transientFlags);
	}

} // namespace Hazel::Properties
