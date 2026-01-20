#pragma once
#include <concepts>
#include <type_traits>

// This is not very important, but we might as well
#ifndef HZ_DIST
#define HZ_VALIDATE_PROPERTIES
#endif

namespace Hazel::Properties
{
	enum EEditOptions : uint32_t
	{
		MultiEdit = BIT(0),
	};

	enum EEditGroupOptions : uint32_t
	{
		InlineInner = BIT(0),	// Don't place PropertyEditGroup under a collapsible header
	};
} //namespace Hazel::Properties


//==================================================================================
//
//   Code beyond this point is implementation detail...
//
//==================================================================================

namespace Hazel::Properties
{
	// If PropertyAccess is a valid statement, the result of this statement is assigned to the Destination, otherwise DefaultValue is assigned.
#define HZ_GET_IF_VALID_OR_DEFAULT(Destination, PropertyAccess, DefaultValue)\
	bool(requires { PropertyAccess; });										\
	{																		\
		if constexpr (requires { PropertyAccess; })							\
		{																	\
			if constexpr (std::is_invocable_v<decltype(PropertyAccess)>)	\
				Destination = std::invoke(PropertyAccess);					\
			else															\
				Destination = PropertyAccess;								\
		}																	\
		else																\
		{																	\
			Destination = DefaultValue;										\
		}																	\
	}

#define HZ_GET_IF_VALID(Destination, PropertyAccess)						\
	bool(requires { PropertyAccess; });										\
	{																		\
		if constexpr (requires { PropertyAccess; })							\
		{																	\
			if constexpr (std::is_invocable_v<decltype(PropertyAccess)>)	\
				Destination = std::invoke(PropertyAccess);					\
			else															\
				Destination = PropertyAccess;								\
		}																	\
	}

#define HZ_INVOKE_IF_VALID_R(Destination, FunctionAccess, ...)					\
		bool(requires { FunctionAccess; } && requires { std::invoke(FunctionAccess, __VA_ARGS__); });\
		if constexpr (requires { FunctionAccess; })								\
		{																		\
			if constexpr (requires { std::invoke(FunctionAccess, __VA_ARGS__); })\
				Destination = std::invoke(FunctionAccess, __VA_ARGS__);			\
		}	

#define HZ_INVOKE_IF_VALID_R_OR_DEFAULT(Destination, FunctionAccess, DefaultReturnValue,...)						\
	{																												\
		static constexpr bool valid = HZ_INVOKE_IF_VALID_R(Destination, FunctionAccess __VA_OPT__(,) __VA_ARGS__);	\
		if constexpr (!valid)																						\
		{																											\
			Destination = DefaultReturnValue;																		\
		}																											\
	}

#define HZ_INVOKE_IF_VALID(FunctionAccess, ...)									\
		bool(requires { FunctionAccess; } && requires { std::invoke(FunctionAccess, __VA_ARGS__); });\
		if constexpr (requires { FunctionAccess; })								\
		{																		\
			if constexpr (requires { std::invoke(FunctionAccess, __VA_ARGS__); })\
				std::invoke(FunctionAccess, __VA_ARGS__);						\
		}	

	
	//==============================================================================
	/// Validation for every kind of meta data must be added here
	namespace Validation
	{
		namespace impl
		{
			template<class TProp> concept CHasMin = requires(TProp t) { t.Min; };
			template<class TProp> concept CHasMax = requires(TProp t) { t.Max; };
			template<class TProp> concept CHasDelta = requires(TProp t) { t.Delta; };
			template<class TProp> concept CHasGet = requires(TProp t) { t.Get; };
			template<class TProp> concept CHasSet = requires(TProp t) { t.Set; };
			template<class TProp> concept CHasEditCondition = requires(TProp t) { t.EditCondition; };

			template<class TProp, typename TVal> concept CValidMin = std::same_as<std::remove_cvref_t<decltype(TProp::Min)>, TVal>;
			template<class TProp, typename TVal> concept CValidMax = std::same_as< std::remove_cvref_t<decltype(TProp::Max)>, TVal>;
			template<class TProp, typename TVal> concept CValidDelta = std::same_as< std::remove_cvref_t<decltype(TProp::Delta)>, TVal>;
			template<class TProp, typename TVal> concept CValidSet = requires(TProp t) { requires std::same_as<std::invoke_result_t<decltype(t.Set), TVal*, TVal>, void>; };
			template<class TProp, typename TVal> concept CValidGet = requires(TProp t) { requires std::same_as< std::remove_cvref_t<std::invoke_result_t<decltype(t.Get), TVal*>>, TVal>; };
			template<class TProp> concept CValidEditCondition = requires(TProp t) {{ t.EditCondition() } -> std::same_as<bool>; };
		} // namespace impl

		template<class TProp> concept CValidProperty = requires (TProp t)
		{
			requires std::is_pointer_v<decltype(TProp::Value)>;
			requires !impl::CHasMin<TProp>				|| impl::CValidMin<TProp, std::remove_pointer_t<decltype(t.Value)>>;
			requires !impl::CHasMax<TProp>				|| impl::CValidMax<TProp, std::remove_pointer_t<decltype(t.Value)>>;
			requires !impl::CHasDelta<TProp>			|| impl::CValidDelta<TProp, std::remove_pointer_t<decltype(t.Value)>>;
			requires !impl::CHasGet<TProp>				|| impl::CValidGet<TProp, std::remove_pointer_t<decltype(t.Value)>>;
			requires !impl::CHasSet<TProp>				|| impl::CValidSet<TProp, std::remove_pointer_t<decltype(t.Value)>>;
			requires !impl::CHasEditCondition<TProp>	|| impl::CValidEditCondition<TProp>;
		};
	} // namespace Validation
} // namespace Hazel::Properties
