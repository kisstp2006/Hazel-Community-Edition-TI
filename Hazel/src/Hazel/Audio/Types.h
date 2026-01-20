#pragma once

#include "Hazel/Core/Base.h"

#ifndef HZ_HEADLESS

#include <JPLSpatial/Math/Vec3Traits.h>

#define HZ_AUDIO_VEC3_TYPE_GLM 0
#define HZ_AUDIO_VEC3_TYPE_JOLT 1

#define HZ_AUDIO_VEC3_TYPE HZ_AUDIO_VEC3_TYPE_GLM

// Plugging in Vec3 type into audio API
#if HZ_AUDIO_VEC3_TYPE == HZ_AUDIO_VEC3_TYPE_GLM
#include <glm/glm.hpp>

namespace Hazel::Audio
{
	using Vec3 = glm::vec3;
} // namespace Hazel::Audio

namespace JPL
{
	template<>
	struct Vec3Access<glm::vec3>
	{
		[[nodiscard]] HZ_FORCE_INLINE static float GetX(const glm::vec3& v) noexcept { return v.x; }
		[[nodiscard]] HZ_FORCE_INLINE static float GetY(const glm::vec3& v) noexcept { return v.y; }
		[[nodiscard]] HZ_FORCE_INLINE static float GetZ(const glm::vec3& v) noexcept { return v.z; }

		HZ_FORCE_INLINE static void SetX(glm::vec3& v, float value) noexcept { v.x = value; }
		HZ_FORCE_INLINE static void SetY(glm::vec3& v, float value) noexcept { v.y = value; }
		HZ_FORCE_INLINE static void SetZ(glm::vec3& v, float value) noexcept { v.z = value; }
	};
} // namespace JPL

namespace glm
{
	[[nodiscard]] HZ_FORCE_INLINE glm::vec3 Abs(const glm::vec3& v) { return glm::abs(v); }

	HZ_FORCE_INLINE glm::vec3& Normalize(glm::vec3& v) { v = glm::normalize(v); return v; }
	[[nodiscard]] HZ_FORCE_INLINE glm::vec3 Normalized(const glm::vec3& v) { return glm::normalize(v); }
	[[nodiscard]] HZ_FORCE_INLINE float DotProduct(const glm::vec3& a, const glm::vec3& b) { return glm::dot(a, b); }
	[[nodiscard]] HZ_FORCE_INLINE glm::vec3 CrossProduct(const glm::vec3& a, const glm::vec3& b) { return glm::cross(a, b); }
	[[nodiscard]] HZ_FORCE_INLINE float LengthSquared(const glm::vec3& v) { return glm::dot(v, v); }
	[[nodiscard]] HZ_FORCE_INLINE float Length(const glm::vec3& v) { return glm::length(v); }
} // namespace glm

#elif HZ_AUDIO_VEC3_TYPE == HZ_AUDIO_VEC3_TYPE_JOLT
#include <Jolt/Jolt.h>
#include <Jolt/Math/Vec3.h>

namespace Hazel::Audio
{
	using Vec3 = JPH::Vec3;
} // namespace Hazel::Audio

namespace JPL
{
	template<>
	struct Vec3Access<JPH::Vec3>
	{
		[[nodiscard]] HZ_FORCE_INLINE static float GetX(const JPH::Vec3& v) noexcept { return v.GetX(); }
		[[nodiscard]] HZ_FORCE_INLINE static float GetY(const JPH::Vec3& v) noexcept { return v.GetY(); }
		[[nodiscard]] HZ_FORCE_INLINE static float GetZ(const JPH::Vec3& v) noexcept { return v.GetZ(); }

		HZ_FORCE_INLINE static void SetX(JPH::Vec3& v, float value) noexcept { v.SetX(value); }
		HZ_FORCE_INLINE static void SetY(JPH::Vec3& v, float value) noexcept { v.SetY(value); }
		HZ_FORCE_INLINE static void SetZ(JPH::Vec3& v, float value) noexcept { v.SetZ(value); }
	};
} // namespace JPL

namespace JPH
{
	[[nodiscard]] HZ_FORCE_INLINE JPH::Vec3 Abs(const JPH::Vec3& v) { return v.Abs(); }

	HZ_FORCE_INLINE JPH::Vec3& Normalize(JPH::Vec3& v) { v = v.Normalized(); return v; }
	HZ_FORCE_INLINE [[nodiscard]] JPH::Vec3 Normalized(const JPH::Vec3& v) { return v.Normalized(); }
	HZ_FORCE_INLINE [[nodiscard]] float DotProduct(const JPH::Vec3& a, const JPH::Vec3& b) { return a.Dot(b); }
	HZ_FORCE_INLINE [[nodiscard]] JPH::Vec3 CrossProduct(const JPH::Vec3& a, const JPH::Vec3& b) { return a.Cross(b); }
	HZ_FORCE_INLINE [[nodiscard]] float LengthSquared(const JPH::Vec3& v) { return v.LengthSq(); }
	HZ_FORCE_INLINE [[nodiscard]] float Length(const JPH::Vec3& V) { return V.Length(); }
} // namespace JPH
#endif

#endif
