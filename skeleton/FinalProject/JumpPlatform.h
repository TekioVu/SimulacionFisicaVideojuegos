#pragma once
#include <PxPhysicsAPI.h>
#include "../RenderUtils.hpp"   
#include "../Practica5/MuelleSR.h"
#include <cmath>

class JumpPlatform
{
public:
    JumpPlatform(physx::PxPhysics* physics, physx::PxScene* scene, physx::PxMaterial* material,
        const physx::PxVec3& pos, const Vector4& color,
        float k = 5000.0f, float zoneHeight = 8.0f);
    ~JumpPlatform();

    JumpPlatform(const JumpPlatform&) = delete;
    JumpPlatform& operator=(const JumpPlatform&) = delete;

    // Suma la fuerza del muelle a un cuerpo que esta dentro de la zona (antes de simulate()).
    void apply(physx::PxRigidDynamic* body) const;
    bool covers(const physx::PxVec3& p, float margin) const;
    physx::PxRigidStatic* getActor() const { return actor; }

private:
    static constexpr float HALF_WIDTH = 4.0f; 
    static constexpr float HALF_THICK = 0.1f;

    physx::PxRigidStatic* actor = nullptr;
    RenderItem* item = nullptr;
    float top = 0.0f;       
    float zoneHeight;
    float k;
};