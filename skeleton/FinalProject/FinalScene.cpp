#include "FinalScene.h"

#include <algorithm>
#include <string>
#include <fstream>
#include <iostream>
#include "../Utils/ProbabilityDistributions.h"

extern physx::PxPhysics* gPhysics;
extern physx::PxScene* gScene;

void FinalScene::init()
{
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

    for (auto& renderItem : m_renderItems) {
        if (renderItem) {
            renderItem->release();
            renderItem = nullptr;
        }
    }
    m_renderItems.clear();
    m_transforms.clear();

    for (auto ps : particleSystems) delete ps;
    particleSystems.clear();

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

    mapa.clearCharacters();
    for (auto g : ghosts) delete g;
    ghosts.clear();
    delete pacman;
    pacman = nullptr;

    for (auto jp : platforms) delete jp;
    platforms.clear();
    events.platformActors.clear();
    events.onPlatform.clear();

    events.pacmanActor = nullptr;
    events.eatenPills.clear();
    events.pacmanCaught = false;

    if (mat) { mat->release(); mat = nullptr; }
}

void FinalScene::update(double dt)
{
    // 1) Procesar los eventos de la simulacion anterior (aqui es seguro tocar la escena)
    processEvents();

    // Plataformas de salto: el muelle solo actua si el cuerpo esta realmente sobre la placa
    for (auto& c : events.onPlatform) {
        auto* jp = static_cast<JumpPlatform*>(c.platform->userData);
        auto* d = c.body->is<physx::PxRigidDynamic>();
        if (!jp || !d) continue;
        if (!jp->covers(d->getGlobalPose().p, 4.0f)) continue;   // par obsoleto: ignorar
        jp->apply(d);
    }

    if (dying) {
        dyingTime += (float)dt;
        if (dyingTime >= DEATH_TIME) {
            dying = false;
            if (pacman) pacman->setCameraFrozen(false);   // la camara vuela hasta el punto de inicio
        }
    }

    if (pacman) {
        physx::PxRigidDynamic* b = pacman->getBody();
        physx::PxVec3 p = pacman->getPosition();
        physx::PxVec3 v = b->getLinearVelocity();
        const float clearY = BLOCK_SIZE + 4.0f;

        if (!gustActive) {
            if (gustArmed && p.y > clearY && v.y > 0.0f) {
                Vector3 w = windSR.getVelocidad();
                physx::PxVec3 dir(w.x, 0.0f, w.z);
                if (dir.magnitude() > 1e-4f) {
                    dir.normalize();
                    v.x = dir.x * GUST_SPEED;
                    v.z = dir.z * GUST_SPEED;
                    b->setLinearVelocity(v);
                    gustActive = true;
                    gustArmed = false;
                    gustTime = 0.0f;
                }
            }
            if (p.y < BLOCK_SIZE) gustArmed = true;
        }
        else {
            gustTime += (float)dt;
            if (gustTime > 0.4f && std::fabs(v.y) < 0.2f) gustActive = false;   // ha aterrizado
        }
        // Gravedad extra por encima de los muros, pero solo una vez pasado el punto mas alto del salto:
        // si actuara tambien al subir, recortaria el salto y no llegaria a superar los muros.
        if (p.y > BLOCK_SIZE && v.y < 0.5f)
            b->addForce(physx::PxVec3(0.0f, -EXTRA_GRAVITY, 0.0f), physx::PxForceMode::eACCELERATION);
        // Control: 0 durante la rafaga y, al aterrizar, vuelve poco a poco (curva suave)
        if (gustActive) gustBlend = 0.0f;
        else gustBlend = (std::min)(1.0f, gustBlend + (float)dt / GUST_RECOVERY);
        pacman->setControl(dying ? 0.0f : gustBlend * gustBlend);
    }

    // 2) Decidir direcciones y aplicar fuerzas; main.cpp llama despues a gScene->simulate()
    updateExplosions(dt);
    for (auto ps : particleSystems) ps->update(dt);

    mapa.moveCharacters(dt);
    updateWind(dt);
}

void FinalScene::processEvents()
{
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

    if (events.pacmanCaught) {
        events.pacmanCaught = false;
        if (pacman && !dying) {                       // si ya esta muriendo, se ignora
            gustActive = false;
            gustArmed = true;
            gustBlend = 1.0f;

            spawnExplosion(pacman->getPosition());
            pacman->setCameraFrozen(true);            // la camara se queda mirando la explosion
            pacman->stop();
            pacman->setPosition(pacmanSpawn);
            dying = true;
            dyingTime = 0.0f;
        }
    }
}

void FinalScene::keyPress(unsigned char key, const physx::PxTransform& camera) {
    if (pacman != nullptr) {
        pacman->keyPress(key, camera);
    }
}

void FinalScene::addRenderItem(physx::PxShape* shape, const Vector3& pos, const Colors& color)
{
    // OJO: m_transforms debe ser std::deque (no std::vector): RenderItem guarda un puntero
    // a cada elemento y un vector lo invalida al reasignar memoria.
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

void FinalScene::ReadMap() {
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

    // Formas compartidas por todos los muros / pastillas.
    // (Si tu CreateShape crea formas exclusivas, crea una por actor.)
    physx::PxShape* block = CreateShape(physx::PxBoxGeometry(BLOCK_SIZE, BLOCK_SIZE, BLOCK_SIZE), mat);

    // Pastillas: trigger. Primero se quita de la simulacion y luego se marca como trigger.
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

    physx::PxShape* suelo = CreateShape(physx::PxBoxGeometry(cols * BLOCK_SIZE, 2.0f, fils * BLOCK_SIZE), mat);
    addWall(suelo, physx::PxVec3((cols - 1) * BLOCK_SIZE, -BLOCK_SIZE - 1.9f, (fils - 1) * BLOCK_SIZE));

    createWindSystem();
}

void FinalScene::createWindSystem()
{
    const float cell = BLOCK_SIZE * 2.0f;
    const float sizeX = (mapCols - 1) * cell;
    const float sizeZ = (mapRows - 1) * cell;

    const float life = 2.5f;
    const float margin = WIND_SPEED * life * 0.6f;   // margen en TODOS los lados: vale para cualquier direccion

    ParticleModel windModel;
    windModel.pos = Vector3D{ sizeX * 0.5f, 2.0f, sizeZ * 0.5f };
    windModel.vel = Vector3D{ 0.0f, 0.0f, 0.0f };   // las acelera el generador
    windModel.acc = Vector3D{ 0.0f, 0.0f, 0.0f };
    windModel.damping = 1.0f;
    windModel.radius = 0.25f;
    windModel.lifeTime = life;
    windModel.color = Vector3D{ 0.8f, 0.9f, 1.0f };
    windModel.opacity = 0.5f;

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

    // Direccion inicial: +X
    windGen = new WindGenerator(Vector3D{ WIND_SPEED, 0.0f, 0.0f }, 2.0f);

    std::vector<ForceGenerator*> forces;
    forces.push_back(windGen);
    particleSystems.push_back(new ParticleSystem(windModel, windInfo, forces));

    windAngle = windTarget = (float)UniformDistribution(0.0, 6.2831853);
    windTimer = 0.0f;
    setWindDirection(std::cos(windAngle), std::sin(windAngle));
}

void FinalScene::setWindDirection(float dx, float dz)
{
    float len = std::sqrt(dx * dx + dz * dz);
    if (!windGen || len < 1e-6f) return;
    Vector3D v{ dx / len * WIND_SPEED, 0.0f, dz / len * WIND_SPEED };
    windGen->setWindSpeed(v);                                          // indicador (particulas)
    windSR.setVelocidad(Vector3(v.x, 0.0f, v.z));                      // viento real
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
    float diff = std::remainder(windTarget - windAngle, TWO_PI);   // en [-pi, pi]
    float maxStep = WIND_TURN_RATE * (float)dt;
    windAngle += std::clamp(diff, -maxStep, maxStep);

    setWindDirection(std::cos(windAngle), std::sin(windAngle));
}

void FinalScene::spawnExplosion(const physx::PxVec3& p)
{
    Vector3D c{ p.x, p.y, p.z };

    ParticleModel m;
    m.pos = c;
    m.vel = Vector3D{ 0.0f, 0.0f, 0.0f };
    m.acc = Vector3D{ 0.0f, 0.0f, 0.0f };
    m.damping = 0.98f;
    m.radius = 0.6f;
    m.lifeTime = 0.9f;
    m.color = Vector3D{ 1.0f, 0.85f, 0.1f };   // amarillo
    m.opacity = 0.9f;

    ParticleGeneratorInfo info;
    info.pos = VectorSpec(UNIFORM);
    info.pos.variability = { 1.5, 1.5, 1.5 };     // nube pequena y esferica alrededor de Pac-Man
    info.vel = VectorSpec(NORMAL);
    info.vel.variability = { 2.0, 2.0, 2.0 };     // gaussiana isotropa: sin direccion preferente
    info.acc = VectorSpec(UNIFORM);
    info.acc.variability = { 0.0, 0.0, 0.0 };
    info.color = VectorSpec(UNIFORM);
    info.color.variability = { 0.0, 0.15, 0.0 };  // de amarillo a naranja
    info.damping = ScalarSpec(UNIFORM);
    info.damping.variability = { 0.01 };
    info.radius = ScalarSpec(UNIFORM);
    info.radius.variability = { 0.3 };
    info.lifeTime = ScalarSpec(UNIFORM);
    info.lifeTime.variability = { 0.3 };
    info.oppacity = ScalarSpec(UNIFORM);
    info.oppacity.variability = { 0.1f };

    std::vector<ForceGenerator*> forces;
    forces.push_back(new ExplosionGenerator(c, EXPLOSION_RADIUS, EXPLOSION_K, 0.4f));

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