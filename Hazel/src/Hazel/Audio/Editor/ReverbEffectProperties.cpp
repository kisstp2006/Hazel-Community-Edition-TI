#include "hzpch.h"
#include "ReverbEffectProperties.h"

#include "CommonAudioProperties.h"

#include "Hazel/Scene/Components.h"
#include "Hazel/Scene/Scene.h"

#include "Hazel/Editor/Properties/GenericPropertyEdit.h"

namespace Hazel
{
	namespace Properties
	{
		//==============================================================================
		/// Property Set for Reverb parameters
		/*	TODO: meta helper to create parameter set from described raw class

				Alternativelly we could use functions with matching names instead of
				Property<T> and call them to get the metadata.

				The metadata depends on the method (ImGui function) used to draw
				property edit.

		*/
		template<>
		struct GenericPropertySet<Audio::ReverbParameters>
		{
			Property<float> PreDelay{ {}, {.Min = 0.0f, .Max = 1000.0f }, { .Delta = 1.0f } };
			Property<float> RoomSize{ {}, {.Min = 0.0f, .Max = 0.98f }, { .Delta = 0.01f } };
			Property<float> Damp{ {}, {.Min = 0.0f, .Max = 2.0f }, { .Delta = 0.01f } };
			Property<float> Width{ {}, {.Min =  0.0f, .Max = 1.0f }, { .Delta = 0.01f } };
			PropGain<float> Wet{};
			PropGain<float> Dry{};

			// TODO: maybe just use static function to get default TProperties by name or something to avoid creating the whole set if not needed.
		};
		using ReverbPropertySet = GenericPropertySet<Audio::ReverbParameters>;

		template<>
		struct GenericPropertySet<LateReverbComponent>
		{
			PropGain<float> SendLevel{ .Max = 2.0f };
			Property<float> FadeRate{ {}, {.Min = 0.05f, .Max = 40.0f }, { .Delta = 0.1f } };
			Property<float> Priority{ {}, {.Min =  0.0f, .Max = 2.0f }};

			Property<bool> SpatializationEnabled{ nullptr };
		};
		using LateReverbComponentPropertySet = GenericPropertySet<LateReverbComponent>;

	} // namespace Properties

	//==============================================================================
	namespace Type
	{
		HZ_DECLARE_PROPERTY_SET(Properties::ReverbPropertySet,
					&Properties::ReverbPropertySet::PreDelay,
					&Properties::ReverbPropertySet::RoomSize,
					&Properties::ReverbPropertySet::Damp,
					&Properties::ReverbPropertySet::Width,
					&Properties::ReverbPropertySet::Wet,
					&Properties::ReverbPropertySet::Dry
		);
		
		HZ_DECLARE_PROPERTY_SET(Properties::LateReverbComponentPropertySet,
			&Properties::LateReverbComponentPropertySet::SendLevel,
			&Properties::LateReverbComponentPropertySet::FadeRate,
			&Properties::LateReverbComponentPropertySet::Priority,
			&Properties::LateReverbComponentPropertySet::SpatializationEnabled
		);
	}

	namespace Properties
	{
		//==============================================================================
#if 0 // Testing
		template<>
		bool DisplayCustomEdit(Audio::ReverbCustomProp& p)
		{
			bool modified = false;
			modified |= UI::Property("Custom Int", p.i, 0, 32);
			modified |= UI::Property("Custom Flost", p.f, 0.0f, -2.0f, 64.0f);
			return modified;
		};
#endif

		//==============================================================================
		ReverbParameterEdit::ReverbParameterEdit(Audio::ReverbParameters& parameters)
			: Parameters(parameters)
		{
			auto* newEdit = PropertyEditGroup::CreateFrom(parameters);
			Edit.reset(newEdit);
		}

		ReverbParameterEdit::~ReverbParameterEdit() = default;

		bool ReverbParameterEdit::DisplayEdit()
		{
			return Edit->DisplayEdit();
		}

		//==============================================================================
#if HZ_HAS_SPATIAL_AUDIO
		LateReverbComponentParameterEdit::LateReverbComponentParameterEdit(LateReverbComponent& component, Ref<Scene> sceneContext)
			: Component(component), SceneContext(sceneContext)
		{
			auto* newEdit = PropertyEditGroup::CreateFrom(component);
			Edit.reset(newEdit);
		}

		LateReverbComponentParameterEdit::~LateReverbComponentParameterEdit() = default;

		bool LateReverbComponentParameterEdit::DisplayEdit(Flags<Properties::EEditGroupOptions> groupFlags, Flags<Properties::EEditOptions> flags)
		{
			return Edit->DisplayGroupEdit(groupFlags, flags);
		}
#endif // HZ_HAS_SPATIAL_AUDIO


	} // namespace Properties
} // namespace Hazel
