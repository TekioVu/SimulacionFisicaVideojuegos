#pragma once
#include "Character.h"
#include <string>
#include <vector>

// La rejilla solo sirve para DECIDIR (por donde puede ir cada personaje).
// El movimiento y las colisiones los hace PhysX (Character::steer aplica fuerzas).
class Map
{
public:
    explicit Map(float cellSize) : paso(cellSize) {}

    void load(const std::vector<std::string>& lines) { grid = lines; }
    void addCharacter(Character* c) { characters.push_back(c); }
    void clearCharacters() { characters.clear(); }   // no los borra, son de la escena

    // Decide direcciones y aplica fuerzas. Llamar ANTES de gScene->simulate().
    void moveCharacters(double dt);

    struct Cell { int r, c; };
    Cell cellAt(const physx::PxVec3& p) const;
    physx::PxVec3 cellCenter(Cell cell) const;
    bool canPass(int r, int c) const;

private:
    void moveCharacter(double dt, Character* c);
    static bool centerReached(const physx::PxVec3& difference, const physx::PxVec3& dir);

    float paso;
    std::vector<std::string> grid;
    std::vector<Character*> characters;
};