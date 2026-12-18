#include "FinalScene.h"

#include <algorithm>
#include <string>
#include <fstream>
#include <iostream>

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

    // 2) Decidir direcciones y aplicar fuerzas; main.cpp llama despues a gScene->simulate()
    for (auto ps : particleSystems) ps->update(dt);
    mapa.moveCharacters(dt);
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
        if (pacman) {                             // por ahora: vuelve al punto de inicio
            pacman->stop();
            pacman->setPosition(pacmanSpawn);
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
}