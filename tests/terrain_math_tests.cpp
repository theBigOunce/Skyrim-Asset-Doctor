#include "../src/terrain_math.h"

#include <cassert>

int main()
{
	using AssetDoctor::TerrainMath::CellCoordinate;
	using AssetDoctor::TerrainMath::QuadrantFromCellLocal;

	assert(CellCoordinate(0.0f) == 0);
	assert(CellCoordinate(4095.99f) == 0);
	assert(CellCoordinate(4096.0f) == 1);
	assert(CellCoordinate(-0.01f) == -1);
	assert(CellCoordinate(-4096.0f) == -1);
	assert(CellCoordinate(-4096.01f) == -2);

	assert(QuadrantFromCellLocal(0.0f, 0.0f) == 0);
	assert(QuadrantFromCellLocal(2047.0f, 0.0f) == 0);
	assert(QuadrantFromCellLocal(2048.0f, 0.0f) == 0); // engine boundary bias
	assert(QuadrantFromCellLocal(2048.99f, 0.0f) == 0); // integer truncation still hits the boundary
	assert(QuadrantFromCellLocal(2049.0f, 0.0f) == 1);
	assert(QuadrantFromCellLocal(4096.0f, 0.0f) == 1);
	assert(QuadrantFromCellLocal(0.0f, 2048.0f) == 0);
	assert(QuadrantFromCellLocal(0.0f, 2049.0f) == 2);
	assert(QuadrantFromCellLocal(2049.0f, 2049.0f) == 3);
	assert(QuadrantFromCellLocal(-0.1f, 0.0f) == -1);
	assert(QuadrantFromCellLocal(4096.1f, 0.0f) == -1);
}
