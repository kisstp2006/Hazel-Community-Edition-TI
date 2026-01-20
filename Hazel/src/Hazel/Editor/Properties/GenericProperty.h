#pragma once

namespace Hazel::Properties
{
	//==============================================================================
	/// Property for simple integral and floating types
	template<typename T>
	// TODO: Providing this causes an error under GCC/Clang as the `CInteger`
	//		 etc. concepts are only implicitly `three_way_comparable` so the
	//		 partial specializations give the diagnostic:
	//		 `class template partial specialization is not more specialized
	//		 than the primary template`.
#ifndef __GNUC__
	requires std::three_way_comparable<T>
#endif
	struct Property
	{
		T* Value;
		T Min;
		T Max;
	};

	namespace traits
	{
		struct Tooltip
		{
			const char* Tooltip;
		};
		
		struct DisplayName
		{
			const char* DisplayName;
		};

		//? not used
		template<typename T>
		struct DefaultValue
		{
			T Default;
		};

		template<typename T>
		struct Base
		{
			T* Value = nullptr;
		};

		template<typename T> requires std::three_way_comparable<T>
		struct MinMax
		{
			T Min;
			T Max;
		};

		template<typename T>
		struct Delta
		{
			T Delta;
		};

		// This can be used to asign Get function with some sort of conversion (e.g. return display value)
		template<typename T>
		struct ValueGet
		{
			std::function<T(T*)> Get = [](T* value) { return *value; };
		};

		// This can be used to assign Set function with some sort of conversion
		template<typename T>
		struct ValueSet
		{
			std::function<void(T*, T)> Set = [](T* value, T newValue) { *value = newValue; };
		};

		struct EditCond
		{
			std::function<bool()> EditCondition = [] { return true; };

			//inline operator bool() const { return EditCond(); }
		};

		//? not used
		template<typename T, T min, T max>
		struct MinMaxV
		{
			static constexpr T Min = min;
			static constexpr T Max = max;
		};

		//? not used
		template<typename T, T delta>
		struct DeltaV
		{
			static constexpr T Delta = delta;
		};
	}

	template<typename T> concept CInteger = std::integral<T> && !std::same_as<T, bool>;
	template<typename T> concept CFloating = std::floating_point<T>;
	template<typename T> concept CBool = std::same_as<T, bool>;
	template<typename T> concept CEnum = std::is_enum_v<T>;
	template<typename T> concept CString = std::same_as<T, std::string>;

	template<class TProperty, typename TValue> concept CValidProperty = requires(TProperty prop) { requires std::same_as<std::remove_reference_t<decltype(prop.Value)>, std::remove_cvref_t<TValue>*>; };


	template<CInteger T>
	struct Property<T> : traits::Base<T>, traits::MinMax<T>, traits::ValueGet<T>, traits::ValueSet<T>, traits::EditCond, traits::Tooltip
	{
	};

	template<CFloating T>
	struct Property<T> : traits::Base<T>, traits::MinMax<T>, traits::Delta<T>, traits::ValueGet<T>, traits::ValueSet<T>, traits::EditCond, traits::Tooltip
	{
	};

	template<CBool T>
	struct Property<T> : traits::Base<T>, traits::ValueGet<T>, traits::ValueSet<T>, traits::EditCond, traits::Tooltip
	{
	};

	// (TODO) could add specialization for Described and other more complex types to generalize this stuff at the Property level and simplify parsing
	template<CEnum T>
	struct Property<T> : traits::Base<T>, traits::ValueGet<T>, traits::ValueSet<T>, traits::EditCond, traits::Tooltip
	{
	};

	template<CString T>
	struct Property<T> : traits::Base<T>, traits::ValueGet<T>, traits::ValueSet<T>, traits::EditCond, traits::Tooltip
	{
	};

	/*template<typename T, typename ...TTraits>
	struct Prop : TTraits...
	{

	};

	template<typename T, T min, T max, T delta>
	using MyProp = Prop<T, traits::Base<T>, traits::MinMaxV<T, min, max>, traits::DeltaV<T, delta>>;

	MyProp<float, 0.0f, 2.0f, 0.01f>;*/

} //namespace Hazel::Properties
