#pragma once
#include <PxPhysicsAPI.h>
#include "../RenderUtils.hpp"   // RenderItem, CreateShape, Vector4 (ajusta la ruta)
#include "../Practica5/MuelleSR.h"
#include <cmath>

// Plataforma de salto: actor estatico con
//  - una placa fina visible (colision normal), y
//  - una zona TRIGGER encima: mientras un cuerpo dinamico esta dentro, FinalScene llama a apply()
//    cada frame y el muelle tira de el hacia arriba. La gravedad de la escena sigue actuando.
class JumpPlatform
{
public:
    // pos.y = altura de la superficie donde se apoya la plataforma (el suelo); x,z = centro.
    // k: rigidez del muelle. zoneHeight: alto de la zona de impulso (y altura del anclaje).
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
    static constexpr float HALF_WIDTH = 4.0f;    // < BLOCK_SIZE: cabe en el pasillo
    static constexpr float HALF_THICK = 0.1f;

    physx::PxRigidStatic* actor = nullptr;
    RenderItem* item = nullptr;
    float top = 0.0f;          // cara superior de la placa
    float zoneHeight;
    float k;
};