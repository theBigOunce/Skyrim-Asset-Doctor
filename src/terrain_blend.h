#pragma once

#include "terrain.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace AssetDoctor::TerrainBlend
{
	constexpr int kVertexCount = 17;
	constexpr float kVertexSpacing = 128.0f;
	constexpr float kQuadrantSize = 2048.0f;
	constexpr std::size_t kPaintedLayerCount = 5;
	constexpr float kWeightScale = 1.0f / 255.0f;
	constexpr float kContributionNoiseEpsilon = 1.0e-5f;
	constexpr float kResidualFloatEpsilon = 1.0e-6f;

	struct Barycentric
	{
		float a{};
		float b{};
		float c{};
	};

	struct TriangleSample
	{
		std::array<int, 3> vertexIndices{};
		Barycentric barycentric{};
		int gridX{};
		int gridY{};
		float xFraction{};
		float yFraction{};
	};

	inline int GridCell(float coordinate) noexcept
	{
		if (!std::isfinite(coordinate) || coordinate < 0.0f || coordinate > kQuadrantSize) { return -1; }
		auto cell = static_cast<int>(coordinate / kVertexSpacing);
		const auto truncated = static_cast<int>(coordinate);
		// This is geometric interpolation, so only exact gridline positions may
		// use the preceding cell. Fractional values such as 128.5 stay in cell 1.
		if (coordinate == static_cast<float>(truncated) && truncated != 0 && truncated % static_cast<int>(kVertexSpacing) == 0) { --cell; }
		return cell >= 0 && cell < kVertexCount - 1 ? cell : -1;
	}

	inline bool LocateTriangle(float localX, float localY, TriangleSample& output) noexcept
	{
		const auto gridX = GridCell(localX);
		const auto gridY = GridCell(localY);
		if (gridX < 0 || gridY < 0) { return false; }
		const auto x0 = static_cast<float>(gridX) * kVertexSpacing;
		const auto y0 = static_cast<float>(gridY) * kVertexSpacing;
		const auto fx = std::clamp((localX - x0) / kVertexSpacing, 0.0f, 1.0f);
		const auto fy = std::clamp((localY - y0) / kVertexSpacing, 0.0f, 1.0f);
		const auto bl = gridY * kVertexCount + gridX;
		const auto br = bl + 1;
		const auto tl = bl + kVertexCount;
		const auto tr = tl + 1;
		output.gridX = gridX;
		output.gridY = gridY;
		output.xFraction = fx;
		output.yFraction = fy;

		const bool even = ((gridX + gridY) & 1) == 0;
		if (even) {
			if (fx <= fy) {
				output.vertexIndices = { bl, tl, tr };
				output.barycentric = { 1.0f - fy, fy - fx, fx };
			} else {
				output.vertexIndices = { bl, br, tr };
				output.barycentric = { 1.0f - fx, fx - fy, fy };
			}
		} else if (fx + fy <= 1.0f) {
			output.vertexIndices = { bl, br, tl };
			output.barycentric = { 1.0f - fx - fy, fx, fy };
		} else {
			output.vertexIndices = { br, tl, tr };
			output.barycentric = { 1.0f - fy, 1.0f - fx, fx + fy - 1.0f };
		}
		return true;
	}

	using VertexBytes = std::array<std::uint8_t, kPaintedLayerCount>;
	using SampledWeights = std::array<float, kPaintedLayerCount + 1>;  // five painted slots, then default residual

	inline bool InterpolateWeights(const std::array<VertexBytes, 3>& vertexWeights, Barycentric barycentric, SampledWeights& output) noexcept
	{
		const auto barySum = barycentric.a + barycentric.b + barycentric.c;
		if (!std::isfinite(barySum) || barycentric.a < 0.0f || barycentric.b < 0.0f || barycentric.c < 0.0f || std::abs(barySum - 1.0f) > 0.0001f) { return false; }

		std::array<float, kPaintedLayerCount> byteWeights{};
		std::array<float, 3> defaultResidualBytes{};
		for (std::size_t layer = 0; layer < kPaintedLayerCount; ++layer) {
			byteWeights[layer] = (static_cast<float>(vertexWeights[0][layer]) * barycentric.a +
				static_cast<float>(vertexWeights[1][layer]) * barycentric.b +
				static_cast<float>(vertexWeights[2][layer]) * barycentric.c);
		}
		float sumAtVertices[3]{};
		for (std::size_t vertex = 0; vertex < 3; ++vertex) {
			for (const auto byte : vertexWeights[vertex]) { sumAtVertices[vertex] += static_cast<float>(byte); }
			if (sumAtVertices[vertex] > 255.0f) { return false; }
			defaultResidualBytes[vertex] = 255.0f - sumAtVertices[vertex];
		}
		float sampledSum{};
		for (std::size_t layer = 0; layer < kPaintedLayerCount; ++layer) {
			output[layer] = byteWeights[layer] * kWeightScale;
			sampledSum += output[layer];
		}
		output[kPaintedLayerCount] = (defaultResidualBytes[0] * barycentric.a + defaultResidualBytes[1] * barycentric.b + defaultResidualBytes[2] * barycentric.c) * kWeightScale;
		if (!std::isfinite(output[kPaintedLayerCount]) || output[kPaintedLayerCount] < 0.0f || std::abs(sampledSum + output[kPaintedLayerCount] - 1.0f) > kResidualFloatEpsilon) { return false; }
		return true;
	}

	struct DiffuseInput
	{
		std::string path;
		float weight{};
		TerrainResourceStatus status{ TerrainResourceStatus::Empty };
		std::uint32_t ltexFormId{};
		bool engineSelected{};
	};

	inline std::string PathKey(std::string path)
	{
		std::replace(path.begin(), path.end(), '/', '\\');
		std::transform(path.begin(), path.end(), path.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		if (path.compare(0, 5, "data\\") == 0) { path.erase(0, 5); }
		if (path.compare(0, 8, "textures\\") != 0) { path.insert(0, "textures\\"); }
		return path;
	}

	// Aggregates duplicate diffuse paths before filtering negligible weights.
	inline std::vector<TerrainContribution> AggregateDiffusePaths(const std::vector<DiffuseInput>& inputs, float minimumWeight)
	{
		std::vector<TerrainContribution> result;
		std::unordered_map<std::string, std::size_t> indexByPath;
		for (const auto& input : inputs) {
			if (input.path.empty() || !std::isfinite(input.weight) || input.weight <= 0.0f) { continue; }
			const auto key = PathKey(input.path);
			auto [found, inserted] = indexByPath.emplace(key, result.size());
			if (inserted) {
				TerrainContribution contribution;
				contribution.diffusePath = input.path;
				contribution.status = input.status;
				result.push_back(std::move(contribution));
			}
			auto& contribution = result[found->second];
			contribution.weight += input.weight;
			contribution.includesEngineSelected = contribution.includesEngineSelected || input.engineSelected;
			if (input.ltexFormId && std::find(contribution.ltexFormIds.begin(), contribution.ltexFormIds.end(), input.ltexFormId) == contribution.ltexFormIds.end()) {
				contribution.ltexFormIds.push_back(input.ltexFormId);
			}
		}
		result.erase(std::remove_if(result.begin(), result.end(), [minimumWeight](const auto& item) { return item.weight < minimumWeight; }), result.end());
		std::sort(result.begin(), result.end(), [](const auto& lhs, const auto& rhs) {
			if (lhs.weight != rhs.weight) { return lhs.weight > rhs.weight; }
			return PathKey(lhs.diffusePath) < PathKey(rhs.diffusePath);
		});
		if (!result.empty()) {
			const auto largest = result.front().weight;
			for (auto& contribution : result) {
				if (largest - contribution.weight <= kContributionNoiseEpsilon) { contribution.isDominant = true; }
			}
		}
		return result;
	}
}
