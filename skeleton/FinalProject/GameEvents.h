#pragma once
#include <PxPhysicsAPI.h>
#include <algorithm>
#include <unordered_set>
#include <vector>

class GameEvents : public physx::PxSimulationEventCallback
{
public:
    struct PlatformContact { physx::PxActor* platform; physx::PxActor* body; };

    physx::PxActor* pacmanActor = nullptr;      // cuerpo de Pac-Man
    std::vector<physx::PxActor*> eatenPills;    // pills tocadas por Pac-Man
    bool pacmanCaught = false;                  // Pac-Man ha tocado un fantasma

    std::unordered_set<physx::PxActor*> platformActors;
    std::vector<PlatformContact> onPlatform;

    void onTrigger(physx::PxTriggerPair* pairs, physx::PxU32 count) override
    {
        for (physx::PxU32 i = 0; i < count; i++) {
            const physx::PxTriggerPair& p = pairs[i];

            const bool removed =
                p.flags.isSet(physx::PxTriggerPairFlag::eREMOVED_SHAPE_TRIGGER) ||
                p.flags.isSet(physx::PxTriggerPairFlag::eREMOVED_SHAPE_OTHER);

            if (platformActors.count(p.triggerActor)) {
                auto same = [&](const PlatformContact& c) {
                    return c.platform == p.triggerActor && c.body == p.otherActor;
                    };
                if (!removed && p.status == physx::PxPairFlag::eNOTIFY_TOUCH_FOUND) {
                    if (std::none_of(onPlatform.begin(), onPlatform.end(), same))
                        onPlatform.push_back({ p.triggerActor, p.otherActor });
                }
                else { 
                    onPlatform.erase(std::remove_if(onPlatform.begin(), onPlatform.end(), same),
                        onPlatform.end());
                }
                continue;
            }

            if (removed) continue;
            if (p.status != physx::PxPairFlag::eNOTIFY_TOUCH_FOUND) continue;
            if (p.otherActor != pacmanActor) continue;

            if (p.triggerActor->is<physx::PxRigidStatic>())
                eatenPills.push_back(p.triggerActor);  
            else
                pacmanCaught = true;                     
        }
    }

    void onConstraintBreak(physx::PxConstraintInfo*, physx::PxU32) override {}
    void onWake(physx::PxActor**, physx::PxU32) override {}
    void onSleep(physx::PxActor**, physx::PxU32) override {}
    void onContact(const physx::PxContactPairHeader&, const physx::PxContactPair*, physx::PxU32) override {}
    void onAdvance(const physx::PxRigidBody* const*, const physx::PxTransform*, physx::PxU32) override {}
};