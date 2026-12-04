#include "VientoSR.h"

VientoSR::VientoSR(Vector3 vel)
{
	_vel = vel;
}

void VientoSR::updateForce(SolidoRigido* solido)
{
	/*PxRigidDynamic* d = solido->comprobarDinamico();
	if (!d) return;

	Vector3 v = d->getLinearVelocity();
	Vector3 force = ((_vel - v) * k1 + (_vel - v) * (_vel - v).magnitude() * k2);
	d->addForce(force);*/
}
