#pragma once
#include "../Scenes/Scene.h"
#include "../Particle/ParticleSystem.h"
#include "../Particle/Particle.h"
#include "../Forces/WindGenerator.h"
#include "../Forces/ExplosionGenerator.h"
#include "../Practica5/VientoSR.h"
#include "../Practica5/SistemaSolidoRigido.h"
#include "../RenderUtils.hpp"
#include "PacMan.h"
#include "Ghost.h"
#include "JumpPlatform.h"
#include "Map.h"
#include "GameEvents.h"
#include <deque>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Constantes del mapa
// ---------------------------------------------------------------------------
constexpr int   BLOCK_SIZE = 5;                     
constexpr float PILL_RADIUS = BLOCK_SIZE / 5.0f;
constexpr float POWER_RADIUS = PILL_RADIUS * 2.5f;

class FinalScene : public Scene
{
public:
	explicit FinalScene(std::string name) : Scene(std::move(name)) {}

	void init() override;
	void cleanup() override;
	void update(double dt) override;
	void keyPress(unsigned char key, const physx::PxTransform& camera) override;

private:
	// ======================= Tipos auxiliares =======================
	struct StaticBody { physx::PxRigidStatic* actor; RenderItem* item; };              
	struct Pill { physx::PxRigidStatic* actor; RenderItem* item; bool power; }; 
	struct Explosion { ParticleSystem* ps; float timeLeft; };                        

	// ======================= Constantes =======================
	// Escenario
	static constexpr float PERIMETER_TOP = 30.0f;     

	// Viento
	static constexpr float WIND_SPEED = 14.0f;    
	static constexpr float WIND_TURN_RATE = 0.7f;     

	// Vuelo: rafaga al superar los muros + gravedad extra
	static constexpr float GUST_SPEED = 16.0f;      
	static constexpr float GUST_RECOVERY = 1.5f;       
	static constexpr float EXTRA_GRAVITY = 40.0f;      

	// Muerte de Pac-Man y explosion
	static constexpr float DEATH_TIME = 1.8f;    
	static constexpr float EXPLOSION_TIME = 0.7f;   
	static constexpr float EXPLOSION_RADIUS = 40.0f;
	static constexpr float EXPLOSION_K = 40000.0f;
	static constexpr float EXPLOSION_TAU = 1.0f;   

	// ======================= Construccion del escenario =======================
	void ReadMap();
	void addRenderItem(physx::PxShape* shape, const Vector3& pos, const Colors& color);
	void addWall(physx::PxShape* shape, const physx::PxVec3& pos);
	void addPill(physx::PxShape* shape, const physx::PxVec3& pos, bool power);
	void addPerimeter(int cols, int rows);

	// ======================= Reglas del juego =======================
	void processEvents();                                      
	void updateFlight(Character* c, double dt, bool frozen);  

	// ======================= Viento =======================
	void createWindSystem();
	void setWindDirection(float dx, float dz);                 
	void updateWind(double dt);                               

	// ======================= Explosion =======================
	void spawnExplosion(const physx::PxVec3& pos);
	void updateExplosions(double dt);

	// ======================= Estado =======================
	// 
	//Escenario
	Map mapa{ BLOCK_SIZE * 2.0f };
	int mapCols = 0, mapRows = 0;
	physx::PxMaterial* mat = nullptr;                          
	GameEvents events;                                          
	std::deque<physx::PxTransform> m_transforms;                
	std::vector<RenderItem*> m_renderItems;
	std::vector<StaticBody> walls;
	std::vector<Pill*> pills;
	std::vector<JumpPlatform*> platforms;

	//Personajes
	PacMan* pacman = nullptr;
	std::vector<Ghost*> ghosts;
	physx::PxVec3 pacmanSpawn{ 0, 0, 0 };
	bool dying = false;                                         
	float dyingTime = 0.0f;

	//Partículas
	std::vector<ParticleSystem*> particleSystems;               
	std::vector<Explosion> explosions;

	//Viento
	WindGenerator* windGen = nullptr;                           
	VientoSR windSR{ Vector3(WIND_SPEED, 0.0f, 0.0f), 5000.0f };  
	float windAngle = 0.0f;                                     
	float windTarget = 0.0f;                                    
	float windTimer = 0.0f;
	float windNextChange = 8.0f;      

	// Constantes
	static constexpr float RAIN_HEIGHT = 45.0f;
	static constexpr float RAIN_PERIOD = 4.0f;    // s entre bloques (ahora son permanentes mientras viven)
	static constexpr float RAIN_HALF = 4.0f;    // semilado: 8 de lado; el pasillo mide 10 y Pac-Man 8
	static constexpr float RAIN_DENSITY = 60.0f;   // masa = 60 * 512 = 30720 (115 veces Pac-Man)
	static constexpr float RAIN_LIFE = 25.0f;   // s que bloquean el paso
	// Metodos
	void createRigidSystem();
	void updateBlocks();


	// Estado
	SistemaSolidoRigido* rigidSystem = nullptr;
};