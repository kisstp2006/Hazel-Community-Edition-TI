#pragma once

#include "PropertyDefinitions.h"
#include "GenericProperty.h"
#include "GenericPropertySet.h"

#include "Hazel/ImGui/ImGuiEx.h"
#include "Hazel/Reflection/MetaHelpers.h"
#include "Hazel/Reflection/TypeUtils.h"

#include <magic_enum.hpp>


#pragma region Info
//==================================================================================
/*
	Editor Properties reflection system.

	To use it:
	- your outer class containing parameters has to be Described
	- for the inner parameters, one of the following must be true:
		- it has to be another Described type
		- there has to be a DisplayCustomEdit template function specialization for
		  the type of this parameter with the signature bool(TParameter&) visible
		  where it's being used.
		- there has to be a GenericPropertySet containing a set of TProperty, matching
		  the types and names of properties of your class.

	Types glossary:

		Parameter	- member variable of a user type.
		
		Property		- editor facing wrappwer, referencing a parameter and providing
					  edit display related meta information like Min and Max values.

		PropertyEdit - a function to display Property edit UI using Property metadata.

	The idaa is to create PropertyEditGroup using PropertyEditGroup::CreateFrom()
	when you need to change what is displayed on a panel and hold this outer
	PropertyEditGroup alive until you need to display something else, and as long
	as the object this PropertyEditGroup is referencing is valid.

	See ReverbEffectProperties.h and .cpp for the use-case example.
*/
#pragma endregion

namespace Hazel::Properties
{
	//==============================================================================
	//? not used
	struct SetParamByName
	{
		virtual ~SetParamByName() = default;

		virtual bool SetOwnerValue(void* pointerToMember, void* newValue) const = 0;

		/* TODO
				- need to get correct Descriptor for the modified property and owner object
		
		*/
	};

	using ValueChangeCallback = MulticastDelegate<void(void* pointerToModifiedMember)>;
	using IsMultiEditedValuesSameCallback = Delegate<bool(void* pointerToModifiedMember)>;

	struct CallbackHandler
	{
		ValueChangeCallback OnValueChanged;
		IsMultiEditedValuesSameCallback OnIsMultiEditedValuesSame;
	};


	//==============================================================================
	/// Property Edit base for all properties and property groups
	struct PropertyEditBase
	{
		virtual ~PropertyEditBase() = default;

		virtual bool DisplayEdit(Flags<EEditOptions> transientFlags = {}) = 0;
		virtual void SetCallbackHandler(CallbackHandler& handler) = 0;
	};

#if 0
#define CONCAT_(prefix, suffix) prefix##suffix
#define CONCAT(prefix, suffix) CONCAT_(prefix, suffix)
#define MAKE_UNIQUE_NAME(prefix) CONCAT(prefix##_, __LINE__)

#define HZ_PROPERTY(Type, Min, Max)\
	struct MAKE_UNIQUE_NAME(MyPropMetadata)\
	{								\
		Type Min;					\
		Type Max;					\
	}
#endif

	//==============================================================================
	/// Property Edit displaying multiple inner properties
	struct PropertyEditGroup : PropertyEditBase
	{
		PropertyEditGroup() = default;
		explicit PropertyEditGroup(std::string_view groupName);
		~PropertyEditGroup();

		bool DisplayEdit(Flags<EEditOptions> transientFlags = {}) override;
		bool DisplayGroupEdit(Flags<EEditGroupOptions> transientGroupFlags, Flags<EEditOptions> transientFlags = {});

		std::string GroupName;
		std::vector<std::shared_ptr<PropertyEditBase>> Properties;

		Flags<EEditGroupOptions> Options;


		void SetCallbackHandler(CallbackHandler& handler) override
		{
			Callbacks = handler;
			for (auto& prop : Properties)
				prop->SetCallbackHandler(Callbacks);
		}

		void AddCallbackHandler(CallbackHandler& handler)
		{
			Callbacks.OnValueChanged += handler.OnValueChanged;
			Callbacks.OnIsMultiEditedValuesSame = handler.OnIsMultiEditedValuesSame;
			for (auto& prop : Properties)
				prop->SetCallbackHandler(Callbacks);
		}

		CallbackHandler Callbacks;

		// TODO: interface to get which properties were modified
		// TODO: function to set property value, by name or by type, or from member pointer from the SourceClass
		// TODO: maybe a way to set the same properties on a different objects for multi-edit, using member pointers internally?

		template<class TDescribedParametersOwner>
		static PropertyEditGroup* CreateFrom(TDescribedParametersOwner& parameters) requires (Hazel::Type::Described<TDescribedParametersOwner>::value);

	private:
		bool m_IsSubgroup = false;

		void* m_PropertySet = nullptr;
		std::function<void(void*&)> m_PropertySetDeleter = nullptr;
	};

	//==============================================================================
	/// This can be specialized to customize drawing of a particular user type.
	/// A special Property Type is going to be created for this type that calls this.
	template<class TParameter>
	bool DisplayCustomEdit(std::string_view parameterName, TParameter&) = delete;

	//==============================================================================
	//
	//   Code beyond this point is implementation detail...
	//
	//==============================================================================

	//==============================================================================
	/// Property Edit for simple integral and floating types
	// TODO: technically we could remove thie requirements for TProperty to be template TProperty<T>, and use decltype(TProperty::Value) for type struff
	template<class TProperty> requires Validation::CValidProperty<TProperty>
	struct PropertyEdit : PropertyEditBase
	{
		PropertyEdit(const std::string& name, TProperty& p)
			: Name(name), Param(p)
		{
		}

		bool DisplayEdit(Flags<EEditOptions> transientFlags = {}) override;

		// This name is for UI only, not usable for member lookup
		std::string Name;
		TProperty& Param;

		void SetCallbackHandler(CallbackHandler& handler) override { Callbacks = handler; }
		CallbackHandler Callbacks;
	};

	//==============================================================================
	template<class TProperty, CInteger T>
	std::optional<T> DisplayEditForType(std::string_view parameterName, TProperty& prop, T value, const char* tooltip)
	{
		static_assert(CValidProperty<TProperty, T>);

		T min; HZ_GET_IF_VALID_OR_DEFAULT(min, prop.Min, T(0));
		T max; HZ_GET_IF_VALID_OR_DEFAULT(max, prop.Max, T(0));

		if (Hazel::ImGuiEx::Property(parameterName.data(), value, min, max, tooltip))
		{
			// Can't trust ImGui
			return std::clamp(value, min, max);
		}
		return {};
	}

	template<class TProperty, CFloating T>
	std::optional<T> DisplayEditForType(std::string_view parameterName, TProperty& prop, T value, const char* tooltip)
	{
		static_assert(CValidProperty<TProperty, T>);

		T delta; HZ_GET_IF_VALID_OR_DEFAULT(delta, prop.Delta, T(0.1));
		T min; HZ_GET_IF_VALID_OR_DEFAULT(min, prop.Min, T(0));
		T max; HZ_GET_IF_VALID_OR_DEFAULT(max, prop.Max, T(0));


		if (Hazel::ImGuiEx::Property(parameterName.data(), value, delta, min, max, tooltip))
		{
			// Can't trust ImGui
			return std::clamp(value, min, max);
		}
		return {};
	}

	template<class TProperty, CBool T>
	std::optional<T> DisplayEditForType(std::string_view parameterName, TProperty& prop, T value, const char* tooltip)
	{
		static_assert(CValidProperty<TProperty, T>);

		if (Hazel::ImGuiEx::Property(parameterName.data(), value, tooltip))
		{
			return value;
		}
		return {};
	}

	template<class TProperty, CEnum T>
	std::optional<T> DisplayEditForType(std::string_view parameterName, TProperty& prop, T value, const char* tooltip)
	{
		static_assert(CValidProperty<TProperty, T>);

		static constexpr auto entries = magic_enum::enum_entries<T>();
		static constexpr size_t numEntries = entries.size();
		auto optIndex = magic_enum::enum_index(value);
		int32_t selected = optIndex ? static_cast<int32_t>(*optIndex) : 0;
		auto getValueString = [](uint32_t index) { return entries[index].second.data(); };

		if (Hazel::ImGuiEx::PropertyDropdown(parameterName.data(), numEntries, &selected, getValueString, tooltip))
		{
			return entries[selected].first;
		}
		return {};
	}
	
	template<class TProperty, CString T>
	std::optional<T> DisplayEditForType(std::string_view parameterName, TProperty& prop, T value, const char* tooltip)
	{
		static_assert(CValidProperty<TProperty, T>);

		if (Hazel::ImGuiEx::Property(parameterName.data(), value, tooltip))
		{
			return value;
		}
		return {};
	}

	//==============================================================================
	template<class TProperty> requires Validation::CValidProperty<TProperty>
	inline bool PropertyEdit<TProperty>::DisplayEdit(Flags<EEditOptions> transientFlags)
	{
		if (!Param.Value)
			return false;

		using TValue = std::remove_pointer_t<decltype(Param.Value)>;

		// Local copy to allow the user to apply some special routine in onSetValue callback
		TValue value; HZ_INVOKE_IF_VALID_R_OR_DEFAULT(value, Param.Get, *Param.Value, Param.Value);

		const char* displayName; HZ_GET_IF_VALID_OR_DEFAULT(displayName, Param.DisplayName, Name.c_str());
		const char* tooltip; HZ_GET_IF_VALID_OR_DEFAULT(tooltip, Param.Tooltip, "");
		bool editable; HZ_GET_IF_VALID_OR_DEFAULT(editable, Param.EditCondtition, true);

		if (!displayName)
			displayName = Name.c_str();

		if (!editable)
			ImGuiEx::BeginDisabled(true);

		bool modified = false;

		if (transientFlags.IsSet(EEditOptions::MultiEdit))
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, Callbacks.OnIsMultiEditedValuesSame ? !Callbacks.OnIsMultiEditedValuesSame(Param.Value) : true);

		if (std::optional<TValue> newValue = DisplayEditForType(displayName, Param, value, tooltip))
		{
			if constexpr (requires{ { Param.Set }; })
				Param.Set(Param.Value, *newValue);
			else
				*Param.Value = *newValue;

			if (Callbacks.OnValueChanged)
				Callbacks.OnValueChanged(Param.Value);

			modified = true;
		}

		if (transientFlags.IsSet(EEditOptions::MultiEdit))
			ImGui::PopItemFlag();

		if (!editable)
			ImGuiEx::EndDisabled();

		return modified;
	};

	namespace impl {
		template<class TParameter>
		concept CIsCustomEdit = requires (TParameter & param) { DisplayCustomEdit(std::string_view(), param); };

		template<class TAsset>
		concept CAssetRef = requires(TAsset asset)
		{
			asset->Handle;
			asset.Raw();
			// Get T from Ref<T>
			std::derived_from<meta::Meta_front<meta::Meta_as_list<TAsset>>, Asset>;
		};

		template<class TAsset>
		concept CAsset = std::derived_from<TAsset, Asset>;
	} // namespace impl

	//==============================================================================
	template<typename T>
	struct PropertyCustomEdit : PropertyEditBase
	{
		static_assert(!std::is_integral_v<T> && !std::is_floating_point_v<T>, "We should not override simple primitive Property Edits.");

		PropertyCustomEdit(std::string_view name, T& parameter)
			: Name(name), Parameter(&parameter)
		{
		}

		std::string Name;
		T* Parameter = nullptr;
		
		void SetCallbackHandler(CallbackHandler& handler) override { Callbacks = handler; }
		CallbackHandler Callbacks;

		bool DisplayEdit(Flags<EEditOptions> transientFlags = {}) override
		{
			if (!Parameter)
				return false;

			if (transientFlags.IsSet(EEditOptions::MultiEdit))
				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, Callbacks.OnIsMultiEditedValuesSame ? !Callbacks.OnIsMultiEditedValuesSame(Parameter) : true);

			bool modified = false;
			if (DisplayCustomEdit(Name, *Parameter))
			{
				if (Callbacks.OnValueChanged)
					Callbacks.OnValueChanged(Parameter);

				modified = true;
			}

			if (transientFlags.IsSet(EEditOptions::MultiEdit))
				ImGui::PopItemFlag();

			return modified;
		}
	};

	//==============================================================================
	template<typename TAsset> requires (impl::CAsset<TAsset>)
		struct PropertyAssetEdit : PropertyEditBase
	{
		PropertyAssetEdit(std::string_view name, Ref<TAsset>& parameter)
			: Name(name), Parameter(&parameter)
		{
		}

		std::string Name;
		Ref<TAsset>* Parameter = nullptr;
		void SetCallbackHandler(CallbackHandler& handler) override { Callbacks = handler; }
		CallbackHandler Callbacks;

		bool DisplayEdit(Flags<EEditOptions> transientFlags = {}) override
		{
			if (!Parameter)
				return false;

			if (transientFlags.IsSet(EEditOptions::MultiEdit))
				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, Callbacks.OnIsMultiEditedValuesSame ? !Callbacks.OnIsMultiEditedValuesSame(Parameter) : true);

			bool modified = false;

			AssetHandle handle = *Parameter ? (*Parameter)->Handle : AssetHandle(0);

			if (ImGuiEx::PropertyAssetReference<TAsset>(Name.c_str(), handle))
			{
				*Parameter = AssetManager::GetAsset<TAsset>(handle);
				
				if (Callbacks.OnValueChanged)
					Callbacks.OnValueChanged(Parameter);

				modified = true;
			}

			if (transientFlags.IsSet(EEditOptions::MultiEdit))
				ImGui::PopItemFlag();

			return modified;
		}
	};

	//==============================================================================
	template<class TDescribedParametersOwner>
	inline PropertyEditGroup* PropertyEditGroup::CreateFrom(TDescribedParametersOwner& parameters) requires (Hazel::Type::Described<TDescribedParametersOwner>::value)
	{
		using DescrRaw = Hazel::Type::Description<TDescribedParametersOwner>;

		PropertyEditGroup* outerGroup = new PropertyEditGroup(Utils::CreateUserFriendlyTypeName(DescrRaw::ClassName));
		
		// This blob of text just assigns the type of the GenericPropertySet corresponding to the provided TDescribedParametersOwner,
		// if a GenericPropertySet for the provided TDescribedParametersOwner does not exist, or if it's not Described,
		// then the type assigned is 'bool' - a SFINAE of a kind.
		using TPropertySet = GenericPropertySet<std::remove_cvref_t<TDescribedParametersOwner>>;
		static constexpr bool hasDescribedPropertySet = Hazel::Type::is_specialized<TPropertySet>::value && Hazel::Type::Described<TPropertySet>::value;
		using TPropertySetDefaults = std::conditional_t<hasDescribedPropertySet, GenericPropertySet<std::remove_cvref_t<TDescribedParametersOwner>>, bool>;

		// Create a default property set to get property metadata
		// (this is just 'bool' if there's no described property set for the parameter list provided)
		TPropertySetDefaults* conditionalPropertySet = new TPropertySetDefaults();
		bool propertySetUsed = false;

		auto parseParams = [&]<typename TParam>(TParam& param, std::string_view memberName)
		{
			static constexpr bool isCustomEdit = impl::CIsCustomEdit<TParam>;
			static constexpr bool isDescribedType = !isCustomEdit && Hazel::Type::Described<TParam>::value;
			static constexpr bool isAssetRef = !isDescribedType && impl::CAssetRef<std::remove_cvref_t<TParam>>;

			if constexpr (isCustomEdit)
			{
				auto* propertyEdit = new PropertyCustomEdit<TParam>(Utils::CreateUserFriendlyTypeName(memberName),
																	param);

				outerGroup->Properties.push_back(std::shared_ptr<PropertyCustomEdit<TParam>>(propertyEdit));
			}
			else if constexpr (isDescribedType)
			{
				// Recursively parse inner properties
				auto* editGroup = PropertyEditGroup::CreateFrom(param);
				editGroup->m_IsSubgroup = true;
				outerGroup->Properties.push_back(std::shared_ptr<PropertyEditGroup>(editGroup));
			}
			else if constexpr (isAssetRef)
			{
				// Get T from Ref<T>
				using T = typename meta::Meta_front<meta::Meta_as_list<TParam>>;
				auto* propertyEdit = new PropertyAssetEdit<T>(Utils::CreateUserFriendlyTypeName(memberName),
																param);

				outerGroup->Properties.push_back(std::shared_ptr<PropertyAssetEdit<T>>(propertyEdit));
			}
			else if constexpr (hasDescribedPropertySet)
			{
				// (if this member is not described and not in the specialization of the GenericPropertySet, this can fail)

				//! We're going to assume functions are not described.

				propertySetUsed = true;

				using Descr = Hazel::Type::Description<TPropertySet>;

				const std::string paramName(memberName);
				TParam* valuePtr = DescrRaw::template GetMemberValuePtrByName<TParam>(memberName, parameters);

				bool propertyFound = false;

				auto createPropertyEdit = [&]<typename TProp>(TProp & prop, std::string_view propName)
				{
					using TPropValue = std::remove_pointer_t<decltype(prop.Value)>;
					if constexpr (std::same_as<TParam, TPropValue>)
					{
						if (propName == paramName)
						{
							prop.Value = valuePtr;
							auto* propEdit = new PropertyEdit<TProp>(Utils::CreateUserFriendlyTypeName(paramName),
																	prop);

							outerGroup->Properties.push_back(std::shared_ptr<std::remove_pointer_t<decltype(propEdit)>>(propEdit));

							propertyFound = true;
						}
					}
				};
				Descr::ApplyForEachWithName(createPropertyEdit, *conditionalPropertySet);

				if (!propertyFound)
				{
					// It is valid to have parameters as part of the base Descrition that don't requires any editor UI.
					//HZ_CORE_ERROR("Matching Property type not found for parameter {}::{}.", DescrRaw::ClassName, memberName);
				}
			}
			else
			{
				// It is valid to have parameters as part of the base Descrition that don't requires any editor UI.
				//HZ_CORE_ERROR("Matching Property type not found for parameter {}::{}.", DescrRaw::ClassName, memberName);
			}
		};

		DescrRaw::ApplyForEachWithName(parseParams, parameters);

		if (propertySetUsed)
		{
			outerGroup->m_PropertySet = conditionalPropertySet;
			outerGroup->m_PropertySetDeleter = [](void*& propertySet) { delete static_cast<TPropertySetDefaults*>(propertySet); propertySet = nullptr; };
		}
		else
		{
			delete conditionalPropertySet;
		}

		return outerGroup;
	}

} // namespace Hazel::Properties
