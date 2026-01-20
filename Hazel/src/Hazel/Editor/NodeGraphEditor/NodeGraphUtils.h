#pragma once

#include "Hazel/Asset/Asset.h"
#include "Hazel/Asset/AssetTypes.h"

#include <choc/containers/choc_Value.h>
#include <choc/text/choc_StringUtilities.h>

#include <string>
#include <utility>

namespace Hazel::Utils {

	std::string GetTypeName(const choc::value::Value& v);
	choc::value::Type GetTypeFromName(const std::string_view name);

	inline bool isDigit(char c) { return c >= '0' && c <= '9'; };
	inline bool isSafeIdentifierChar(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || isDigit(c); };
	inline bool containsChar(const std::string& s, char c) noexcept
	{
		return s.find(c) != std::string::npos;
	};
	inline auto containsChar(const char* s, char c) noexcept
	{
		if (s == nullptr)
			return false;

		for (; *s != 0; ++s)
			if (*s == c)
				return true;

		return false;
	};

	inline std::string MakeSafeIdentifier(std::string name)
	{
		// TODO: this is taken straight from soul stuff, move this to some sort of utility header
		auto makeSafeIdentifierName = [](std::string s) -> std::string
		{
			for (auto& c : s)
				if (containsChar(" ,./;", c))
					c = '_';

			s.erase(std::remove_if(s.begin(), s.end(), [&](char c) { return !isSafeIdentifierChar(c); }), s.end());

			// Identifiers can't start with a digit
			if (isDigit(s[0]))
				s = "_" + s;

			return s;
		};
		name = makeSafeIdentifierName(name);

		constexpr const char* reservedWords[] =
		{
			"alignas", "alignof", "and", "and_eq", "asm", "atomic_cancel", "atomic_commit", "atomic_noexcept", "auto",
			"bitand", "bitor", "bool", "break", "case", "catch", "char", "char8_t", "char16_t", "char32_t", "class",
			"compl", "concept", "const", "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await",
			"co_return", "co_yield", "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum",
			"explicit", "export", "extern", "false", "float", "for", "friend", "goto", "if", "inline", "int", "long",
			"mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq", "private",
			"protected", "public", "reflexpr", "register", "reinterpret_cast", "requires", "return", "short", "signed",
			"sizeof", "static", "static_assert", "static_cast", "struct", "switch", "synchronized", "template", "this",
			"thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using",
			"virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq"
		};

		for (auto r : reservedWords)
			if (name == r)
				return name + "_";

		return name;
	}

	inline std::string MangleStructOrFunctionName(const std::string& namespacedName)
	{
		return MakeSafeIdentifier(choc::text::replace(namespacedName, ":", "_"));
	}

}
