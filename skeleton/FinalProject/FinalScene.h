#pragma once
#include "../Scenes/Scene.h"
#include "../Particle/ParticleSystem.h"
#include "../Particle/Particle.h"
#include "../Forces/WindGenerator.h"
#include "../Forces/ExplosionGenerator.h"
#include "../Practica5/VientoSR.h"
#include "PacMan.h"
#include "Ghost.h"
#include "JumpPlatform.h"
#include "Map.h"
#include "GameEvents.h"
#include "../RenderUtils.hpp"
#include <deque>
#include <string>
#include <random>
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

	void createWindSystem();
	void setWindDirection(float dx, float dz);   
	void updateWind(double dt);      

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

	static constexpr float PERIMETER_TOP = 30.0f;   // altura de la parte superior de los muros exteriores
	void addPerimeter(int cols, int rows);
	
	static constexpr float WIND_SPEED = 14.0f;
	int mapCols = 0, mapRows = 0;
	int windIdx = 0;
	WindGenerator* windGen = nullptr;

	static constexpr float WIND_TURN_RATE = 0.7f;   // rad/s (~40 grados/s): lo rapido que gira el viento
	std::mt19937 windRng{ std::random_device{}() };
	float windAngle = 0.0f;        // direccion actual (0 = +X, en el plano XZ)
	float windTarget = 0.0f;       // direccion hacia la que gira
	float windTimer = 0.0f;
	float windNextChange = 8.0f;   // segundos hasta elegir un nuevo objetivo

	static constexpr float GUST_SPEED = 16.0f;   // velocidad horizontal que le da la rafaga
	bool gustArmed = true;                       // listo para recibir una rafaga
	bool gustActive = false;                     // volando por la rafaga
	float gustTime = 0.0f;
	static constexpr float GUST_RECOVERY = 1.5f;   // segundos que tarda en recuperar el control tras aterrizar
	float gustBlend = 1.0f;                        // 0 = sin control, 1 = control total
	static constexpr float EXTRA_GRAVITY = 40.0f;   // se suma a los 9.8 de la escena
	VientoSR windSR{ Vector3(WIND_SPEED, 0.0f, 0.0f), 5000.0f };   // k1: fuerza del empuje
	void updateFlight(Character* c, double dt, bool frozen);

	struct Explosion { ParticleSystem* ps; float timeLeft; };
	std::vector<Explosion> explosions;
	void spawnExplosion(const physx::PxVec3& pos);
	void updateExplosions(double dt);

	static constexpr float DEATH_TIME = 1.8f;   // segundos que se ve la explosion antes de reaparecer
	bool dying = false;
	float dyingTime = 0.0f;

	static constexpr float EXPLOSION_TIME = 0.7f;
	static constexpr float EXPLOSION_RADIUS = 40.0f;
	static constexpr float EXPLOSION_K = 40000.0f;
	static constexpr float EXPLOSION_TAU = 1.0f;     // la fuerza dura mas que la emision
};