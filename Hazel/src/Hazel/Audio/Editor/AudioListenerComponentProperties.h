#pragma once

#include "Hazel/Editor/Properties/PropertyDefinitions.h"

namespace Hazel
{
	struct AudioListenerComponent;
	class Scene;
}

namespace Hazel::Properties
{
	struct PropertyEditGroup;

	struct AudioListenerComponentParameterEdit
	{
		explicit AudioListenerComponentParameterEdit(AudioListenerComponent& parameters, Ref<Scene> sceneContext);
		~AudioListenerComponentParameterEdit();

		bool DisplayEdit(Flags<Properties::EEditGroupOptions> groupFlags, Flags<Properties::EEditOptions> flags);

		std::unique_ptr<PropertyEditGroup> Edit{ nullptr };
		AudioListenerComponent& Component;
		Ref<Scene> SceneContext;
	};

} // namespace Hazel
