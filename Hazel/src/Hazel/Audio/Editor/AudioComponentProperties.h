#pragma once

#include "Hazel/Editor/Properties/PropertyDefinitions.h"

namespace Hazel
{
	struct AudioComponent;
	class Scene;
}

namespace Hazel::Properties
{
	struct PropertyEditGroup;

	struct AudioComponentParameterEdit
	{
		explicit AudioComponentParameterEdit(AudioComponent& parameters, Ref<Scene> sceneContext);
		~AudioComponentParameterEdit();

		bool DisplayEdit(Flags<Properties::EEditGroupOptions> groupFlags, Flags<Properties::EEditOptions> flags);

		std::unique_ptr<PropertyEditGroup> Edit{ nullptr };
		AudioComponent& Component;
		Ref<Scene> SceneContext;
	};

} // namespace Hazel
