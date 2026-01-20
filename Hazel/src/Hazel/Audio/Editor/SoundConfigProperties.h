#pragma once

namespace Hazel
{
	struct SpatializationConfig;
}

namespace Hazel::Properties
{
	struct PropertyEditGroup;

	struct SpatializationConfigParameterEdit
	{
		explicit SpatializationConfigParameterEdit(SpatializationConfig& parameters);
		~SpatializationConfigParameterEdit();

		bool DisplayEdit();

		std::unique_ptr<PropertyEditGroup> Edit{ nullptr };
		SpatializationConfig& Config;
	};

} // namespace Hazel
