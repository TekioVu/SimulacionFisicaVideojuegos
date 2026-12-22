#include "VientoSR.h"

VientoSR::VientoSR(Vector3 vel, float k1, float k2)
{
	_vel = vel;
	_k1 = k1;
	_k2 = k2;
}

void VientoSR::updateForce(SolidoRigido* solido)
{
	updateForce(solido->comprobarDinamico());
}

void VientoSR::updateForce(PxRigidDynamic* d)
{
	if (!d) return;
	Vector3 dv = _vel - d->getLinearVelocity();           
	Vector3 f = dv * _k1 + dv * dv.magnitude() * _k2;
	d->addForce(f);
}