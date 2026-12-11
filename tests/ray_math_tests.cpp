#include "../src/ray_math.h"

#include <cassert>
#include <cmath>
#include <limits>

int main()
{
	using namespace AssetDoctor::RayMath;

	Vec3 direction{ 0.0f, 3.0f, 4.0f };
	assert(Normalize(direction));
	assert(std::abs(Length(direction) - 1.0f) < 1e-6f);
	Vec3 zero{};
	assert(!Normalize(zero));
	Vec3 invalid{ std::numeric_limits<float>::quiet_NaN(), 0.0f, 1.0f };
	assert(!Normalize(invalid));

	const Vec3 start{ 10.0f, -4.0f, 2.0f };
	const Vec3 end{ 20.0f, 6.0f, 12.0f };
	const auto halfway = Lerp(start, end, 0.5f);
	assert(halfway.x == 15.0f && halfway.y == 1.0f && halfway.z == 7.0f);
	assert(Lerp(start, end, 0.0f).x == start.x);
	assert(Lerp(start, end, 1.0f).z == end.z);

	// Skyrim world units to Havok units and back exactly once.
	constexpr float worldScale = 0.0142875f;
	const auto havokStart = ToHavok(start, worldScale);
	const auto havokEnd = ToHavok(end, worldScale);
	const auto havokHit = Lerp(havokStart, havokEnd, 0.25f);
	const auto worldHit = ToWorld(havokHit, worldScale);
	const auto expected = Lerp(start, end, 0.25f);
	assert(std::abs(worldHit.x - expected.x) < 1e-4f);
	assert(std::abs(worldHit.y - expected.y) < 1e-4f);
	assert(std::abs(worldHit.z - expected.z) < 1e-4f);
	assert(std::abs(Length(Subtract(worldHit, start)) - Length(Subtract(expected, start))) < 1e-4f);

	assert(IsValidRay(start, direction, 100.0f));
	assert(!IsValidRay(start, direction, 0.0f));
	assert(!IsValidRay(start, direction, std::numeric_limits<float>::infinity()));
	assert(IsValidFraction(0.0f) && IsValidFraction(1.0f) && IsValidFraction(0.5f));
	assert(!IsValidFraction(-0.01f) && !IsValidFraction(1.01f));
}
