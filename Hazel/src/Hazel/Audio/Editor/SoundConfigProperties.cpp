#include "hzpch.h"

#include "SoundConfigProperties.h"
#include "Hazel/Audio/SoundObject.h"

#include "CommonAudioProperties.h"
#include "Hazel/Editor/Properties/GenericPropertySet.h"
#include "Hazel/Editor/Properties/GenericPropertyEdit.h"

namespace Hazel
{
	namespace Properties
	{
		//==============================================================================
		/// Property Set for Spatialization Config parameters
		template<>
		struct GenericPropertySet<SpatializationConfig>
		{
			/* TODO:
					- other parameters of UI::Property
					- remove duplication between GenericPropertySet, DESCRIBED(GenericPropertySet), ParameterOwner and DESCRIBED(ParameterOwner)
			*/

			Property<AttenuationModel> AttenuationMod{};
			PropGain<float> MinGain					{};
			PropGain<float> MaxGain					{};
			Property<float> MinDistance				{ {}, traits::MinMax{ 0.0f, FLT_MAX }, traits::Delta{ 1.0f }};
			Property<float> MaxDistance				{ {}, traits::MinMax{ 0.0f, FLT_MAX }, traits::Delta{ 1.0f }};
			PropDisplayDegrees<float> ConeInnerAngleInRadians{{}, traits::DisplayName{ "Cone Inner Angle" }};
			PropDisplayDegrees<float> ConeOuterAngleInRadians{{}, traits::DisplayName{ "Cone Outer Angle" }};
			PropGain<float> ConeOuterGain			{};
			PropGain<float> DopplerFactor			{};
			Property<float> Rolloff					{ {}, traits::MinMax{ 0.0f, 1.0f }, traits::Delta{ 0.01f }, {}, {}, { .EditCondition = [] { return false; } }};

			Property<bool> AirAbsorptionEnabled		{ {}, {}, {}, { .EditCondition = [] { return false; } } };

			Property<bool> SpreadFromSourceSize		{ {} };
			Property<float> SourceSize				{ {}, traits::MinMax{ 0.01f, FLT_MAX }, traits::Delta{ 0.01f }};
			Property<float> Spread					{ {}, traits::MinMax{ 0.0f, 1.0f }, traits::Delta{ 0.01f }};
			Property<float> Focus					{ {}, traits::MinMax{ 0.0f, 1.0f }, traits::Delta{ 0.01f }};
		};
		using SpatializationConfigPropertySet = GenericPropertySet<SpatializationConfig>;

	} // namespace Properties


	//==============================================================================
	namespace Type
	{
		HZ_DECLARE_PROPERTY_SET(Properties::SpatializationConfigPropertySet,
				  &Properties::SpatializationConfigPropertySet::AttenuationMod,
				  &Properties::SpatializationConfigPropertySet::MinGain,
				  &Properties::SpatializationConfigPropertySet::MaxGain,
				  &Properties::SpatializationConfigPropertySet::MinDistance,
				  &Properties::SpatializationConfigPropertySet::MaxDistance,
				  &Properties::SpatializationConfigPropertySet::ConeInnerAngleInRadians,
				  &Properties::SpatializationConfigPropertySet::ConeOuterAngleInRadians,
				  &Properties::SpatializationConfigPropertySet::ConeOuterGain,
				  &Properties::SpatializationConfigPropertySet::DopplerFactor,
				  &Properties::SpatializationConfigPropertySet::Rolloff,
				  &Properties::SpatializationConfigPropertySet::AirAbsorptionEnabled,
				  &Properties::SpatializationConfigPropertySet::SpreadFromSourceSize,
				  &Properties::SpatializationConfigPropertySet::SourceSize,
				  &Properties::SpatializationConfigPropertySet::Spread,
				  &Properties::SpatializationConfigPropertySet::Focus
		);
	}

	namespace Properties
	{
		//==============================================================================
		SpatializationConfigParameterEdit::SpatializationConfigParameterEdit(SpatializationConfig& parameters)
			: Config(parameters)
		{
			// PropertyEditGroup::CreateFrom essentially maps a GenericPropertySet hierarchy to Parameter Owenr parameters
			auto* newEdit = PropertyEditGroup::CreateFrom(parameters);
			Edit.reset(newEdit);
		}

		SpatializationConfigParameterEdit::~SpatializationConfigParameterEdit() = default;

		bool SpatializationConfigParameterEdit::DisplayEdit()
		{
			return Edit->DisplayEdit();
		}

	} // namespace Properties
} // namespace Hazel

