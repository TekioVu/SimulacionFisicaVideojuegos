#pragma once
#include "GeneradorFuerzaSR.h"

class MuelleSR : public GeneradorFuerzaSR {
public:
	MuelleSR(Vector3 centro = Vector3(0.0f, 0.0f, 0.0f), float restLength = 50.0f, float k = 1.0f);

	void updateForce(SolidoRigido* solido) override;
	void updateForce(PxRigidDynamic* d);

protected:
	Vector3 _centro;
	float _k;
	float _restLength;
};

