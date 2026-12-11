#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace AssetDoctor
{
	enum class TerrainStatus
	{
		Idle,
		Ready,
		NoHit,
		ObjectHit,
		UnknownHit,
		Unavailable,
		UnsupportedRuntime
	};

	enum class TerrainResourceStatus
	{
		Empty,
		Loose,
		Archive,
		Missing,
		Invalid
	};

	struct TerrainPath
	{
		std::string path;
		TerrainResourceStatus status{ TerrainResourceStatus::Empty };
	};

	struct TerrainLayer
	{
		bool isDefault{};
		int sourceLayerIndex{ -1 };
		std::uint32_t ltexFormId{};
		std::uint32_t txstFormId{};
		std::string ltexEditorId;
		std::string txstEditorId;
		std::string ltexOrigin;
		std::string txstOrigin;
		std::array<TerrainPath, 8> paths{};
	};

	struct TerrainContribution
	{
		std::string diffusePath;
		float weight{};
		bool isDominant{};
		bool includesEngineSelected{};
		TerrainResourceStatus status{ TerrainResourceStatus::Empty };
		std::vector<std::uint32_t> ltexFormIds;
	};

	struct TerrainSnapshot
	{
		TerrainStatus status{ TerrainStatus::Idle };
		std::string message;
		std::string worldspaceName;
		std::uint32_t worldspaceFormId{};
		std::uint32_t cellFormId{};
		std::uint32_t landFormId{};
		std::int32_t cellX{};
		std::int32_t cellY{};
		int quadrant{ -1 };
		TerrainLayer selected;
		std::vector<TerrainLayer> layers;
		bool contributionsValid{};
		std::string contributionsMessage;
		std::vector<TerrainContribution> contributions;
		bool expanded{};
	};

	class TerrainInspection
	{
	public:
		static void Request(float rayDistance, float intervalSeconds, bool expanded);
		static void Reset();
		static void Suspend();
		static void Resume();
		[[nodiscard]] static std::shared_ptr<const TerrainSnapshot> GetSnapshot();
	};
}
