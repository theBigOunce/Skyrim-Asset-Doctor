#pragma once 
#include "util.h"
#include "ray_math.h"
using namespace RE;
namespace AssetDoctor
{
    static RE::TESObjectREFR *CastRayAtPoint(RE::NiPoint3& a_pos, float a_range)
    {
    RE::NiPoint3 rayStart = a_pos;
	RE::NiPoint3 rayEnd = a_pos;
	rayStart.z += a_range;
	rayEnd.z -= a_range;
	auto havokWorldScale = RE::bhkWorld::GetWorldScale();
	RE::bhkPickData pick_data;
	pick_data.rayInput.from = rayStart * havokWorldScale;
	pick_data.rayInput.to = rayEnd * havokWorldScale;
	auto pc = RE::PlayerCharacter::GetSingleton();
	if (!pc) {
		return nullptr; 
	}
	if (!pc->GetParentCell() || !pc->GetParentCell()->GetbhkWorld()) {
		return nullptr; 
	}
	pc->GetParentCell()->GetbhkWorld()->PickObject(pick_data);
	if (pick_data.rayOutput.HasHit()) {
		RE::NiPoint3 hitpos = rayStart + (rayEnd - rayStart) * pick_data.rayOutput.hitFraction;
        a_pos = hitpos; // update the position to the hit position
        auto collidable = pick_data.rayOutput.rootCollidable;
        if (collidable)
        {
            RE::TESObjectREFR *ref = RE::TESHavokUtilities::FindCollidableRef(*collidable);
            if (ref)
            {
                return ref;
            }
        }
	}
	return nullptr; 
    }
    static RE::TESObjectREFR *CastRefRayFromActor(RE::Actor *a_actor, RE::NiPoint3 a_rayEnd, float a_castPos, float *ret_rayDist)
    {
        auto havokWorldScale = RE::bhkWorld::GetWorldScale();
        RE::bhkPickData pick_data;
        RE::NiPoint3 rayStart = a_actor->GetPosition();
        float castHeight = a_actor->GetHeight() * a_castPos;
        rayStart.z += castHeight; // cast from center of actor
        /*Setup ray*/
        pick_data.rayInput.from = rayStart * havokWorldScale;
        pick_data.rayInput.to = a_rayEnd * havokWorldScale;

        /*Setup collision filter, ignoring the actor.*/
        RE::CFilter collisionFilterInfo{};
        a_actor->GetCollisionFilterInfo(collisionFilterInfo);
        pick_data.rayInput.filterInfo.SetSystemGroup(collisionFilterInfo.GetSystemGroup());
        pick_data.rayInput.filterInfo.SetCollisionLayer(RE::COL_LAYER::kCharController);
        /*Do*/
        a_actor->GetParentCell()->GetbhkWorld()->PickObject(pick_data);
        if (pick_data.rayOutput.HasHit())
        {
            RE::NiPoint3 hitpos = rayStart + (a_rayEnd - rayStart) * pick_data.rayOutput.hitFraction;
            if (ret_rayDist)
            {
                *ret_rayDist = hitpos.GetDistance(rayStart);
            }

            auto collidable = pick_data.rayOutput.rootCollidable;
            if (collidable)
            {
                RE::TESObjectREFR *ref = RE::TESHavokUtilities::FindCollidableRef(*collidable);
                if (ref)
                {
                    return ref;
                }
            }
        }
        return nullptr;
    }
    static NiAVObject* CastMeshRayFromActor(RE::Actor *a_actor, RE::NiPoint3 a_rayEnd, float a_castPos, float *ret_rayDist)
    {
        auto havokWorldScale = RE::bhkWorld::GetWorldScale();
        RE::bhkPickData pick_data;
        RE::NiPoint3 rayStart = a_actor->GetPosition();
        float castHeight = a_actor->GetHeight() * a_castPos;
        rayStart.z += castHeight; // cast from center of actor
        /*Setup ray*/
        pick_data.rayInput.from = rayStart * havokWorldScale;
        pick_data.rayInput.to = a_rayEnd * havokWorldScale;

        /*Setup collision filter, ignoring the actor.*/
        RE::CFilter collisionFilterInfo{};
        a_actor->GetCollisionFilterInfo(collisionFilterInfo);
        pick_data.rayInput.filterInfo.SetSystemGroup(collisionFilterInfo.GetSystemGroup());
        pick_data.rayInput.filterInfo.SetCollisionLayer(RE::COL_LAYER::kCharController);
        /*Do*/
        a_actor->GetParentCell()->GetbhkWorld()->PickObject(pick_data);
        if (pick_data.rayOutput.HasHit())
        {
            RE::NiPoint3 hitpos = rayStart + (a_rayEnd - rayStart) * pick_data.rayOutput.hitFraction;
            if (ret_rayDist)
            {
                *ret_rayDist = hitpos.GetDistance(rayStart);
            }

            auto collidable = pick_data.rayOutput.rootCollidable;
            if (collidable)
            {
                auto *obj = RE::TESHavokUtilities::FindCollidableObject(*collidable);
                if (obj)
                {
                    return obj;
                }
            }
        }
        return nullptr;        
    }
    enum class CameraHitKind
    {
        NoHit,
        Object,
        Landscape,
        Unknown
    };

    struct CameraRayHit
    {
        CameraHitKind kind{ CameraHitKind::NoHit };
        RE::NiPoint3 position{};
        float distance{};
        RE::NiAVObject* object{};
    };

    // Call from a game-thread task. PickObject conditionally acquires/releases
    // the world read lock internally; do not wrap it in another world lock.
    // The collidable and returned scene object are only valid for immediate use.
    static CameraRayHit CastCameraRay(float rayDist)
    {
        CameraRayHit result{};
        const auto havokWorldScale = RE::bhkWorld::GetWorldScale();
        if (!std::isfinite(havokWorldScale) || havokWorldScale <= 0.0f) {
            return result;
        }

        auto* camera = Main::WorldRootCamera();
        if (!camera) { return result; }
        const auto rayOrigin = camera->world.translate;
        RayMath::Vec3 direction{ camera->world.rotate.entry[0][0], camera->world.rotate.entry[1][0], camera->world.rotate.entry[2][0] };
        RayMath::Vec3 origin{ rayOrigin.x, rayOrigin.y, rayOrigin.z };
        if (!RayMath::Normalize(direction) || !RayMath::IsValidRay(origin, direction, rayDist)) { return result; }

        const auto rayEndWorld = RayMath::Add(origin, RayMath::Scale(direction, rayDist));
        const auto rayStart = RayMath::ToHavok(origin, havokWorldScale);
        const auto rayEnd = RayMath::ToHavok(rayEndWorld, havokWorldScale);
        if (!RayMath::IsFinite(rayEndWorld) || !RayMath::IsFinite(rayStart) || !RayMath::IsFinite(rayEnd)) { return result; }
        RE::bhkPickData pick_data{};

        pick_data.rayInput.from = RE::NiPoint3(rayStart.x, rayStart.y, rayStart.z);
        pick_data.rayInput.to = RE::NiPoint3(rayEnd.x, rayEnd.y, rayEnd.z);

        /*Setup collision filter, ignoring the player and any actors*/
        RE::CFilter collisionFilterInfo{};
        auto* player = PlayerCharacter::GetSingleton();
        if (!player || !player->Is3DLoaded()) { return result; }

        player->GetCollisionFilterInfo(collisionFilterInfo);
        pick_data.rayInput.filterInfo.SetSystemGroup(collisionFilterInfo.GetSystemGroup());
        pick_data.rayInput.filterInfo.SetCollisionLayer(RE::COL_LAYER::kCharController);

        /*Do*/
        auto* parentCell = player->GetParentCell();
        if (!parentCell) { return result; }
        auto* bhkWorld =  parentCell->GetbhkWorld();
        if (!bhkWorld) { return result; }
        
        bhkWorld->PickObject(pick_data);
        if (pick_data.rayOutput.HasHit() && RayMath::IsValidFraction(pick_data.rayOutput.hitFraction))
        {
            const auto hitHavok = RayMath::Lerp(rayStart, rayEnd, pick_data.rayOutput.hitFraction);
            const auto hitWorld = RayMath::ToWorld(hitHavok, havokWorldScale);
            if (!RayMath::IsFinite(hitWorld)) { return result; }
            result.position = RE::NiPoint3(hitWorld.x, hitWorld.y, hitWorld.z);
            result.distance = rayDist * pick_data.rayOutput.hitFraction;
            const auto* collidable = pick_data.rayOutput.rootCollidable;
            if (!collidable) { result.kind = CameraHitKind::Unknown; return result; }

            if (!std::isfinite(result.distance)) { return result; }

            // This classification is verified only for Skyrim 1.7.104. On other
            // runtimes, preserve the legacy engine object mapping and stay Unknown
            // when FindCollidableObject cannot represent the nearest collision.
            if (REL::Module::get().version() == SKSE::RUNTIME_SSE_1_7_104) {
                // FindCollidableObject checks the upper collision filter bits for
                // hkpCollidable::kTerrain (0x10000) before mapping terrain.
                // A missing TESObjectREFR or scene object alone is not terrain.
                if ((collidable->broadPhaseHandle.collisionFilterInfo.filter & RE::hkpCollidable::kBelongsTo) == RE::hkpCollidable::kTerrain) {
                    result.kind = CameraHitKind::Landscape;
                    return result;
                }
            }
            result.object = RE::TESHavokUtilities::FindCollidableObject(*collidable);
            result.kind = result.object ? CameraHitKind::Object : CameraHitKind::Unknown;
        }
        return result;
    }

    // Legacy object-only adapter. Outputs are deterministic even when the ray
    // misses or hits landscape, whose useful hit data is available via CastCameraRay.
    static NiAVObject* CastMeshRayFromCamera(float rayDist, float* ret_rayDist, NiPoint3* hitPos)
    {
        if (ret_rayDist) { *ret_rayDist = 0.0f; }
        if (hitPos) { *hitPos = NiPoint3{}; }
        const auto hit = CastCameraRay(rayDist);
        if (hit.kind == CameraHitKind::NoHit) { return nullptr; }
        if (ret_rayDist) { *ret_rayDist = hit.distance; }
        if (hitPos) { *hitPos = hit.position; }
        return hit.object;
    }    
}
