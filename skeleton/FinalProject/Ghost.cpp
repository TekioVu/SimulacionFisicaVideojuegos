#include "Ghost.h"
#include "../Utils/ProbabilityDistributions.h"

using namespace physx;

Ghost::Ghost(PxPhysics* physics, PxScene* scene, PxMaterial* material,
    const PxVec3& pos, Vector4 color)
    : Character(physics, scene, material, pos, BODY_RADIUS, color)
{
    // Trigger algo menor que el cuerpo: onTrigger avisa cuando Pac-Man lo toca.
    // (Primero se quita de la simulacion y luego se marca como trigger.)
    PxShape* trigger = CreateShape(PxSphereGeometry(BODY_RADIUS * 1.3f), material);
    trigger->setFlag(PxShapeFlag::eSIMULATION_SHAPE, false);
    trigger->setFlag(PxShapeFlag::eTRIGGER_SHAPE, true);
    body->attachShape(*trigger);
    trigger->release();

    const float legRadius = BODY_RADIUS * 0.3f;
    const float dx = BODY_RADIUS * 0.6f;
    const float dy = -BODY_RADIUS * 0.9f;

    legOffsets = {
        PxVec3(-dx, dy, -dx), PxVec3(dx, dy, -dx),
        PxVec3(-dx, dy,  dx), PxVec3(dx, dy,  dx)
    };

    // Las patas son solo visuales: siguen la pose del cuerpo, sin fisica propia.
    PxShape* legShape = CreateShape(PxSphereGeometry(legRadius));
    for (int i = 0; i < NUM_LEGS; i++) {
        legTransforms[i] = getPose() * PxTransform(legOffsets[i]);
        legItems[i] = new RenderItem(legShape, &legTransforms[i], color);
    }
}

Ghost::~Ghost()
{
    for (auto& li : legItems) {
        if (li) { li->release(); li = nullptr; }
    }
}

void Ghost::calcNewDir(int r, int c, bool freeUp, bool freeDown, bool freeLeft, bool freeRight)
{
    if (actualDir != nextDir) return;   // ya hay un giro pendiente, que Map lo aplique

    bool free[5] = { false, freeRight, freeLeft, freeUp, freeDown };   // índice = tDir

    // Delante bloqueado o parado
    bool blocked = (actualDir == NONE) || !free[actualDir];
    bool newCell = (r != lastR || c != lastC);
    if (!blocked && !newCell) return;   // una decisión por celda, salvo que choque

    tDir back = NONE;
    switch (actualDir) {
    case UP: back = DOWN; break;
    case DOWN: back = UP; break;
    case LEFT: back = RIGHT; break;
    case RIGHT: back = LEFT; break;
    default: break;
    }

    std::vector<tDir> options;
    for (int d = RIGHT; d <= DOWN; d++)
        if (free[d] && d != back) options.push_back((tDir)d);

    if (options.empty() && back != NONE && free[back]) options.push_back(back);   // callejón sin salida
    if (options.empty()) return;

    lastR = r; lastC = c;
    setNextDir(options[UniformDistribution(0, (int)options.size() - 1)]);
}

void Ghost::update(double dt)
{
    updateLegs();

    // Antiasco: quiere avanzar pero casi no avanza (bloqueado por algo)
    if (actualDir != NONE && control > 0.5f) {
        PxVec3 v = body->getLinearVelocity();
        v.y = 0.0f;
        float along = v.dot(dirToVector(actualDir));
        stuckTime = (along < 2.0f) ? stuckTime + (float)dt : 0.0f;

        if (stuckTime > stuckLimit) {
            tDir back = NONE;
            switch (actualDir) {
            case UP: back = DOWN; break;
            case DOWN: back = UP; break;
            case LEFT: back = RIGHT; break;
            case RIGHT: back = LEFT; break;
            default: break;
            }
            setNextDir(back);                                    // Map aplica la media vuelta
            stuckTime = 0.0f;
            stuckLimit = (float)UniformDistribution(0.4, 1.2);   // espera distinta cada vez
        }
    }
    else stuckTime = 0.0f;
}

void Ghost::updateLegs()
{
    PxTransform pose = getPose();
    for (int i = 0; i < NUM_LEGS; i++)
        legTransforms[i] = pose * PxTransform(legOffsets[i]);
}