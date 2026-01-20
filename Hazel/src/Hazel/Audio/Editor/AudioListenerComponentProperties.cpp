#include "hzpch.h"
#include "AudioListenerComponentProperties.h"
#include "CommonAudioProperties.h"
#include "Hazel/Scene/Components.h"
#include "Hazel/Scene/Scene.h"
#include "Hazel/Editor/Properties/GenericPropertyEdit.h"

namespace Hazel
{
	namespace Properties
	{
		template<>
		struct GenericPropertySet<AudioListenerComponent>
		{
			Property<bool> Active;
			PropDisplayDegrees<float> ConeInnerAngleInRadians{ {}, traits::DisplayName{ "Cone Inner Angle" } };
			PropDisplayDegrees<float> ConeOuterAngleInRadians{ {}, traits::DisplayName{ "Cone Outer Angle" } };
			PropGain<float> ConeOuterGain{ {}, traits::DisplayName{ "Outer Gain" } };

		};
		using AudioListenerComponentPropertySet = GenericPropertySet<AudioListenerComponent>;

	} // namespace Properties

	//==============================================================================
	namespace Type
	{
		HZ_DECLARE_PROPERTY_SET(Properties::AudioListenerComponentPropertySet,
			&Properties::AudioListenerComponentPropertySet::Active,
			&Properties::AudioListenerComponentPropertySet::ConeInnerAngleInRadians,
			&Properties::AudioListenerComponentPropertySet::ConeOuterAngleInRadians,
			&Properties::AudioListenerComponentPropertySet::ConeOuterGain
		);
	}

	namespace Properties {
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
		AudioListenerComponentParameterEdit::AudioListenerComponentParameterEdit(AudioListenerComponent& component, Ref<Scene> sceneContext)
			: Component(component), SceneContext(sceneContext)
		{
			auto* newEdit = PropertyEditGroup::CreateFrom(component);
			Edit.reset(newEdit);

			auto setActiveListener = [&](void* pointerToMember)
			{
				if (pointerToMember == &Component.Active)
				{
					if (Component.Active)
					{
						auto view = SceneContext->GetAllEntitiesWith<AudioListenerComponent>();
						for (auto ent : view)
						{
							Entity e{ ent, SceneContext.Raw() };
							e.GetComponent<AudioListenerComponent>().Active = false;
						}

						Component.Active = true;
					}
					else
					{
						// Fallback to using main camera as active listener
						// - in editor main camera is already the only allowed active listener (may change that in the future)
						// - in runtime it falls back to main camera in update loop if can't find other active listener
					}
				}
			};

			Edit->Callbacks.OnValueChanged.BindLambda(setActiveListener);
		}

		AudioListenerComponentParameterEdit::~AudioListenerComponentParameterEdit() = default;

		bool AudioListenerComponentParameterEdit::DisplayEdit(Flags<Properties::EEditGroupOptions> groupFlags, Flags<Properties::EEditOptions> flags)
		{
			return Edit->DisplayGroupEdit(groupFlags, flags);
		}

	} // namespace Properties
} // namespace Hazel
