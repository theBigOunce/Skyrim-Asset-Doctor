#include "../src/terrain_blend.h"

#include <cassert>
#include <cmath>

int main()
{
	using namespace AssetDoctor;
	using namespace AssetDoctor::TerrainBlend;

	TriangleSample triangle{};
	assert(LocateTriangle(32.0f, 96.0f, triangle)); // even cell, BL-TL-TR
	assert((triangle.vertexIndices == std::array<int, 3>{ 0, 17, 18 }));
	assert(std::abs(triangle.barycentric.a - 0.25f) < 0.0001f);
	assert(std::abs(triangle.barycentric.b - 0.50f) < 0.0001f);
	assert(std::abs(triangle.barycentric.c - 0.25f) < 0.0001f);

	assert(LocateTriangle(96.0f, 32.0f, triangle)); // even cell, BL-BR-TR
	assert((triangle.vertexIndices == std::array<int, 3>{ 0, 1, 18 }));
	assert(std::abs(triangle.barycentric.a - 0.25f) < 0.0001f);
	assert(std::abs(triangle.barycentric.b - 0.50f) < 0.0001f);
	assert(std::abs(triangle.barycentric.c - 0.25f) < 0.0001f);

	assert(LocateTriangle(160.0f, 32.0f, triangle)); // odd cell, BL-BR-TL
	assert((triangle.vertexIndices == std::array<int, 3>{ 1, 2, 18 }));
	assert(std::abs(triangle.barycentric.a - 0.50f) < 0.0001f);
	assert(std::abs(triangle.barycentric.b - 0.25f) < 0.0001f);
	assert(std::abs(triangle.barycentric.c - 0.25f) < 0.0001f);

	assert(LocateTriangle(224.0f, 96.0f, triangle)); // odd cell, BR-TL-TR
	assert((triangle.vertexIndices == std::array<int, 3>{ 2, 18, 19 }));
	assert(std::abs(triangle.barycentric.a - 0.25f) < 0.0001f);
	assert(std::abs(triangle.barycentric.b - 0.25f) < 0.0001f);
	assert(std::abs(triangle.barycentric.c - 0.50f) < 0.0001f);

	assert(GridCell(127.0f) == 0);
	assert(GridCell(128.0f) == 0); // exact gridline uses preceding triangle
	assert(GridCell(128.5f) == 1); // geometric sampling does not clamp fractional points to a vertex
	assert(GridCell(128.9f) == 1);
	assert(GridCell(129.0f) == 1);
	assert(GridCell(2048.0f) == 15);
	assert(GridCell(2048.5f) == -1); // do not extrapolate outside the selected quadrant
	assert(GridCell(-0.01f) == -1);
	assert(LocateTriangle(128.5f, 32.0f, triangle));
	assert(triangle.gridX == 1);
	assert(std::abs(triangle.xFraction - (0.5f / 128.0f)) < 0.000001f);
	assert(triangle.barycentric.a < 1.0f); // fractional point is not clamped to the prior vertex
	assert(GridCell(2048.1f) == -1);

	std::array<VertexBytes, 3> bytes{};
	bytes[0][0] = 255; // a single painted layer at BL
	bytes[1][1] = 255; // another at TL
	bytes[2][2] = 200; // unsigned byte > 127 at TR
	SampledWeights weights{};
	assert(InterpolateWeights(bytes, Barycentric{ 0.25f, 0.50f, 0.25f }, weights));
	assert(std::abs(weights[0] - 0.25f) < 0.0001f);
	assert(std::abs(weights[1] - 0.50f) < 0.0001f);
	assert(std::abs(weights[2] - (200.0f / 255.0f * 0.25f)) < 0.0001f);
	assert(std::abs(weights[5] - (1.0f - weights[0] - weights[1] - weights[2])) < 0.0001f);
	assert(std::abs(weights[0] + weights[1] + weights[2] + weights[3] + weights[4] + weights[5] - 1.0f) < 0.0001f);

	bytes[0] = { 128, 64, 32, 16, 16 }; // sum 256: do not guess an encoding correction
	assert(!InterpolateWeights(bytes, Barycentric{ 1.0f, 0.0f, 0.0f }, weights));
	bytes[0] = { 0, 0, 0, 0, 0 };
	assert(!InterpolateWeights(bytes, Barycentric{ 0.2f, 0.2f, 0.2f }, weights));

	std::array<VertexBytes, kVertexCount * kVertexCount> field{};
	for (int y = 0; y < kVertexCount; ++y) {
		for (int x = 0; x < kVertexCount; ++x) {
			const auto valueAtVertex = static_cast<std::uint8_t>(x * 4 + y * 3);
			auto& vertex = field[static_cast<std::size_t>(y * kVertexCount + x)];
			vertex[0] = valueAtVertex;
			vertex[1] = static_cast<std::uint8_t>(255 - valueAtVertex);
		}
	}
	const auto sampleLinearField = [&field](float x, float y, float& valueOut) {
		TriangleSample localTriangle{};
		if (!LocateTriangle(x, y, localTriangle)) { return false; }
		std::array<VertexBytes, 3> vertices{};
		for (std::size_t i = 0; i < vertices.size(); ++i) { vertices[i] = field[static_cast<std::size_t>(localTriangle.vertexIndices[i])]; }
		SampledWeights localWeights{};
		if (!InterpolateWeights(vertices, localTriangle.barycentric, localWeights)) { return false; }
		valueOut = localWeights[0];
		return true;
	};
	float seamBefore{}, seamAt{}, seamAfter{};
	assert(sampleLinearField(32.0f, 32.0f - 0.001f, seamBefore));
	assert(sampleLinearField(32.0f, 32.0f, seamAt));
	assert(sampleLinearField(32.0f, 32.0f + 0.001f, seamAfter));
	assert(std::abs(seamBefore - seamAt) < 0.0001f && std::abs(seamAfter - seamAt) < 0.0001f);
	assert(sampleLinearField(128.0f - 0.001f, 32.0f, seamBefore));
	assert(sampleLinearField(128.0f, 32.0f, seamAt));
	assert(sampleLinearField(128.0f + 0.001f, 32.0f, seamAfter));
	assert(std::abs(seamBefore - seamAt) < 0.0001f && std::abs(seamAfter - seamAt) < 0.0001f);

	const std::vector<DiffuseInput> inputs{
		{ "Textures\\Ground\\Rock.dds", 0.1f, TerrainResourceStatus::Loose, 0x100, false },
		{ "textures/ground/ROCK.dds", 0.2f, TerrainResourceStatus::Loose, 0x101, true },
		{ "Data\\Textures\\GROUND\\rock.dds", 0.01f, TerrainResourceStatus::Loose, 0x104, false },
		{ "textures\\ground\\grass.dds", 0.69f, TerrainResourceStatus::Archive, 0x102, false },
		{ "textures\\tiny.dds", 0.000001f, TerrainResourceStatus::Missing, 0x103, false },
	};
	const auto output = AggregateDiffusePaths(inputs, kContributionNoiseEpsilon);
	assert(output.size() == 2);
	assert(output[0].diffusePath == "textures\\ground\\grass.dds");
	assert(std::abs(output[0].weight - 0.69f) < 0.0001f);
	assert(output[0].isDominant);
	assert(output[1].diffusePath == "Textures\\Ground\\Rock.dds");
	assert(std::abs(output[1].weight - 0.31f) < 0.0001f);
	assert(output[1].includesEngineSelected);
	assert(output[1].ltexFormIds.size() == 3);

	const auto ties = AggregateDiffusePaths({
		{ "textures\\a.dds", 0.5f, TerrainResourceStatus::Loose, 1, false },
		{ "textures\\b.dds", 0.5f, TerrainResourceStatus::Archive, 2, false },
	}, kContributionNoiseEpsilon);
	assert(ties.size() == 2 && ties[0].isDominant && ties[1].isDominant);
}
