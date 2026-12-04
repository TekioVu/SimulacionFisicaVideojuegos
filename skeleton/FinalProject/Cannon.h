#pragma once
#include "Ghost.h"

class Cannon
{
public:
	Cannon(Vector3 _pos, float cd) : pos(_pos), cooldown(cd)
	{
	}

	void update(float dt){}

private:
	Ghost* Shoot() {
		
	}
	
	Vector3 pos;
	float cooldown;
};

