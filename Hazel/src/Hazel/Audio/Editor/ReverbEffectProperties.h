#pragma once

#include "Hazel/Audio/DSP/Reverb/ReverbParameters.h"
#include "Hazel/Editor/Properties/PropertyDefinitions.h"

namespace Hazel
{
	struct LateReverbComponent;
	class Scene;
}

namespace Hazel::Properties
{
	struct PropertyEditGroup;

	// Example of Reverb Parameter Properties
	struct ReverbParameterEdit
	{
		explicit ReverbParameterEdit(Audio::ReverbParameters& parameters);
		~ReverbParameterEdit();

		bool DisplayEdit();

	public:
		std::unique_ptr<PropertyEditGroup> Edit{ nullptr };
		Audio::ReverbParameters& Parameters;
	};

#if HZ_HAS_SPATIAL_AUDIO
	struct LateReverbComponentParameterEdit
	{
		explicit LateReverbComponentParameterEdit(LateReverbComponent& parameters, Ref<Scene> sceneContext);
		~LateReverbComponentParameterEdit();

		bool DisplayEdit(Flags<Properties::EEditGroupOptions> groupFlags, Flags<Properties::EEditOptions> flags);

		std::unique_ptr<PropertyEditGroup> Edit{ nullptr };
		LateReverbComponent& Component;
		Ref<Scene> SceneContext;
	};
#endif // 0


} // namespace Hazel
