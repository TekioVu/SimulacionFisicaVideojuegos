#pragma once
#include "../Scenes/Scene.h"
#include "../Particle/ParticleSystem.h"
#include "../Particle/Particle.h"
#include "PacMan.h"
#include "Ghost.h"
#include "JumpPlatform.h"
#include "Map.h"
#include "GameEvents.h"
#include "../RenderUtils.hpp"
#include <deque>
#include <string>
#include <vector>

const int BLOCK_SIZE = 5;
const float PILL_RADIUS = BLOCK_SIZE / 5.0f;
const float POWER_RADIUS = PILL_RADIUS * 2.5f;

class FinalScene : public Scene
{
public:
	explicit FinalScene(std::string name) : Scene(std::move(name)) {}
	void init() override;
	void cleanup() override;
	void update(double dt) override;
	void keyPress(unsigned char key, const physx::PxTransform& camera) override;

public:
	// Enumeración del orden de los objetos a renderizar, para poder acceder a ellos por índice
	enum OBJECTS {

	};

private:
	// Muro estático (colisión real en PhysX) y pastilla (trigger estático)
	struct StaticBody { physx::PxRigidStatic* actor; RenderItem* item; };
	struct Pill { physx::PxRigidStatic* actor; RenderItem* item; bool power; };

	// Función para agregar un RenderItem a la escena, almacenando su transformada y color
	void addRenderItem(physx::PxShape* shape, const Vector3& pos, const Colors& color);
	void addWall(physx::PxShape* shape, const physx::PxVec3& pos);
	void addPill(physx::PxShape* shape, const physx::PxVec3& pos, bool power);
	void processEvents();   // procesa triggers de la simulación anterior
	void ReadMap();

	// deque: RenderItem guarda punteros a sus elementos y no deben invalidarse al crecer
	std::deque<physx::PxTransform> m_transforms;
	std::vector<RenderItem*> m_renderItems;

	Map mapa{ BLOCK_SIZE * 2.0f };

	physx::PxMaterial* mat = nullptr;      // fricción 0 y sin rebote
	GameEvents events;                     // callback de triggers
	physx::PxVec3 pacmanSpawn{ 0, 0, 0 };

	PacMan* pacman = nullptr;
	std::vector<Ghost*> ghosts;
	std::vector<StaticBody> walls;
	std::vector<Pill*> pills;
	std::vector<JumpPlatform*> platforms;
	std::vector<ParticleSystem*> particleSystems;
};