#pragma once
#include <PxPhysicsAPI.h>
#include <vector>

// Recoge los eventos de trigger durante simulate(). NO modifica la escena aqui:
// solo apunta que ha pasado, y FinalScene::update lo procesa antes del siguiente simulate().
class GameEvents : public physx::PxSimulationEventCallback
{
public:
    physx::PxActor* pacmanActor = nullptr;      // cuerpo de Pac-Man
    std::vector<physx::PxActor*> eatenPills;    // pastillas tocadas por Pac-Man
    bool pacmanCaught = false;                  // Pac-Man ha tocado un fantasma

    void onTrigger(physx::PxTriggerPair* pairs, physx::PxU32 count) override
    {
        for (physx::PxU32 i = 0; i < count; i++) {
            const physx::PxTriggerPair& p = pairs[i];

            // Ignorar si alguna shape se elimino
            if (p.flags & (physx::PxTriggerPairFlag::eREMOVED_SHAPE_TRIGGER |
                physx::PxTriggerPairFlag::eREMOVED_SHAPE_OTHER))
                continue;
            if (p.status != physx::PxPairFlag::eNOTIFY_TOUCH_FOUND) continue;
            if (p.otherActor != pacmanActor) continue;   // solo nos importa Pac-Man

            if (p.triggerActor->is<physx::PxRigidStatic>())
                eatenPills.push_back(p.triggerActor);    // pastilla (actor estatico)
            else
                pacmanCaught = true;                     // trigger de un fantasma (actor dinamico)
        }
    }

    void onConstraintBreak(physx::PxConstraintInfo*, physx::PxU32) override {}
    void onWake(physx::PxActor**, physx::PxU32) override {}
    void onSleep(physx::PxActor**, physx::PxU32) override {}
    void onContact(const physx::PxContactPairHeader&, const physx::PxContactPair*, physx::PxU32) override {}
    void onAdvance(const physx::PxRigidBody* const*, const physx::PxTransform*, physx::PxU32) override {}
};