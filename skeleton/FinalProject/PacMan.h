#pragma once
#include "Character.h"

class PacMan : public Character
{
public:
    PacMan(physx::PxPhysics* physics, physx::PxScene* scene, physx::PxMaterial* material,
        const physx::PxVec3& pos);
    void keyPress(unsigned char key, const physx::PxTransform& camera);
    void update(double dt) override;
    void setCameraFrozen(bool f) { camFrozen = f; }

private:
    static constexpr float RADIUS = 4.0f;   // debe ser < BLOCK_SIZE (el pasillo mide 2*BLOCK_SIZE)

    enum class CamMode { ThirdPerson, TopDown };
    void updateCamera(double dt);
    void cycleCamera();

    enum class Input { Forward, Back, Left, Right, None };
    static Input keyToInput(unsigned char key);
    tDir resolveDir(Input in) const;
    static tDir vecToDir(const physx::PxVec3& v);

    physx::PxVec3 lastDir{ 0, 0, -1 };
    CamMode camMode = CamMode::ThirdPerson;
    physx::PxVec3 camEye{ 0, 0, 0 };
    physx::PxVec3 camDir{ 0, 0, -1 };
    bool camInit = false;
    float camSmooth = 6.0f;
    bool camFrozen = false;
};