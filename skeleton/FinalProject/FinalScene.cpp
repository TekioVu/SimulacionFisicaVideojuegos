#include "FinalScene.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include "../Utils/ProbabilityDistributions.h"

extern physx::PxPhysics* gPhysics;
extern physx::PxScene* gScene;

#pragma region Ciclo de vida de la escena

void FinalScene::init()
{
    _mt.seed(std::random_device{}());   // semilla distinta en cada ejecucion

    // Material sin friccion ni rebote: los personajes resbalan por los muros
    mat = gPhysics->createMaterial(0.0f, 0.0f, 0.0f);
    mat->setRestitutionCombineMode(physx::PxCombineMode::eMIN);
    mat->setFrictionCombineMode(physx::PxCombineMode::eMIN);

    gScene->setSimulationEventCallback(&events);
    ReadMap();
}

void FinalScene::cleanup()
{
    gScene->setSimulationEventCallback(nullptr);

    // Dibujos sueltos
    for (auto& renderItem : m_renderItems) {
        if (renderItem) {
            renderItem->release();
            renderItem = nullptr;
        }
    }
    m_renderItems.clear();
    m_transforms.clear();

    // Particulas (tambien las explosiones y el viento)
    for (auto ps : particleSystems) delete ps;
    particleSystems.clear();
    explosions.clear();
    windGen = nullptr;
    delete rigidSystem; rigidSystem = nullptr;
    // Sólidos del escenario
    for (auto p : pills) {
        p->item->release();
        p->actor->release();
        delete p;
    }
    pills.clear();

    for (auto& w : walls) {
        w.item->release();
        w.actor->release();
    }
    walls.clear();

    for (auto jp : platforms) delete jp;
    platforms.clear();

    // Personajes
    mapa.clearCharacters();
    for (auto g : ghosts) delete g;
    ghosts.clear();
    delete pacman;
    pacman = nullptr;
    dying = false;

    // Eventos
    events.platformActors.clear();
    events.onPlatform.clear();
    events.pacmanActor = nullptr;
    events.eatenPills.clear();
    events.pacmanCaught = false;

    if (mat) { mat->release(); mat = nullptr; }
}

void FinalScene::update(double dt)
{
    // 1) Eventos de la simulacion anterior (aqui es seguro tocar la escena)
    processEvents();

    // 2) Plataformas de salto
    for (auto& c : events.onPlatform) {
        auto* jp = static_cast<JumpPlatform*>(c.platform->userData);
        auto* d = c.body->is<physx::PxRigidDynamic>();
        if (!jp || !d) continue;
        if (!d->userData) continue;                               // <- solo personajes, no las cajas del sistema
        if (!jp->covers(d->getGlobalPose().p, 4.0f)) continue;   // par obsoleto: ignorar
        jp->apply(d);
    }

    // 3) Muerte de Pac-Ma
    if (dying) {
        dyingTime += (float)dt;
        if (dyingTime >= DEATH_TIME) {
            dying = false;
            if (pacman) pacman->setCameraFrozen(false);
        }
    }

    // 4) Vuelo
    updateFlight(pacman, dt, dying);
    for (auto g : ghosts) updateFlight(g, dt, false);

    // 5) Particulas y viento
    updateExplosions(dt);
    for (auto ps : particleSystems) ps->update(dt);
    updateWind(dt);

    // 6) Sistema solidos rigidos
    if(rigidSystem)
        rigidSystem->update(dt);

    // 7) Direcciones y fuerzas de movimiento
    mapa.moveCharacters(dt);
}

void FinalScene::keyPress(unsigned char key, const physx::PxTransform& camera)
{
    if (pacman != nullptr) {
        pacman->keyPress(key, camera);
    }
}

#pragma endregion

#pragma region Construccion del escenario

void FinalScene::ReadMap()
{
    std::string mapFilePath = std::string("map.txt");
    std::ifstream mapFile(mapFilePath);

    if (!mapFile.is_open()) {
        std::cerr << "No se pudo abrir el archivo" << std::endl;
        return;
    }

    int cols, fils;
    mapFile >> cols >> fils;
    mapCols = cols;
    mapRows = fils;
    std::vector<std::string> lineas(fils, std::string(cols, ' '));

    // Formas compartidas por todos los muros / pastillas
    physx::PxShape* block = CreateShape(physx::PxBoxGeometry(BLOCK_SIZE, BLOCK_SIZE, BLOCK_SIZE), mat);

    // Pastillas: triggers (primero se quitan de la simulacion y luego se marcan como trigger)
    physx::PxShape* pillShape = CreateShape(physx::PxSphereGeometry(PILL_RADIUS), mat);
    pillShape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, false);
    pillShape->setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, true);

    physx::PxShape* powerShape = CreateShape(physx::PxSphereGeometry(POWER_RADIUS), mat);
    powerShape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, false);
    powerShape->setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, true);

    for (int i = 0; i < fils; i++)
        for (int j = 0; j < cols; j++)
        {
            char c = ' ';
            mapFile >> c;
            lineas[i][j] = c;
            physx::PxVec3 pos(j * BLOCK_SIZE * 2, 0.0f, i * BLOCK_SIZE * 2);
            physx::PxVec3 pillsPos(j * BLOCK_SIZE * 2, -2.0f, i * BLOCK_SIZE * 2);

            switch (c)
            {
            case 'x':
                addWall(block, pos);
                break;
            case 'o':
                addPill(pillShape, pillsPos, false);
                break;
            case 'O':
                addPill(powerShape, pillsPos, true);
                break;
            case 'P':
                pacmanSpawn = pos;
                pacman = new PacMan(gPhysics, gScene, mat, pos);
                events.pacmanActor = pacman->getBody();
                mapa.addCharacter(pacman);
                break;
            case 'g': {
                Ghost* g = new Ghost(gPhysics, gScene, mat, pos, Vector4(1, 0, 0, 1));
                ghosts.push_back(g);
                mapa.addCharacter(g);
                break;
            }
            case 'J': {
                float floorY = -BLOCK_SIZE + 0.1f;   // cara superior del suelo
                JumpPlatform* jp = new JumpPlatform(gPhysics, gScene, mat,
                    physx::PxVec3(pos.x, floorY, pos.z), Vector4(1.0f, 0.5f, 0.0f, 1.0f));
                platforms.push_back(jp);
                events.platformActors.insert(jp->getActor());   // para que GameEvents lo reconozca
                break;
            }
            }
        }

    mapa.load(lineas);

    // Los actores ya tienen su referencia a las formas; soltamos la del creador
    block->release();
    pillShape->release();
    powerShape->release();

    // Suelo y muros exteriores
    physx::PxShape* suelo = CreateShape(physx::PxBoxGeometry(cols * BLOCK_SIZE, 2.0f, fils * BLOCK_SIZE), mat);
    addWall(suelo, physx::PxVec3((cols - 1) * BLOCK_SIZE, -BLOCK_SIZE - 1.9f, (fils - 1) * BLOCK_SIZE));
    addPerimeter(cols, fils);

    createWindSystem();
    createRigidSystem();
}

void FinalScene::addRenderItem(physx::PxShape* shape, const Vector3& pos, const Colors& color)
{
    // m_transforms es un deque: RenderItem guarda punteros a sus elementos
    m_transforms.push_back(physx::PxTransform(physx::PxVec3(pos.x, pos.y, pos.z)));
    m_renderItems.push_back(new RenderItem(shape, &m_transforms.back(), Color(color)));
}

void FinalScene::addWall(physx::PxShape* shape, const physx::PxVec3& pos)
{
    physx::PxRigidStatic* actor = gPhysics->createRigidStatic(physx::PxTransform(pos));
    actor->attachShape(*shape);
    gScene->addActor(*actor);
    walls.push_back({ actor, new RenderItem(shape, actor, Color(BLUE)) });
}

void FinalScene::addPill(physx::PxShape* shape, const physx::PxVec3& pos, bool power)
{
    physx::PxRigidStatic* actor = gPhysics->createRigidStatic(physx::PxTransform(pos));
    actor->attachShape(*shape);
    gScene->addActor(*actor);

    Pill* p = new Pill{ actor, new RenderItem(shape, actor, Vector4(1, 1, 0, 1)), power };
    actor->userData = p;                          // para identificarla en onTrigger
    pills.push_back(p);
}

void FinalScene::addPerimeter(int cols, int rows)
{
    const float T = 2.5f;                         // semigrosor de los muros exteriores

    // Extension del laberinto (la celda (i,j) esta centrada en (j*2B, i*2B) y mide 2B)
    const float minX = -BLOCK_SIZE;
    const float maxX = (2.0f * cols - 1.0f) * BLOCK_SIZE;
    const float minZ = -BLOCK_SIZE;
    const float maxZ = (2.0f * rows - 1.0f) * BLOCK_SIZE;
    const float W = maxX - minX, D = maxZ - minZ;
    const float cx = (minX + maxX) * 0.5f, cz = (minZ + maxZ) * 0.5f;

    // Desde el fondo del suelo (-BLOCK_SIZE) hasta PERIMETER_TOP
    const float halfH = (PERIMETER_TOP + BLOCK_SIZE) * 0.5f;
    const float cy = (PERIMETER_TOP - BLOCK_SIZE) * 0.5f;

    struct Side { physx::PxVec3 half, pos; };
    const Side sides[4] = {
        { { W * 0.5f + 2 * T, halfH, T },{ cx, cy, minZ - T } },   // norte (cierra tambien las esquinas)
        { { W * 0.5f + 2 * T, halfH, T },{ cx, cy, maxZ + T } },   // sur
        { { T, halfH, D * 0.5f },{ minX - T, cy, cz } },           // oeste
        { { T, halfH, D * 0.5f },{ maxX + T, cy, cz } },           // este
    };

    for (const Side& s : sides) {
        physx::PxShape* shape = CreateShape(physx::PxBoxGeometry(s.half), mat);
        addWall(shape, s.pos);
        shape->release();                          // el actor ya tiene su referencia
    }
}

#pragma endregion

#pragma region Reglas del juego

void FinalScene::processEvents()
{
    // Pastillas comidas
    for (auto actor : events.eatenPills) {
        Pill* p = static_cast<Pill*>(actor->userData);
        auto it = std::find(pills.begin(), pills.end(), p);
        if (it == pills.end()) continue;          // duplicado: ya comida

        // if (p->power) { ... aqui activarias el modo "fantasmas asustados" ... }
        p->item->release();
        p->actor->release();                      // lo saca de la escena
        delete p;
        pills.erase(it);
    }
    events.eatenPills.clear();

    // Pac-Man atrapado: explosion, camara congelada y reaparicion
    if (events.pacmanCaught) {
        events.pacmanCaught = false;
        if (pacman && !dying) {                   // si ya esta muriendo, se ignora
            pacman->resetFlight();

            spawnExplosion(pacman->getPosition());
            pacman->setCameraFrozen(true);        // la camara se queda mirando la explosion
            pacman->stop();
            pacman->setPosition(pacmanSpawn);
            dying = true;
            dyingTime = 0.0f;
        }
    }
}

// Rafaga al superar los muros + gravedad extra por encima de ellos. Vale para cualquier personaje.
void FinalScene::updateFlight(Character* c, double dt, bool frozen)
{
    if (!c) return;
    auto& f = c->flight;
    physx::PxRigidDynamic* b = c->getBody();
    physx::PxVec3 p = c->getPosition();
    physx::PxVec3 v = b->getLinearVelocity();
    const float clearY = BLOCK_SIZE + c->getRadius();   // centro por encima de las tapas de los muros

    if (!f.active) {
        // Rafaga: una sola vez por salto, al subir por encima de los muros
        if (f.armed && p.y > clearY && v.y > 0.0f) {
            Vector3 w = windSR.getVelocidad();
            physx::PxVec3 dir(w.x, 0.0f, w.z);
            if (dir.magnitude() > 1e-4f) {
                dir.normalize();
                v.x = dir.x * GUST_SPEED;
                v.z = dir.z * GUST_SPEED;
                b->setLinearVelocity(v);
                f.active = true;
                f.armed = false;
                f.time = 0.0f;
            }
        }
        if (p.y < BLOCK_SIZE) f.armed = true;     // vuelve a estar listo en los pasillos
    }
    else {
        f.time += (float)dt;
        if (f.time > 0.4f && std::fabs(v.y) < 0.2f) f.active = false;   // ha aterrizado
    }

    // Gravedad extra una vez pasado el punto mas alto del salto
    if (p.y > BLOCK_SIZE && v.y < 0.5f)
        b->addForce(physx::PxVec3(0.0f, -EXTRA_GRAVITY, 0.0f), physx::PxForceMode::eACCELERATION);

    // Control: 0 durante la rafaga y, al aterrizar, vuelve poco a poco (curva suave)
    if (f.active) f.blend = 0.0f;
    else f.blend = (std::min)(1.0f, f.blend + (float)dt / GUST_RECOVERY);
    c->setControl(frozen ? 0.0f : f.blend * f.blend);
}

#pragma endregion

#pragma region Viento

void FinalScene::createWindSystem()
{
    const float cell = BLOCK_SIZE * 2.0f;
    const float sizeX = (mapCols - 1) * cell;
    const float sizeZ = (mapRows - 1) * cell;

    const float life = 2.5f;
    const float margin = WIND_SPEED * life * 0.6f;   // margen en todos los lados: vale para cualquier direccion

    ParticleModel windModel;
    windModel.pos = Vector3D{ sizeX * 0.5f, 2.0f, sizeZ * 0.5f };
    windModel.vel = Vector3D{ 0.0f, 0.0f, 0.0f };    // las acelera el generador
    windModel.acc = Vector3D{ 0.0f, 0.0f, 0.0f };
    windModel.damping = 1.0f;
    windModel.radius = 0.25f;
    windModel.lifeTime = life;
    windModel.color = Vector3D{ 0.8f, 0.9f, 1.0f };
    windModel.opacity = 0.5f;
    windModel.mass = 0.5f;

    ParticleGeneratorInfo windInfo;
    windInfo.pos = VectorSpec(UNIFORM);
    windInfo.pos.variability = { sizeX * 0.5 + margin, 7.0, sizeZ * 0.5 + margin };
    windInfo.vel = VectorSpec(NORMAL);
    windInfo.vel.variability = { 0.5, 0.1, 0.5 };
    windInfo.acc = VectorSpec(UNIFORM);
    windInfo.acc.variability = { 0.0, 0.0, 0.0 };
    windInfo.color = VectorSpec(UNIFORM);
    windInfo.color.variability = { 0.05, 0.05, 0.0 };
    windInfo.damping = ScalarSpec(UNIFORM);
    windInfo.damping.variability = { 0.0 };
    windInfo.radius = ScalarSpec(UNIFORM);
    windInfo.radius.variability = { 0.1 };
    windInfo.lifeTime = ScalarSpec(UNIFORM);
    windInfo.lifeTime.variability = { 2 };
    windInfo.oppacity = ScalarSpec(UNIFORM);
    windInfo.oppacity.variability = { 0.2f };

    windGen = new WindGenerator(Vector3D{ WIND_SPEED, 0.0f, 0.0f }, 2.0f);

    std::vector<ForceGenerator*> forces;
    forces.push_back(windGen);
    particleSystems.push_back(new ParticleSystem(windModel, windInfo, forces));

    // Direccion inicial aleatoria
    windAngle = windTarget = (float)UniformDistribution(0.0, 6.2831853);
    windTimer = 0.0f;
    setWindDirection(std::cos(windAngle), std::sin(windAngle));
}

void FinalScene::setWindDirection(float dx, float dz)
{
    float len = std::sqrt(dx * dx + dz * dz);
    if (!windGen || len < 1e-6f) return;
    Vector3D v{ dx / len * WIND_SPEED, 0.0f, dz / len * WIND_SPEED };
    windGen->setWindSpeed(v);                                   // indicador (particulas)
    windSR.setVelocidad(Vector3(v.x, 0.0f, v.z));               // viento real (rafaga)
    if (rigidSystem) rigidSystem->activarViento(true, Vector3(v.x, 0.0f, v.z));
}

void FinalScene::updateWind(double dt)
{
    if (!windGen) return;
    const float TWO_PI = 6.2831853f;

    // De vez en cuando, nuevo objetivo aleatorio
    windTimer += (float)dt;
    if (windTimer >= windNextChange) {
        windTimer = 0.0f;
        windTarget = (float)UniformDistribution(0.0, TWO_PI);
        windNextChange = (float)UniformDistribution(6.0, 12.0);   // entre 6 y 12 s
    }

    // Girar hacia el objetivo por el camino mas corto, a velocidad limitada
    float diff = std::remainder(windTarget - windAngle, TWO_PI);  // en [-pi, pi]
    float maxStep = WIND_TURN_RATE * (float)dt;
    windAngle += std::clamp(diff, -maxStep, maxStep);

    setWindDirection(std::cos(windAngle), std::sin(windAngle));
}

#pragma endregion

#pragma region Explosion

void FinalScene::spawnExplosion(const physx::PxVec3& p)
{
    Vector3D c{ p.x, p.y, p.z };

    ParticleModel m;
    m.pos = c;
    m.vel = Vector3D{ 0.0f, 0.0f, 0.0f };
    m.acc = Vector3D{ 0.0f, 0.0f, 0.0f };
    m.damping = 0.995f;                           // pierden poca velocidad: salen lejos
    m.radius = 1.4f;
    m.lifeTime = 0.7f;
    m.color = Vector3D{ 1.0f, 0.85f, 0.1f };      // amarillo
    m.opacity = 1.0f;
    m.mass = 2.0f;

    ParticleGeneratorInfo info;
    info.pos = VectorSpec(NORMAL);
    info.pos.variability = { 3.0, 3.0, 3.0 };     // nube esferica alrededor de Pac-Man
    info.vel = VectorSpec(NORMAL);
    info.vel.variability = { 8.0, 8.0, 8.0 };     // gaussiana isotropa: sin direccion preferente
    info.acc = VectorSpec(UNIFORM);
    info.acc.variability = { 0.0, 0.0, 0.0 };
    info.color = VectorSpec(UNIFORM);
    info.color.variability = { 0.0, 0.15, 0.0 };  // de amarillo a naranja
    info.damping = ScalarSpec(UNIFORM);
    info.damping.variability = { 0.004 };
    info.radius = ScalarSpec(UNIFORM);
    info.radius.variability = { 0.7 };
    info.lifeTime = ScalarSpec(UNIFORM);
    info.lifeTime.variability = { 0.1 };
    info.oppacity = ScalarSpec(UNIFORM);
    info.oppacity.variability = { 0.0f };

    std::vector<ForceGenerator*> forces;
    forces.push_back(new ExplosionGenerator(c, EXPLOSION_RADIUS, EXPLOSION_K, EXPLOSION_TAU));

    ParticleSystem* ps = new ParticleSystem(m, info, forces);
    particleSystems.push_back(ps);
    explosions.push_back({ ps, EXPLOSION_TIME });
}

void FinalScene::updateExplosions(double dt)
{
    for (auto it = explosions.begin(); it != explosions.end();) {
        it->timeLeft -= (float)dt;
        if (it->timeLeft <= 0.0f) {
            particleSystems.erase(std::remove(particleSystems.begin(), particleSystems.end(), it->ps),
                particleSystems.end());
            delete it->ps;
            it = explosions.erase(it);
        }
        else ++it;
    }
}

#pragma endregion

#pragma region Sistema de solidos rigidos

// Lluvia de cajas sobre el laberinto: el sistema las genera, les aplica fuerzas y las elimina al morir
void FinalScene::createRigidSystem()
{
    const float cell = BLOCK_SIZE * 2.0f;
    const float sizeX = (mapCols - 1) * cell;
    const float sizeZ = (mapRows - 1) * cell;

    rigidSystem = new SistemaSolidoRigido(gPhysics, gScene);
    rigidSystem->setOrigen(Vector3(sizeX * 0.5f, RAIN_HEIGHT, sizeZ * 0.5f));
    rigidSystem->setDispersion(Vector3(sizeX * 0.5f, 0.0f, sizeZ * 0.5f));   
    rigidSystem->setFrecuencia(RAIN_PERIOD);
    rigidSystem->setDensidad(RAIN_DENSITY);

    rigidSystem->activarGravedad(true);
    rigidSystem->activarViento(true, windSR.getVelocidad());
    rigidSystem->activarGeneracion(true);
    rigidSystem->setTamano(Vector3(RAIN_HALF, RAIN_HALF, RAIN_HALF));
    rigidSystem->setVida(RAIN_LIFE);
}

void FinalScene::updateBlocks()
{
    if (!rigidSystem) return;
    using physx::PxRigidDynamicLockFlag;

    for (auto s : rigidSystem->getSolidos()) {
        physx::PxRigidDynamic* d = s->comprobarDinamico();
        if (!d) continue;
        const auto flags = d->getRigidDynamicLockFlags();
        if (flags.isSet(PxRigidDynamicLockFlag::eLOCK_LINEAR_X)) continue;   // ya fijado

        const physx::PxVec3 p = d->getGlobalPose().p;
        const physx::PxVec3 v = d->getLinearVelocity();

        // Aterrizado (en el suelo o sobre un muro) y casi parado: se bloquea en los 6 ejes
        if (p.y < BLOCK_SIZE + RAIN_HALF + 1.0f && v.magnitude() < 0.4f) {
            d->setRigidDynamicLockFlags(
                PxRigidDynamicLockFlag::eLOCK_LINEAR_X | PxRigidDynamicLockFlag::eLOCK_LINEAR_Y |
                PxRigidDynamicLockFlag::eLOCK_LINEAR_Z | PxRigidDynamicLockFlag::eLOCK_ANGULAR_X |
                PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y | PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z);
            continue;
        }

        // Cayendo sobre Pac-Man: lo aplasta (reutiliza la muerte normal)
        if (pacman && !dying && v.y < -2.0f) {
            const physx::PxVec3 q = p - pacman->getPosition();
            const float r = RAIN_HALF + pacman->getRadius();
            if (std::fabs(q.x) < r && std::fabs(q.z) < r && std::fabs(q.y) < r)
                events.pacmanCaught = true;
        }
    }
}

#pragma endregion