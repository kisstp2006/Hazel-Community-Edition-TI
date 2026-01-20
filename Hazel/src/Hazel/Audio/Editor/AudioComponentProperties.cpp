#include "hzpch.h"
#include "AudioComponentProperties.h"
#include "Hazel/Audio/AudioComponent.h"
#include "Hazel/Audio/AudioEvents/AudioCommandRegistry.h"

#include "Hazel/Editor/Properties/GenericPropertyEdit.h"
#include "Hazel/Scene/Scene.h"

#include "Hazel/ImGui/ImGuiWidgets.h"

namespace Hazel
{
	namespace Properties
	{
		template<>
		bool DisplayCustomEdit<Audio::CommandID>(std::string_view parameterName, Audio::CommandID& commandID)
		{
			bool modified = false;

			const auto& triggers = AudioCommandRegistry::GetRegistry<Audio::TriggerCommand>();
			auto foundElement = triggers.find(commandID);

			int32_t selected = foundElement != triggers.end() ? static_cast<int32_t>(std::distance(triggers.begin(), foundElement)) : -1;
			
			auto getTriggerName = [&triggers, &commandID](int32_t index)
			{
				if (index < 0)
				{
					if (!commandID)	return "";					// commandID is 0 - not assigned
					else			return "- invalid ID -";	// commandID is not 0 and not found in the registry
				}

				auto it = triggers.begin();
				std::advance(it, index);

				if (it != triggers.end())
					return it->second.DebugName.c_str();
				else
					return "";
			};

			if (ImGuiEx::PropertyItemList("Audio Event", static_cast<int32_t>(triggers.size()), selected, getTriggerName))
			{
				if (selected < 0)
				{
					commandID = Audio::CommandID::InvalidID();
				}
				else
				{
					auto it = triggers.begin();
					std::advance(it, selected);
					commandID = it->first;
				}

				modified = true;
			}
			return modified;
		}

		template<>
		struct GenericPropertySet<AudioComponent>
		{
			Property<std::string> StartEvent;
			// DisplayCustomEdit<Audio::CommandId> StartCommandID
			Property<bool> PlayOnAwake;
			Property<bool> StopIfEntityDestroyed;
			Property<float> VolumeMultiplier		{ {}, {.Min = 0.0f, .Max = 1.0f}, {.Delta = 0.01f } };		// TODO: switch to dBs in the future ?
			Property<float> PitchMultiplier			{ {}, {.Min = 0.001f, .Max = 24.0f}, {.Delta = 0.01f } };	// max pitch 24 is just an arbitrary number here
			Property<bool> AutoDestroy;

		};
		using AudioComponentPropertySet = GenericPropertySet<AudioComponent>;

	} // namespace Properties

	//==============================================================================
	namespace Type
	{
		HZ_DECLARE_PROPERTY_SET(Properties::AudioComponentPropertySet,
			&Properties::AudioComponentPropertySet::StartEvent,
			&Properties::AudioComponentPropertySet::PlayOnAwake,
			&Properties::AudioComponentPropertySet::StopIfEntityDestroyed,
			&Properties::AudioComponentPropertySet::VolumeMultiplier,
			&Properties::AudioComponentPropertySet::PitchMultiplier,
			&Properties::AudioComponentPropertySet::AutoDestroy
		);
	}

	namespace Properties {
		//==============================================================================
		AudioComponentParameterEdit::AudioComponentParameterEdit(AudioComponent& component, Ref<Scene> sceneContext)
			: Component(component), SceneContext(sceneContext)
		{
			auto* newEdit = PropertyEditGroup::CreateFrom(component);
			Edit.reset(newEdit);

			// For the legacy reasons we also use string value of the command, so when CommandID or StartEvent name changes,
			// we need to get the name from the registry or assign CommandID
			auto assignCommandIDOrName = [&](void* pointerToMember)
			{
				if (pointerToMember == &Component.StartCommandID)
				{
					if (AudioCommandRegistry::DoesCommandExist<Audio::TriggerCommand>(Component.StartCommandID))
					{
						Component.StartEvent = AudioCommandRegistry::GetCommand<Audio::TriggerCommand>(Component.StartCommandID).DebugName;
					}
					else
					{
						Component.StartEvent = "";
					}
				}
				else if (pointerToMember == &Component.StartEvent)
				{
					Component.StartCommandID = Audio::CommandID(Component.StartEvent.c_str());
				}
			};

			Edit->Callbacks.OnValueChanged.BindLambda(assignCommandIDOrName);
		}

		AudioComponentParameterEdit::~AudioComponentParameterEdit() = default;

		bool AudioComponentParameterEdit::DisplayEdit(Flags<Properties::EEditGroupOptions> groupFlags, Flags<Properties::EEditOptions> flags)
		{
			return Edit->DisplayGroupEdit(groupFlags, flags);
		}

	} // namespace Properties
} // namespace Hazel
