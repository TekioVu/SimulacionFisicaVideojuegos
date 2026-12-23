#pragma once
#include "Character.h"
#include <array>
#include <vector>

class Ghost : public Character
{
public:
    Ghost(physx::PxPhysics* physics, physx::PxScene* scene, physx::PxMaterial* material,
        const physx::PxVec3& pos, Vector4 color);
    ~Ghost();
    void update(double dt) override;
    void calcNewDir(int r, int c, bool freeUp, bool freeDown, bool freeLeft, bool freeRight) override;

private:
    static constexpr int NUM_LEGS = 4;
    static constexpr float BODY_RADIUS = 4.0f;   // debe ser < BLOCK_SIZE (el pasillo mide 2*BLOCK_SIZE)

    int lastR = -1, lastC = -1;   // última celda en la que decidió

    void updateLegs();

    std::array<physx::PxTransform, NUM_LEGS> legTransforms;
    std::array<physx::PxVec3, NUM_LEGS> legOffsets;
    std::array<RenderItem*, NUM_LEGS> legItems{};

    float stuckTime = 0.0f;
    float stuckLimit = 0.6f;
};