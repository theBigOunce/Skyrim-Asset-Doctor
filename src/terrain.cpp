#include "PCH.h"

#include "terrain.h"
#include "raycast.h"
#include "terrain_math.h"
#include "terrain_state.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <unordered_map>

namespace AssetDoctor
{
	namespace
	{
		using Clock = std::chrono::steady_clock;
		std::mutex stateLock;
		std::shared_ptr<const TerrainSnapshot> snapshot = std::make_shared<const TerrainSnapshot>();
		TerrainState::RequestGate requestGate;
		Clock::time_point lastRequest{};
		std::unordered_map<std::string, TerrainResourceStatus> resourceCache;
		std::uint64_t resourceCacheGeneration{};
		constexpr std::size_t kMaxPathLength = 512;
		constexpr std::size_t kMaxCacheEntries = 2048;

		std::string CopyBounded(const char* value, std::size_t maxLength = 256)
		{
			if (!value) { return {}; }
			const auto length = strnlen_s(value, maxLength + 1);
			if (length > maxLength) { return {}; }
			return std::string(value, length);
		}

		std::string FormOrigin(const RE::TESForm* form)
		{
			if (!form) { return {}; }
			auto* file = form->GetFile(0);
			if (!file) { return {}; }
			const auto filename = file->GetFilename();
			return filename.size() <= 256 ? std::string(filename) : std::string{};
		}

		std::string NormalizePath(std::string path)
		{
			if (path.empty() || path.size() > kMaxPathLength || path[0] == '\b') { return {}; }
			std::replace(path.begin(), path.end(), '/', '\\');
			std::transform(path.begin(), path.end(), path.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			if (path.find(':') != std::string::npos || path.find("..") != std::string::npos) { return {}; }
			if (path.compare(0, 8, "textures\\") != 0) { path.insert(0, "textures\\"); }
			return path;
		}

		TerrainResourceStatus ValidatePath(const std::string& declaredPath)
		{
			if (declaredPath.empty()) { return TerrainResourceStatus::Empty; }
			auto path = NormalizePath(declaredPath);
			if (path.empty() || path.size() > kMaxPathLength) { return TerrainResourceStatus::Invalid; }
			if (const auto found = resourceCache.find(path); found != resourceCache.end()) { return found->second; }

			TerrainResourceStatus result = TerrainResourceStatus::Missing;
			try {
				auto loosePath = std::filesystem::current_path() / "Data" / std::filesystem::path(path);
				if (std::filesystem::is_regular_file(loosePath)) {
					result = TerrainResourceStatus::Loose;
				} else {
					RE::BSResourceNiBinaryStream stream(path);
					if (stream.good()) { result = TerrainResourceStatus::Archive; }
				}
			} catch (...) {
				result = TerrainResourceStatus::Missing;
			}
			if (resourceCache.size() >= kMaxCacheEntries) { resourceCache.clear(); }
			resourceCache.emplace(path, result);
			return result;
		}

		TerrainLayer CopyLayer(RE::TESLandTexture* ltex)
		{
			TerrainLayer out;
			if (!ltex) { return out; }
			out.ltexFormId = ltex->GetFormID();
			out.ltexEditorId = CopyBounded(ltex->GetFormEditorID());
			out.ltexOrigin = FormOrigin(ltex);
			auto* txst = ltex->textureSet;
			if (!txst) { return out; }
			out.txstFormId = txst->GetFormID();
			out.txstEditorId = CopyBounded(txst->GetFormEditorID());
			out.txstOrigin = FormOrigin(txst);
			for (std::size_t i = 0; i < out.paths.size(); ++i) {
				const char* raw = txst->GetTexturePath(static_cast<RE::BSTextureSet::Texture>(i));
				auto& slot = out.paths[i];
				if (raw && raw[0] != '\0' && strnlen_s(raw, kMaxPathLength + 1) > kMaxPathLength) {
					slot.status = TerrainResourceStatus::Invalid;
				} else {
					slot.path = CopyBounded(raw, kMaxPathLength);
					slot.status = ValidatePath(slot.path);
				}
			}
			return out;
		}

		TerrainSnapshot BaseSnapshot(TerrainStatus status, std::string message, bool expanded)
		{
			TerrainSnapshot out;
			out.status = status;
			out.message = std::move(message);
			out.expanded = expanded;
			return out;
		}

		void Inspect(std::uint64_t requestGeneration, float rayDistance, bool expanded)
		{
			{
				std::lock_guard guard(stateLock);
				if (!requestGate.MayRun(requestGeneration)) {
					requestGate.Finish();
					return;
				}
			}
			if (resourceCacheGeneration != requestGeneration) {
				resourceCache.clear();
				resourceCacheGeneration = requestGeneration;
			}
			TerrainSnapshot out;
			const auto runtime = REL::Module::get().version();
			if (runtime != SKSE::RUNTIME_SSE_1_7_104) {
				out = BaseSnapshot(TerrainStatus::UnsupportedRuntime, "Terrain inspection supports Skyrim 1.7.104 only.", expanded);
			} else if (auto* ui = RE::UI::GetSingleton(); ui && (ui->GameIsPaused() || ui->IsMenuOpen("Main Menu") || ui->IsMenuOpen("Loading Menu"))) {
				out = BaseSnapshot(TerrainStatus::Unavailable, "Terrain inspection is unavailable in this menu.", expanded);
			} else {
				const auto hit = CastCameraRay(rayDistance);
				switch (hit.kind) {
				case CameraHitKind::NoHit:
					out = BaseSnapshot(TerrainStatus::NoHit, "No collision hit.", expanded);
					break;
				case CameraHitKind::Object:
					out = BaseSnapshot(TerrainStatus::ObjectHit, "An object is in front of the terrain.", expanded);
					break;
				case CameraHitKind::Unknown:
					out = BaseSnapshot(TerrainStatus::UnknownHit, "The collision hit could not be classified.", expanded);
					break;
				case CameraHitKind::Landscape: {
					auto* player = RE::PlayerCharacter::GetSingleton();
					auto* tes = RE::TES::GetSingleton();
					if (!player || !player->Is3DLoaded() || !tes) {
						out = BaseSnapshot(TerrainStatus::Unavailable, "Player or world data is unavailable.", expanded);
						break;
					}
					auto* cell = tes->GetCell(hit.position);
					if (!cell || !cell->IsExteriorCell() || !cell->IsAttached()) {
						out = BaseSnapshot(TerrainStatus::Unavailable, "The hit exterior cell is not attached.", expanded);
						break;
					}
					auto* worldspace = player->GetWorldspace();
					auto* land = cell->GetRuntimeData().cellLand;
					if (!worldspace || !land || !land->loadedData) {
						out = BaseSnapshot(TerrainStatus::Unavailable, "Loaded landscape data is unavailable.", expanded);
						break;
					}
					if (land->parentCell != cell) {
						out = BaseSnapshot(TerrainStatus::Unavailable, "Landscape belongs to a different cell.", expanded);
						break;
					}
					auto* selected = tes->GetLandTexture(hit.position);
					if (!selected) {
						out = BaseSnapshot(TerrainStatus::Unavailable, "The engine did not select a landscape texture.", expanded);
						break;
					}
					out = BaseSnapshot(TerrainStatus::Ready, "Engine-selected landscape texture; selection uses the engine's 128-unit cache grid.", expanded);
					out.worldspaceName = CopyBounded(worldspace->GetFormEditorID());
					out.worldspaceFormId = worldspace->GetFormID();
					out.cellFormId = cell->GetFormID();
					out.landFormId = land->GetFormID();
					auto* coords = cell->GetCoordinates();
					if (coords) {
						out.cellX = coords->cellX;
						out.cellY = coords->cellY;
					}
					out.selected = CopyLayer(selected);
					if (coords) {
						const float originX = static_cast<float>(out.cellX) * 4096.0f;
						const float originY = static_cast<float>(out.cellY) * 4096.0f;
						out.quadrant = TerrainMath::QuadrantFromCellLocal(hit.position.x - originX, hit.position.y - originY);
					}
					if (out.quadrant >= 0 && expanded) {
						const auto q = static_cast<std::size_t>(out.quadrant);
						if (auto* defaultLayer = land->loadedData->defQuadTextures[q]) {
							auto layer = CopyLayer(defaultLayer);
							layer.isDefault = true;
							out.layers.push_back(std::move(layer));
						}
						for (std::size_t layerIndex = 0; layerIndex < 6; ++layerIndex) {
							auto* layerRecord = land->loadedData->quadTextures[q][layerIndex];
							if (layerRecord && out.layers.size() < 7) {
								auto layer = CopyLayer(layerRecord);
								layer.sourceLayerIndex = static_cast<int>(layerIndex);
								out.layers.push_back(std::move(layer));
							}
						}
						out.message += " Candidate layers for this quadrant; no contribution weights are shown.";
					} else if (out.quadrant < 0) {
						out.message += " Hit position falls outside the resolved cell bounds.";
					}
					break;
				}
				}
			}

			std::lock_guard guard(stateLock);
			if (requestGate.IsCurrent(requestGeneration)) {
				snapshot = std::make_shared<const TerrainSnapshot>(std::move(out));
			}
			requestGate.Finish();
		}
	}

	void TerrainInspection::Request(float rayDistance, float intervalSeconds, bool expanded)
	{
		if (!std::isfinite(rayDistance) || rayDistance <= 0.0f || !std::isfinite(intervalSeconds)) { return; }
		intervalSeconds = std::clamp(intervalSeconds, 0.05f, 5.0f);
		const auto now = Clock::now();
		std::uint64_t requestGeneration{};
		{
			std::lock_guard guard(stateLock);
			if (now - lastRequest < std::chrono::duration<float>(intervalSeconds) && lastRequest.time_since_epoch().count() != 0) { return; }
			if (!requestGate.TryQueue(requestGeneration)) { return; }
			lastRequest = now;
		}
		auto* taskInterface = SKSE::GetTaskInterface();
		if (!taskInterface) {
			std::lock_guard guard(stateLock);
			requestGate.Finish();
			return;
		}
		taskInterface->AddTask([requestGeneration, rayDistance, expanded] { Inspect(requestGeneration, rayDistance, expanded); });
	}

	void TerrainInspection::Reset()
	{
		std::lock_guard guard(stateLock);
		requestGate.Reset();
		lastRequest = {};
		snapshot = std::make_shared<const TerrainSnapshot>();
	}

	void TerrainInspection::Suspend()
	{
		std::lock_guard guard(stateLock);
		requestGate.Suspend();
		lastRequest = {};
		snapshot = std::make_shared<const TerrainSnapshot>();
	}

	void TerrainInspection::Resume()
	{
		std::lock_guard guard(stateLock);
		requestGate.Resume();
		lastRequest = {};
	}

	std::shared_ptr<const TerrainSnapshot> TerrainInspection::GetSnapshot()
	{
		std::lock_guard guard(stateLock);
		return snapshot;
	}
}
