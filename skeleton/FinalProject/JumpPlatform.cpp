#include "JumpPlatform.h"

using namespace physx;

JumpPlatform::JumpPlatform(PxPhysics* physics, PxScene* scene, PxMaterial* material,
    const PxVec3& pos, const Vector4& color, float k_, float zoneHeight_)
    : zoneHeight(zoneHeight_), k(k_)
{
    top = pos.y + 2.0f * HALF_THICK;
    actor = physics->createRigidStatic(PxTransform(PxVec3(pos.x, pos.y + HALF_THICK, pos.z)));

    // Placa visible
    PxShape* plate = CreateShape(PxBoxGeometry(HALF_WIDTH, HALF_THICK, HALF_WIDTH), material);
    actor->attachShape(*plate);

    // Zona de impulso: trigger justo encima de la placa (primero fuera de la simulacion, luego trigger)
    PxShape* zone = CreateShape(PxBoxGeometry(HALF_WIDTH, zoneHeight * 0.5f, HALF_WIDTH), material);
    zone->setFlag(PxShapeFlag::eSIMULATION_SHAPE, false);
    zone->setFlag(PxShapeFlag::eTRIGGER_SHAPE, true);
    zone->setLocalPose(PxTransform(PxVec3(0.0f, HALF_THICK + zoneHeight * 0.5f, 0.0f)));
    actor->attachShape(*zone);

    actor->userData = this;     // FinalScene lo recupera desde el contacto
    scene->addActor(*actor);

    item = new RenderItem(plate, actor, color);   // solo se dibuja la placa

    plate->release();
    zone->release();
}

JumpPlatform::~JumpPlatform()
{
    if (item) { item->release(); item = nullptr; }
    if (actor) { actor->release(); actor = nullptr; }
}

void JumpPlatform::apply(PxRigidDynamic* body) const
{
    if (!body) return;

    PxVec3 p = body->getGlobalPose().p;
    float anchorY = top + zoneHeight;

    // El muelle solo EMPUJA hacia arriba: al llegar a la altura del anclaje deja de actuar
    // (si no, tiraria de vuelta hacia abajo y lo mantendria oscilando dentro de la zona).
    if (p.y >= anchorY) return;

    // Si va cayendo, no se vuelve a lanzar a mitad de caida
    if (body->getLinearVelocity().y < -0.5f) return;

    MuelleSR muelle(PxVec3(p.x, anchorY, p.z), 0.0f, k);
    muelle.updateForce(body);
}

bool JumpPlatform::covers(const physx::PxVec3& p, float margin) const
{
    physx::PxVec3 c = actor->getGlobalPose().p;
    return std::fabs(p.x - c.x) < HALF_WIDTH + margin &&
        std::fabs(p.z - c.z) < HALF_WIDTH + margin;
}