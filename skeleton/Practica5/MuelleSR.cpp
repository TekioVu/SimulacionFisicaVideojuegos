#include "MuelleSR.h"

MuelleSR::MuelleSR(Vector3 centro, float restLength, float k)
{
	_centro = centro;
	_k = k;
	_restLength = restLength;
}

void MuelleSR::updateForce(SolidoRigido* solido)
{
	updateForce(solido->comprobarDinamico());
}

void MuelleSR::updateForce(PxRigidDynamic* d)
{
	if (!d) return;

	Vector3 ds = _centro - d->getGlobalPose().p;
	float length = ds.magnitude();

	Vector3 force;
	if (length < 1e-6f) force = { 0.0f, 0.0f, 0.0f };
	else {
		Vector3 dir = ds * (1.0f / length);
		force = dir * ((length - _restLength) * _k);
	}

	d->addForce(force);
}
