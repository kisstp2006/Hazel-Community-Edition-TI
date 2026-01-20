#pragma once

#include "Base.h"
#include "Log.h"

#ifdef HZ_PLATFORM_WINDOWS
	#define HZ_DEBUG_BREAK __debugbreak()
#elif defined(HZ_COMPILER_CLANG)
	#define HZ_DEBUG_BREAK __builtin_debugtrap()
#else
	#define HZ_DEBUG_BREAK
#endif

#ifdef HZ_DEBUG
	#define HZ_ENABLE_ASSERTS
#endif

#define HZ_ENABLE_VERIFY
#define HZ_ENABLE_ENSURE

#ifdef HZ_ENABLE_ASSERTS
	#ifdef HZ_COMPILER_CLANG
		#define HZ_CORE_ASSERT_MESSAGE_INTERNAL(...)  ::Hazel::Log::PrintAssertMessage(::Hazel::Log::Type::Core, "Assertion Failed (" __FILE__ ":" HZ_STRINGIFY(__LINE__) ") ", ##__VA_ARGS__)
		#define HZ_ASSERT_MESSAGE_INTERNAL(...)  ::Hazel::Log::PrintAssertMessage(::Hazel::Log::Type::Client, "Assertion Failed (" __FILE__ ":" HZ_STRINGIFY(__LINE__) ") ", ##__VA_ARGS__)
	#else
		#define HZ_CORE_ASSERT_MESSAGE_INTERNAL(...)  ::Hazel::Log::PrintAssertMessage(::Hazel::Log::Type::Core, "Assertion Failed (" __FILE__ ":" HZ_STRINGIFY(__LINE__) ") " __VA_OPT__(,) __VA_ARGS__)
		#define HZ_ASSERT_MESSAGE_INTERNAL(...)  ::Hazel::Log::PrintAssertMessage(::Hazel::Log::Type::Client, "Assertion Failed (" __FILE__ ":" HZ_STRINGIFY(__LINE__) ") " __VA_OPT__(,) __VA_ARGS__)
	#endif

	#define HZ_CORE_ASSERT(condition, ...) do { if(!(condition)) { HZ_CORE_ASSERT_MESSAGE_INTERNAL(__VA_ARGS__); HZ_DEBUG_BREAK; } } while(0)
	#define HZ_ASSERT(condition, ...) do { if(!(condition)) { HZ_ASSERT_MESSAGE_INTERNAL(__VA_ARGS__); HZ_DEBUG_BREAK; } } while(0)
#else
	#define HZ_CORE_ASSERT(condition, ...) ((void) (condition))
	#define HZ_ASSERT(condition, ...) ((void) (condition))
#endif

#ifdef HZ_ENABLE_VERIFY
	#ifdef HZ_COMPILER_CLANG
		#define HZ_CORE_VERIFY_MESSAGE_INTERNAL(...)  ::Hazel::Log::PrintAssertMessage(::Hazel::Log::Type::Core, "Verify Failed (" __FILE__ ":" HZ_STRINGIFY(__LINE__) ") ", ##__VA_ARGS__)
		#define HZ_VERIFY_MESSAGE_INTERNAL(...)  ::Hazel::Log::PrintAssertMessage(::Hazel::Log::Type::Client, "Verify Failed (" __FILE__ ":" HZ_STRINGIFY(__LINE__) ") ", ##__VA_ARGS__)
	#else
		#define HZ_CORE_VERIFY_MESSAGE_INTERNAL(...)  ::Hazel::Log::PrintAssertMessage(::Hazel::Log::Type::Core, "Verify Failed (" __FILE__ ":" HZ_STRINGIFY(__LINE__) ") " __VA_OPT__(,) __VA_ARGS__)
		#define HZ_VERIFY_MESSAGE_INTERNAL(...)  ::Hazel::Log::PrintAssertMessage(::Hazel::Log::Type::Client, "Verify Failed (" __FILE__ ":" HZ_STRINGIFY(__LINE__) ") " __VA_OPT__(,) __VA_ARGS__)
	#endif

	#define HZ_CORE_VERIFY(condition, ...) do { if(!(condition)) { HZ_CORE_VERIFY_MESSAGE_INTERNAL(__VA_ARGS__); HZ_DEBUG_BREAK; } } while(0)
	#define HZ_VERIFY(condition, ...) do { if(!(condition)) { HZ_VERIFY_MESSAGE_INTERNAL(__VA_ARGS__); HZ_DEBUG_BREAK; } } while(0)
#else
	#define HZ_CORE_VERIFY(condition, ...) ((void) (condition))
	#define HZ_VERIFY(condition, ...) ((void) (condition))
#endif

#ifdef HZ_ENABLE_ENSURE
	#ifdef HZ_COMPILER_CLANG
		#define HZ_CORE_ENSURE_MESSAGE_INTERNAL(...)  ::Hazel::Log::PrintAssertMessage(::Hazel::Log::Type::Core, "Ensure Failed", ##__VA_ARGS__)
		#define HZ_ENSURE_MESSAGE_INTERNAL(...)  ::Hazel::Log::PrintAssertMessage(::Hazel::Log::Type::Client, "Ensure Failed", ##__VA_ARGS__)
	#else
		#define HZ_CORE_ENSURE_MESSAGE_INTERNAL(...)  ::Hazel::Log::PrintAssertMessage(::Hazel::Log::Type::Core, "Ensure Failed" __VA_OPT__(,) __VA_ARGS__)
		#define HZ_ENSURE_MESSAGE_INTERNAL(...)  ::Hazel::Log::PrintAssertMessage(::Hazel::Log::Type::Client, "Ensure Failed" __VA_OPT__(,) __VA_ARGS__)
	#endif

	#define HZ_CORE_ENSURE(condition, ...) [&]{ if(!(condition)) { HZ_CORE_ENSURE_MESSAGE_INTERNAL(__VA_ARGS__); HZ_DEBUG_BREAK; } return (condition); }()
	#define HZ_ENSURE(condition, ...) [&]{ if(!(condition)) { HZ_ENSURE_MESSAGE_INTERNAL(__VA_ARGS__); HZ_DEBUG_BREAK; } return (condition) }()

#else
	#define HZ_CORE_ENSURE(condition, ...) (condition)
	#define HZ_ENSURE(condition, ...) (condition)
#endif
