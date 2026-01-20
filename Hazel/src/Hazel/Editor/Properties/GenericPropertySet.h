#pragma once
#include "PropertyDefinitions.h"
#include "Hazel/Reflection/TypeDescriptor.h"
#include "Hazel/Reflection/MetaHelpers.h"

#pragma region Info
//==================================================================================
/*
	A GenericPropertySet has to be specialized for the User Type that is needed to be
	a part of the Property System.

	GenericPropertySet acts as a binding between members of the User Type and Properties
	contained in the GenericPropertySet.

	A Property defines metadata for User Type member field.

	GenericPropertySet must contain Properites for each member of the User Type needed
	to be a part of the Property System.

	Property corresponding a member of the User Type must have the same name
	as the meber of the User Type.

	Any class/struct type can be a property as long as it satisfies Property
	criteria:
		- it must have a member named Value of type T*, where T is the
		member type of the User Type

		- Optional (if applicable and required):
			- T Min; T Max; T Delta;

		- Optional (e.g. for conversion to/from display values):
			- function void Set(T* userParameterPtr, T newValue);
			- function T Get(T* userParameterPtr);

	Refer to 'traits' namespace for what kind of metadata is available.
	Traits can be inherited from by custom Property types to simplify definition.

	Example:
		class MyClass
		{
			...
			float SomeFloatingData;
			int SomeIntegralData;
			...
		};

		struct MyPropertyType : traits::MinMax<float>
		{
			float* Value;
			float Delta = 0.1f;
		};

		template<typename T>
		struct MyPropertyTType
		{
			T* Value;
			T Min = 0;
			T Max = 1337;
		};

		struct GenericPropertySet<MyClass>
		{
			MyPropertyType SomeFloatingData;
			MyPropertyTType<int> SomeIntegralData;
		};


*/
#pragma endregion

namespace Hazel::Properties
{
	//==============================================================================
	/// Metadata Type for a User Type
	template<class TDescribedParametersOwner>
	struct GenericPropertySet;

	namespace Validation
	{
		// Validate GenericPropertySet and all contained Property Metadata
		template<class TPropertySet>
		struct ValidatePropertySet;
	}

	// TODO: interface to specify and validate any user type "parallel" to Described type,
	//		part of a user system that does something to/with/based on Described type.
	//		User type can have members with the same names as in the Described type
	//		(althgough this name coupling is not fantastic)

	//==============================================================================
#ifdef HZ_VALIDATE_PROPERTIES
#define HZ_VALIDATE_PROPERTY_SET(PropertySetClass)										\
	static_assert(Properties::Validation::ValidatePropertySet<PropertySetClass>::value, \
				"Invalid GenericPropertySet. Property Set user type '"#PropertySetClass"'.");	
#else
#define HZ_VALIDATE_PROPERTY_SET(PropertySetClass)
#endif

#ifndef PropertySetClass
	//==============================================================================
	/// Utility macro to register user GenericPropertySet type with reflection system
	/// and to validate all the metadata defined in the user GenericPropertySet type
#define HZ_DECLARE_PROPERTY_SET(PropertySetClass,...)	\
	DESCRIBED(PropertySetClass, __VA_ARGS__);		\
	HZ_VALIDATE_PROPERTY_SET(PropertySetClass)
#endif

} //namespace Hazel::Properties

//==================================================================================
//
//   Code beyond this point is implementation detail...
//
//==================================================================================

namespace Hazel::Properties
{
	//==============================================================================
	namespace Validation
	{
		namespace impl {
			// We need to wrap concept into a bool_constant
			template<class TProp>
			struct ConceptConstant : std::bool_constant<Properties::Validation::CValidProperty<TProp>> {};

			// Test property type list
			template<class ...TProp>
			struct ValidatePropertyTypeList : std::bool_constant<std::conjunction_v<ConceptConstant<TProp>...>> {};
		} // namespace impl

		// Validate GenericPropertySet and all contained Property Metadata
		template<class TPropertySet>
		struct ValidatePropertySet
		{
			static_assert(Type::Described<TPropertySet>::value, "GenericPropertySet must be described");

			using TSourceClass = meta::Meta_front<TPropertySet>;
			static_assert(Type::is_specialized<Properties::GenericPropertySet<std::remove_cvref_t<TSourceClass>>>::value, "TPropertySet must be a specialization of GenericPropertySet.");

			// Translate member list from std::variant<TMembers...> into meta::Meta_list<TMembers...>
			using TMetaList = meta::Meta_apply<meta::Meta_quote<meta::Meta_list>, typename Type::Description<TPropertySet>::TVariant>;

			static constexpr bool value = meta::Meta_apply<meta::Meta_quote<impl::ValidatePropertyTypeList>, TMetaList>::value;
		};
	} // namespace Validation

} // namespace Hazel::Properties 
