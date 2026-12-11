#pragma once

#include <cmath>

namespace AssetDoctor::RayMath
{
	struct Vec3
	{
		float x{};
		float y{};
		float z{};
	};

	inline bool IsFinite(Vec3 a_value) noexcept
	{
		return std::isfinite(a_value.x) && std::isfinite(a_value.y) && std::isfinite(a_value.z);
	}

	inline bool Normalize(Vec3& a_value) noexcept
	{
		if (!IsFinite(a_value)) {
			return false;
		}
		const float lengthSquared = a_value.x * a_value.x + a_value.y * a_value.y + a_value.z * a_value.z;
		if (!std::isfinite(lengthSquared) || lengthSquared <= 0.0f) {
			return false;
		}
		const float inverseLength = 1.0f / std::sqrt(lengthSquared);
		a_value = { a_value.x * inverseLength, a_value.y * inverseLength, a_value.z * inverseLength };
		return IsFinite(a_value);
	}

	inline Vec3 Add(Vec3 a_lhs, Vec3 a_rhs) noexcept { return { a_lhs.x + a_rhs.x, a_lhs.y + a_rhs.y, a_lhs.z + a_rhs.z }; }
	inline Vec3 Subtract(Vec3 a_lhs, Vec3 a_rhs) noexcept { return { a_lhs.x - a_rhs.x, a_lhs.y - a_rhs.y, a_lhs.z - a_rhs.z }; }
	inline Vec3 Scale(Vec3 a_value, float a_scale) noexcept { return { a_value.x * a_scale, a_value.y * a_scale, a_value.z * a_scale }; }
	inline float Length(Vec3 a_value) noexcept { return std::sqrt(a_value.x * a_value.x + a_value.y * a_value.y + a_value.z * a_value.z); }
	inline Vec3 Lerp(Vec3 a_start, Vec3 a_end, float a_fraction) noexcept { return Add(a_start, Scale(Subtract(a_end, a_start), a_fraction)); }
	inline Vec3 ToHavok(Vec3 a_world, float a_worldScale) noexcept { return Scale(a_world, a_worldScale); }
	inline Vec3 ToWorld(Vec3 a_havok, float a_worldScale) noexcept { return Scale(a_havok, 1.0f / a_worldScale); }

	inline bool IsValidRay(Vec3 a_origin, Vec3 a_direction, float a_distance) noexcept
	{
		return IsFinite(a_origin) && IsFinite(a_direction) && std::isfinite(a_distance) && a_distance > 0.0f;
	}

	inline bool IsValidFraction(float a_fraction) noexcept
	{
		return std::isfinite(a_fraction) && a_fraction >= 0.0f && a_fraction <= 1.0f;
	}
}
