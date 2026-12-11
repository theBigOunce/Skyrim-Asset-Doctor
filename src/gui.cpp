#include "gui.h"
#include <cctype>
using namespace RE;
void AssetDoctor::Interface::Draw()
{
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->Pos);
    ImGui::SetNextWindowSize(ImGui::GetMainViewport()->Size);

    ImGui::Begin("##Main", nullptr, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBringToFrontOnFocus);
    
    ImGui::PushFont(font); 
    DrawLabels();
    DrawCounters(); 
    ImGui::PopFont(); 
    ImGui::SetWindowFontScale(1.0f);

    if (reset_queued)
    {
        reset_queued.store(false);
    }

    
    ImGui::End();
}


void AssetDoctor::Interface::DrawTextureCount()
{
    
    std::string message(fmt::format("Missing {} textures.", missing_texture_count.load()));
    float line_width = ImGui::CalcTextSize(message.c_str()).x;
    float line_height = ImGui::GetTextLineHeightWithSpacing();
    auto screen_pos = ImGui::GetCursorScreenPos(); 
    screen_pos.x -= line_width; 
    ImGui::SetCursorScreenPos(screen_pos); 
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImGui::GetCursorScreenPos(),
        ImGui::GetCursorScreenPos() + ImVec2(line_width,
                                             line_height),
        ImColor(0.0f, 0.0f, 0.0f, 0.68f));
    auto color = missing_texture_count > 0 ? Settings::GetMissingAssetTextColor() : ImVec4(1,1,1,1);
    ImGui::TextColored(color, message.c_str()); 
}

void AssetDoctor::Interface::DrawMeshCount()
{
    std::string message(fmt::format("Missing {} meshes.", missing_mesh_count.load()));
    float line_width = ImGui::CalcTextSize(message.c_str()).x;
    float line_height = ImGui::GetTextLineHeightWithSpacing();
    auto screen_pos = ImGui::GetCursorScreenPos(); 
    screen_pos.x -= line_width; 
    ImGui::SetCursorScreenPos(screen_pos); 
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImGui::GetCursorScreenPos(),
        ImGui::GetCursorScreenPos() + ImVec2(line_width,
                                             line_height),
        ImColor(0.0f, 0.0f, 0.0f, 0.68f));
    auto color = missing_mesh_count > 0 ? Settings::GetMissingAssetTextColor() : ImVec4(1,1,1,1);
    ImGui::TextColored(color, message.c_str()); 
}
void AssetDoctor::Interface::DrawCounters()
{
    auto size = ImGui::GetWindowSize();
    ImGui::SetCursorScreenPos(ImVec2(size.x, 0)); 
    DrawHeader(); 
    ImGui::SetCursorScreenPos(ImVec2(size.x, ImGui::GetTextLineHeightWithSpacing())); 
    DrawTextureCount(); 
    ImGui::SetCursorScreenPos(ImVec2(size.x, ImGui::GetTextLineHeightWithSpacing()*2)); 
    DrawMeshCount(); 
}
void AssetDoctor::Interface::DrawHeader()
{
    std::string message("Asset Doctor:"); 
    float line_width = ImGui::CalcTextSize(message.c_str()).x;
    float line_height = ImGui::GetTextLineHeightWithSpacing();
    auto screen_pos = ImGui::GetCursorScreenPos(); 
    screen_pos.x -= line_width; 
    ImGui::SetCursorScreenPos(screen_pos); 
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImGui::GetCursorScreenPos(),
        ImGui::GetCursorScreenPos() + ImVec2(line_width,
                                             line_height),
        ImColor(0.0f, 0.0f, 0.0f, 0.68f));
    ImGui::TextColored(ImVec4(1,1,1,1), message.c_str()); 
}


void AssetDoctor::Interface::DrawLabelTexturePath(TESObjectREFR *refr)
{
    DrawLabelTexturePath(refr, refr->Get3D2());
}
void AssetDoctor::Interface::DrawLabel(NiAVObject *mesh)
{
    switch(label_mode)
    {
        case LabelMode::MeshCount:
            DrawLabelMeshCount(mesh);
            break;
        case LabelMode::MeshPaths:
            DrawLabelMeshPath(mesh->GetUserData());
            break;
        case LabelMode::TexturePaths:
            DrawLabelTexturePath(nullptr, mesh);
            break;
    }
}

void AssetDoctor::Interface::DrawLabel(TESObjectREFR *refr)
{
    DrawLabel(refr->Get3D2());
}

void AssetDoctor::Interface::DrawLabelMeshPath(TESObjectREFR *refr)
{
    if (!refr) { return; }
    auto* bound_obj = refr->GetObjectReference();
    if (!bound_obj) { return; }

    auto* model = bound_obj->As<TESModel>();
    if (!model) { return; }

    const char *raw_model_path = model->GetModel();
    if (!raw_model_path || raw_model_path[0] == '\0')
    {
        return;
    }

    auto size = ImGui::GetWindowSize();
    float scale_x = size.x * .75;
    float scale_y = size.y * .75;

    RE::NiPoint3 target_pos = refr->GetPosition();
    float x, y, z;
    std::string model_path(raw_model_path);
    float line_height = ImGui::GetTextLineHeightWithSpacing();
    float line_width = ImGui::CalcTextSize(model_path.c_str()).x;
    NiCamera::WorldPtToScreenPt3((float(*)[4])world_to_cam_matrix, *view_port, target_pos, x, y, z, 1e-5f);
    y *= scale_y;
    x *= scale_x;
    if ((y <= 0.0f && x <= 0.0f) || (y >= size.y || x >= size.x))
    {
        x = size.x / 2 - line_width;
        y = size.y / 2;
    }
    else
    {
        x = MathUtil::Clamp(x, 0.0f, size.x - line_width);
        y = MathUtil::Clamp(y, 0.0f, size.y);
    }

    y += (y < size.y / 2) ? (line_height * label_count) : -(line_height * label_count);
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImGui::GetCursorScreenPos(),
        ImGui::GetCursorScreenPos() + ImVec2(line_width,
                                             line_height),
        ImColor(0.0f, 0.0f, 0.0f, 0.68f));
    auto status = Validator::ValidateMeshPath(refr, model_path);
            switch(status)
        {
            case Validator::AssetStatus::Missing:
                ImGui::TextColored(Settings::GetMissingAssetTextColor(), raw_model_path);
                break;
            case Validator::AssetStatus::Archive:
                ImGui::TextColored(Settings::GetArchiveAssetTextColor(), raw_model_path);
                break;
            case Validator::AssetStatus::Loose:
                ImGui::TextColored(Settings::GetLooseAssetTextColor(), raw_model_path);
                break;
            default:
                ImGui::Text(raw_model_path);
                break;
        }
    // ImGui::TextColored(ImVec4(0, 0.9f, 0.9f, 1), message.c_str());

    label_count++;
}
void AssetDoctor::Interface::DrawLabelMeshCount(NiAVObject *mesh)
{
    if (!mesh) { return; }
    auto geoms = NifUtil::Node::GetAllGeometries(mesh);
    auto size = ImGui::GetWindowSize();
    int last_label_count = label_count;
    float scale_x = size.x * .75;
    float scale_y = size.y * .75;
    for (auto* geom : geoms)
    {
        if (!geom) { continue; }

        auto* trishape = netimmerse_cast<BSTriShape*>(geom);
        if (!trishape)
        {
            continue; 
        }
        const char* name = trishape->name.c_str();

        uint16_t mesh_count= mesh_count_mode == MeshCountMode::Triangles ? trishape->GetTrishapeRuntimeData().triangleCount : trishape->GetTrishapeRuntimeData().vertexCount;
        auto mesh_count_mode_index = static_cast<int>(mesh_count_mode);
        std::string message = name && name[0] != '\0' ? std::format("{} : {} {}", name, mesh_count, mesh_count_units[mesh_count_mode_index]) : std::format("Trishape : {} {}", mesh_count, mesh_count_units[mesh_count_mode_index]);
        
        auto& geom_data = geom->GetGeometryRuntimeData();

        auto* model_data = geom_data.rendererData;
        RE::NiPoint3 target_pos = geom->world.translate;
        float x, y, z;
        float line_height = ImGui::GetTextLineHeightWithSpacing();
        float line_width = ImGui::CalcTextSize(message.c_str()).x;
        NiCamera::WorldPtToScreenPt3((float(*)[4])world_to_cam_matrix, *view_port, target_pos, x, y, z, 1e-5f);
        y *=  scale_y;
        x *= scale_x;
        if ((y <= 0.0f && x <= 0.0f) || (y >= size.y || x >= size.x))
        {
            x = size.x/2 - line_width; 
            y = size.y/2;
        }
        else 
        {
            x = MathUtil::Clamp(x, 0.0f, size.x - line_width);
            y = MathUtil::Clamp(y, 0.0f, size.y);
        }

        y += (y < size.y/2) ? (line_height * label_count) : -(line_height * label_count) ;
        ImGui::SetCursorScreenPos(ImVec2(x, y));
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(line_width,
                                                 line_height),
            ImColor(0.0f, 0.0f, 0.0f, 0.68f));
        
        ImGui::TextColored(ImVec4(0.9f,0.9f,0.9f,1), message.c_str());       
        label_count++;
    }
}
void AssetDoctor::Interface::DrawLabelTexturePath(TESObjectREFR* refr, NiAVObject* mesh)
{
    if (!mesh) { return; }
    auto geoms = NifUtil::Node::GetAllGeometries(mesh);
    auto size = ImGui::GetWindowSize();
    int last_label_count = label_count;
    float scale_x = size.x*.75;
    float scale_y = size.y*.75;
    
    for (auto* geom : geoms)
    {
        if (!geom) { continue; }

        auto effect_ptr = geom->GetGeometryRuntimeData().shaderProperty;

        auto* effect = effect_ptr.get();

        if (!effect) { continue; }

        const char *raw_texture_path = nullptr; 

        auto* lighting_shader = netimmerse_cast<BSLightingShaderProperty *>(effect);
        auto* effect_shader = netimmerse_cast<BSEffectShaderProperty *>(effect); 
        if (lighting_shader)
        {
            Validator::ValidateLightingShaderProperty(refr, lighting_shader); 
            auto* base_material = lighting_shader->material;
            if (!base_material) { continue; }

            auto* material = static_cast<BSLightingShaderMaterialBase*>(static_cast<BSShaderMaterial*>(base_material));
            if (!material) { continue; }

            auto texture_set_ptr = material->GetTextureSet();

            auto* texture_set = texture_set_ptr.get();
            if (!texture_set) { continue; }


            raw_texture_path = texture_set->GetTexturePath(static_cast<BSTextureSet::Texture>(texture_slot_index));            
        }
        else if (effect_shader)
        {
            Validator::ValidateEffectShaderProperty(refr, effect_shader);
            auto *base_material = effect_shader->material;
            if (!base_material)
            {
                return;
            }
            auto *material = static_cast<BSEffectShaderMaterial *>(base_material);
            if (!material)
            {
                return;
            }
            raw_texture_path = texture_slot_index & 1 ? material->greyscaleTexturePath.c_str() : material->sourceTexturePath.c_str();
        }

        if (!raw_texture_path || raw_texture_path[0] == '\0')
        {
            continue;
        }

        RE::NiPoint3 target_pos = geom->world.translate;
        float x, y, z;
        float line_height = ImGui::GetTextLineHeightWithSpacing();
        float line_width = ImGui::CalcTextSize(raw_texture_path).x;
        NiCamera::WorldPtToScreenPt3((float(*)[4])world_to_cam_matrix, *view_port, target_pos, x, y, z, 1e-5f);
        y *=  scale_y;
        x *= scale_x;
        if ((y <= 0.0f && x <= 0.0f) || (y >= size.y || x >= size.x))
        {
            x = size.x/2 - line_width; 
            y = size.y/2;
        }
        else 
        {
            x = MathUtil::Clamp(x, 0.0f, size.x - line_width);
            y = MathUtil::Clamp(y, 0.0f, size.y);
        }

        y += (y < size.y/2) ? (line_height * label_count) : -(line_height * label_count) ;
        std::string texture_path = raw_texture_path;
        auto status = refr ? Validator::ValidateTexturePath(refr, texture_path) : Validator::ValidateTexturePath(texture_path);

        ImGui::SetCursorScreenPos(ImVec2(x, y));
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(line_width,
                                                 line_height),
            ImColor(0.0f, 0.0f, 0.0f, 0.68f));
        switch(status)
        {
            case Validator::AssetStatus::Missing:
                ImGui::TextColored(Settings::GetMissingAssetTextColor(), raw_texture_path);
                break;
            case Validator::AssetStatus::Archive:
                ImGui::TextColored(Settings::GetArchiveAssetTextColor(), raw_texture_path);
                break;
            case Validator::AssetStatus::Loose:
                ImGui::TextColored(Settings::GetLooseAssetTextColor(), raw_texture_path);
                break;
            default:
                ImGui::Text(raw_texture_path);
                break;
        }
        label_count++;


        
    }
    

    if (label_count == last_label_count)
    {
        const char*  empty_message = empty_texture_slot_names[texture_slot_index];

        ImGui::SetCursorScreenPos(size / 2.0f);
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(ImGui::CalcTextSize(empty_message).x,
                                                 ImGui::GetTextLineHeightWithSpacing()),
            ImColor(0.0f, 0.0f, 0.0f, 0.68f));

        ImGui::Text(empty_message);
    }
}


void AssetDoctor::Interface::DrawTerrainPanel(const TerrainSnapshot& snapshot)
{
    const auto viewport = ImGui::GetMainViewport();
    struct Row
    {
        std::string text;
        ImVec4 color;
        ImVec2 size;
    };
    std::vector<Row> rows;
    const auto statusColor = [](TerrainResourceStatus status) {
        switch (status) {
        case TerrainResourceStatus::Loose: return Settings::GetLooseAssetTextColor();
        case TerrainResourceStatus::Archive: return Settings::GetArchiveAssetTextColor();
        case TerrainResourceStatus::Missing:
        case TerrainResourceStatus::Invalid: return Settings::GetMissingAssetTextColor();
        case TerrainResourceStatus::Empty: return ImVec4(0.92f, 0.92f, 0.92f, 1.0f);
        }
        return ImVec4(0.92f, 0.92f, 0.92f, 1.0f);
    };
    if (snapshot.contributionsValid) {
        for (const auto& contribution : snapshot.contributions) {
            if (contribution.diffusePath.empty() || !std::isfinite(contribution.weight) || contribution.weight <= 0.0f) { continue; }
            const auto percent = contribution.weight * 100.0f;
            const std::string estimate = percent < 0.1f ? "<0.1%" : (percent < 10.0f ? std::format("{:.1f}%", percent) : std::format("{:.0f}%", percent));
            rows.push_back({ std::format("{}~{} {}", contribution.isDominant ? "* " : "", estimate,
                contribution.diffusePath), statusColor(contribution.status), {} });
        }
    } else {
        std::unordered_set<std::string> seenPaths;
        const auto addDiffuse = [&](const TerrainLayer& layer, const char* prefix) {
            const auto& diffuse = layer.paths[0];
            if (diffuse.path.empty()) { return; }
            std::string key(diffuse.path);
            std::replace(key.begin(), key.end(), '/', '\\');
            std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (!seenPaths.emplace(std::move(key)).second) { return; }
            rows.push_back({ std::format("{}: {}", prefix, diffuse.path), statusColor(diffuse.status), {} });
        };

        addDiffuse(snapshot.selected, "Selected");
        if (terrain_show_candidates.load(std::memory_order_relaxed)) {
            for (const auto& layer : snapshot.layers) { addDiffuse(layer, "Candidate"); }
        }
    }
    if (rows.empty()) {
        rows.push_back({ snapshot.contributionsValid ? "No diffuse contributors reported" : "Selected diffuse texture unavailable", ImVec4(0.92f, 0.92f, 0.92f, 1.0f), {} });
    }

    const ImVec2 center(viewport->Pos.x + viewport->Size.x * 0.5f, viewport->Pos.y + viewport->Size.y * 0.5f);
    const float x = std::min(center.x + 16.0f, viewport->Pos.x + viewport->Size.x - 280.0f);
    const float maxWidth = std::max(120.0f, viewport->Pos.x + viewport->Size.x - x - 8.0f);
    float totalHeight = 0.0f;
    for (auto& row : rows) {
        row.size = ImGui::CalcTextSize(row.text.c_str(), nullptr, false, maxWidth - 8.0f);
        totalHeight += row.size.y + 3.0f;
    }
    float y = center.y - totalHeight * 0.5f;
    y = std::clamp(y, viewport->Pos.y + 6.0f, std::max(viewport->Pos.y + 6.0f, viewport->Pos.y + viewport->Size.y - totalHeight - 6.0f));
    for (const auto& row : rows) {
        const ImVec2 pos(x, y);
        ImGui::SetCursorScreenPos(pos);
        ImGui::GetWindowDrawList()->AddRectFilled(pos - ImVec2(4.0f, 2.0f), pos + ImVec2(std::min(maxWidth, row.size.x + 8.0f), row.size.y + 2.0f), ImColor(0.0f, 0.0f, 0.0f, 0.68f));
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + maxWidth - 8.0f);
        ImGui::TextColored(row.color, "%s", row.text.c_str());
        ImGui::PopTextWrapPos();
        y += row.size.y + 3.0f;
    }
}



void AssetDoctor::Interface::DrawLabels()
{   
    if (!label_enabled) { return; }
    auto* pick_data = CrosshairPickData::GetSingleton();
    auto* ui = UI::GetSingleton();
    if (!pick_data || !world_to_cam_matrix || !view_port || !ui) { return; }
    label_count = 0;
    bool terrainUnsupported = false;
    const bool pausedMenu = ui->IsMenuOpen("Main Menu") || ui->IsMenuOpen("Loading Menu") ||
        ui->IsMenuOpen("MapMenu") || ui->IsMenuOpen("Journal Menu") || ui->IsMenuOpen("InventoryMenu") ||
        ui->IsMenuOpen("MagicMenu") || ui->IsMenuOpen("FavoritesMenu") || ui->IsMenuOpen("Console");
    if (pausedMenu) {
        if (!terrain_ui_suspended) { TerrainInspection::Reset(); terrain_ui_suspended = true; }
        return;
    }
    if (terrain_ui_suspended) { TerrainInspection::Reset(); terrain_ui_suspended = false; }
    if (label_mode == LabelMode::TexturePaths && Settings::IsTerrainEnabled()) {
        TerrainInspection::Request(std::clamp(raycast_distance, 64.0f, 8192.0f),
            Settings::GetTerrainIntervalSeconds(), terrain_show_candidates.load(std::memory_order_relaxed));
        const auto terrain = TerrainInspection::GetSnapshot();
        if (terrain && terrain->status == TerrainStatus::Ready) {
            DrawTerrainPanel(*terrain);
            return;
        }
        if (terrain && terrain->status == TerrainStatus::UnknownHit && !pick_data->GetActiveTarget().get().get()) {
            ImGui::SetCursorScreenPos(ImVec2(ImGui::GetMainViewport()->Pos.x + ImGui::GetMainViewport()->Size.x * 0.5f,
                ImGui::GetMainViewport()->Pos.y + ImGui::GetMainViewport()->Size.y * 0.5f + 18.0f));
            ImGui::TextUnformatted("Terrain inspection unavailable: hit could not be classified");
            return;
        }
        if (terrain && (terrain->status == TerrainStatus::NoHit || terrain->status == TerrainStatus::Unavailable || terrain->status == TerrainStatus::Idle)) {
            auto* target = pick_data->GetActiveTarget().get().get();
            if (!target) {
                ImGui::SetCursorScreenPos(ImVec2(ImGui::GetMainViewport()->Pos.x + ImGui::GetMainViewport()->Size.x * 0.5f,
                    ImGui::GetMainViewport()->Pos.y + ImGui::GetMainViewport()->Size.y * 0.5f + 18.0f));
                ImGui::TextWrapped("%s", terrain->message.empty() ? "Terrain inspection unavailable" : terrain->message.c_str());
                return;
            }
        }
        terrainUnsupported = terrain && terrain->status == TerrainStatus::UnsupportedRuntime;
    }
    auto *pick_ref = pick_data->GetActiveTarget().get().get();

    if (!pick_ref)
    {
        //raycast as backup
        float ray_dist;
        NiPoint3 hit_pos; 
        auto *mesh = CastMeshRayFromCamera(raycast_distance, &ray_dist, &hit_pos);
        if (!mesh) {
            if (terrainUnsupported) {
                ImGui::SetCursorScreenPos(ImVec2(ImGui::GetMainViewport()->Pos.x + ImGui::GetMainViewport()->Size.x * 0.5f,
                    ImGui::GetMainViewport()->Pos.y + ImGui::GetMainViewport()->Size.y * 0.5f + 18.0f));
                ImGui::TextUnformatted("Terrain inspection unavailable on this runtime");
            }
            return;
        }
        // DrawLabelTexture(mesh);
        DrawLabel(mesh);
        return;
        
    }
    
    DrawLabel(pick_ref);






    //group 
    // auto *tes = TES::GetSingleton();

    // tes->ForEachReferenceInRange(pick_ref, 50.0f, [&](RE::TESObjectREFR &b_ref)
    //                              {
	// 			if (const auto base = b_ref.GetBaseObject(); base && b_ref.Is3DLoaded()) {
	// 				DrawLabel(&b_ref);
	// 			}
	// 			return RE::BSContainer::ForEachResult::kContinue; });
}



