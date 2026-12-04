#include "Map.h"
#include <cmath>

using physx::PxVec3;

Map::Cell Map::cellAt(const PxVec3& p) const
{
    return { (int)std::lround(p.z / paso), (int)std::lround(p.x / paso) };
}

PxVec3 Map::cellCenter(Cell cell) const
{
    return PxVec3(cell.c * paso, 0.0f, cell.r * paso);
}

bool Map::canPass(int r, int c) const
{
    if (r < 0 || r >= (int)grid.size()) return false;
    if (c < 0 || c >= (int)grid[r].size()) return false;
    char ch = grid[r][c];
    return ch != 'x' && ch != 'n';   // 'n' = casa de fantasmas, ver nota
}

bool Map::centerReached(const PxVec3& difference, const PxVec3& dir)
{
    if (dir.isZero()) return false;
    return difference.dot(dir) >= 0;
}

void Map::moveCharacters(double dt)
{
    for (auto c : characters) {
        moveCharacter(dt, c);
        c->update(dt);
    }
}

void Map::moveCharacter(double dt, Character* c)
{
    if (!c) return;

    PxVec3 pos = c->getPosition();
    PxVec3 dir = c->getGridOrientation();
    Cell cell = cellAt(pos);
    PxVec3 center = cellCenter(cell);

    c->calcNewDir(cell.r, cell.c,
        canPass(cell.r - 1, cell.c), canPass(cell.r + 1, cell.c),
        canPass(cell.r, cell.c - 1), canPass(cell.r, cell.c + 1));

    if (c->isDirectionModified()) {
        PxVec3 nd = c->getNextDirVector();
        bool newDirFree = canPass(cell.r + (int)nd.z, cell.c + (int)nd.x);

        if (c->is180Turn()) {
            // Media vuelta: siempre posible, se vuelve por donde se vino
            c->rotateToNewDirection();
        }
        else if (newDirFree) {
            // Parado: gira ya. Giro de 90º: solo cuando ya ha pasado el centro de la celda.
            // No se teletransporta: la fuerza de centrado de steer() lo alinea con el nuevo pasillo.
            if (c->getActualDir() == Character::NONE || centerReached(pos - center, dir))
                c->rotateToNewDirection();
        }
        // Si no se puede girar todavia, sigue con la direccion actual (el muro lo para PhysX)
    }

    c->steer(center);
}