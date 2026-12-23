#pragma once
#include <PxPhysicsAPI.h>
#include "../RenderUtils.hpp"   // RenderItem, CreateShape, Vector4 (ajusta la ruta a tu proyecto)

class Character
{
public:
    enum tDir { NONE, RIGHT, LEFT, UP, DOWN };

    // Crea un cuerpo dinamico esferico, sin gravedad, bloqueado en Y y sin rotacion libre.
    Character(physx::PxPhysics* physics, physx::PxScene* scene, physx::PxMaterial* material,
        const physx::PxVec3& pos, float radius, const Vector4& color);
    virtual ~Character();

    Character(const Character&) = delete;
    Character& operator=(const Character&) = delete;

    virtual void update(double dt) = 0;
    virtual void calcNewDir(int r, int c, bool freeUp, bool freeDown, bool freeLeft, bool freeRight) {}

    // Aplica las fuerzas de movimiento (llamar antes de gScene->simulate).
    // cellCenter = centro de la celda actual, para el centrado lateral en el pasillo.
    void steer(const physx::PxVec3& cellCenter);

    void rotateToNewDirection();
    bool isDirectionModified() const { return actualDir != nextDir; }
    bool is180Turn() const;

    void setNextDir(tDir d) { nextDir = d; }
    tDir getActualDir() const { return actualDir; }
    tDir getNextDir() const { return nextDir; }

    static physx::PxVec3 dirToVector(tDir d);
    virtual physx::PxVec3 getNextDirVector() const { return dirToVector(nextDir); }

    // Estado fisico
    physx::PxTransform getPose() const { return body->getGlobalPose(); }
    physx::PxVec3 getPosition() const { return body->getGlobalPose().p; }
    void setPosition(const physx::PxVec3& p);          // teletransporte (p. ej. reaparecer)
    void stop();                                        // anula velocidad y direccion
    physx::PxRigidDynamic* getBody() const { return body; }

    float getSpeed() const { return speed; }
    physx::PxVec3 getGridOrientation() const { return dirToVector(actualDir); }

    float getRadius() const { return bodyRadius; }
    void setControl(float s) { control = s; }  

    struct FlightState {
        bool  active = false;   // volando por la rafaga
        bool  armed = true;    // listo para recibir una rafaga
        float time = 0.0f;
        float blend = 1.0f;    // 0 = sin control, 1 = control total
    };
    FlightState flight;
    void resetFlight() { flight = FlightState(); }

protected:
    void rotate(const physx::PxQuat& q);
    physx::PxQuat getQuaternionForNewDirection();

    physx::PxRigidDynamic* body = nullptr;
    physx::PxShape* shape = nullptr;
    RenderItem* item = nullptr;

    float speed = 20.0f;         // velocidad objetivo de marcha
    float mass = 1.0f;
    float tau = 0.1f;            // tiempo de respuesta: menor = acelera/frena mas rapido
    float centerGain = 8.0f;     // intensidad del centrado lateral en el pasillo
    float bodyRadius = 0.0f;        // en protected
    float control = 1.0f;          // control de velocidad

    tDir actualDir = NONE;
    tDir nextDir = NONE;
};