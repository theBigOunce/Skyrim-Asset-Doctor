#pragma once

#include <cmath>
#include <cstdint>

namespace AssetDoctor::TerrainMath
{
	// Skyrim exterior cells are 4096 world units wide. floor is required so
	// positions west/south of the origin map to the preceding cell.
	inline std::int32_t CellCoordinate(float worldCoordinate) noexcept
	{
		return static_cast<std::int32_t>(std::floor(worldCoordinate / 4096.0f));
	}

	inline int QuadrantFromCellLocal(float localX, float localY) noexcept
	{
		if (!std::isfinite(localX) || !std::isfinite(localY) || localX < 0.0f || localY < 0.0f || localX > 4096.0f || localY > 4096.0f) {
			return -1;
		}
		auto quadrantAxis = [](float local) {
			auto bucket = static_cast<int>(local / 2048.0f);  // engine truncates positive local coordinates
			auto truncated = static_cast<int>(local);
			if (truncated != 0 && truncated % 2048 == 0) { --bucket; }
			return bucket;
		};
		const auto qx = quadrantAxis(localX);
		const auto qy = quadrantAxis(localY);
		if (qx < 0 || qx > 1 || qy < 0 || qy > 1) { return -1; }
		return qx + 2 * qy;
	}
}
