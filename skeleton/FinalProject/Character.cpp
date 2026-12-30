#include "Character.h"
#include <cmath>

using namespace physx;

Character::Character(PxPhysics* physics, PxScene* scene, PxMaterial* material,
    const PxVec3& pos, float radius, const Vector4& color)
{
    body = physics->createRigidDynamic(PxTransform(pos));
    shape = CreateShape(PxSphereGeometry(radius), material);   
    body->attachShape(*shape);
    PxRigidBodyExt::updateMassAndInertia(*body, 1.0f);
    mass = body->getMass();
    bodyRadius = radius;

    // El movimiento lo hacemos nosotros con fuerzas: sin gravedad, en el plano XZ y sin rodar.
    //body->setActorFlag(PxActorFlag::eDISABLE_GRAVITY, false);
    body->setRigidDynamicLockFlags(
        PxRigidDynamicLockFlag::eLOCK_ANGULAR_X |
        //PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y |
        PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z);
    body->setSolverIterationCounts(8, 2);
    body->userData = this;
    body->setMaxDepenetrationVelocity(5.0f);

    scene->addActor(*body);
    item = new RenderItem(shape, body, color);
}

Character::~Character()
{
    if (item) { item->release(); item = nullptr; }
    if (body) { body->release(); body = nullptr; }   // lo saca de la escena
}

void Character::steer(const PxVec3& cellCenter)
{
    PxVec3 dir = dirToVector(actualDir);
    PxVec3 v = body->getLinearVelocity();
    v.y = 0.0f;

    // Desvio respecto al centro del pasillo, solo en el eje perpendicular a la marcha
    PxVec3 off = cellCenter - getPosition();
    off.y = 0.0f;
    PxVec3 lateral = off - dir * off.dot(dir);

    PxVec3 desired = dir * speed + lateral * centerGain;

    // F = m * (v_deseada - v) / tau
    PxVec3 force = (desired - v) * (mass / tau);
    force.y = 0.0f;

    force *= control;
    body->addForce(force, PxForceMode::eFORCE);
}

void Character::rotateToNewDirection()
{
    rotate(getQuaternionForNewDirection());
}

void Character::rotate(const PxQuat& q)
{
    // Con la rotacion bloqueada, el yaw se fija directamente en la pose
    PxTransform t = body->getGlobalPose();
    t.q = q;
    body->setGlobalPose(t);
}

void Character::setPosition(const PxVec3& p)
{
    PxTransform t = body->getGlobalPose();
    t.p = p;
    body->setGlobalPose(t);
    body->setLinearVelocity(PxVec3(0.0f));
}

void Character::stop()
{
    actualDir = NONE;
    nextDir = NONE;
    body->setLinearVelocity(PxVec3(0.0f));
}

PxVec3 Character::dirToVector(tDir d)
{
    switch (d) {
    case RIGHT: return PxVec3(1, 0, 0);
    case LEFT:  return PxVec3(-1, 0, 0);
    case DOWN:  return PxVec3(0, 0, 1);
    case UP:    return PxVec3(0, 0, -1);
    default:    return PxVec3(0, 0, 0);
    }
}

bool Character::is180Turn() const
{
    return dirToVector(nextDir) == -dirToVector(actualDir);
}

PxQuat Character::getQuaternionForNewDirection()
{
    PxVec3 d = getNextDirVector();
    actualDir = nextDir;

    if (d.isZero()) return body->getGlobalPose().q;

    float qx = 0.0f, qy, qz = 0.0f, qw;
    if (d.z > 0.999f) {                    
        qy = 1.0f;
        qw = 0.0f;
    }
    else {
        float n = std::sqrt(2.0f * (1.0f - d.z));
        qy = -d.x / n;
        qw = (1.0f - d.z) / n;
    }
    return PxQuat(qx, qy, qz, qw);         
}