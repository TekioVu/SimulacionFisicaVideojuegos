#include "TorbellinoSR.h"

TorbellinoSR::TorbellinoSR(Vector3 centro, float intensidad)
{
	_centro = centro;
	_intensidad = intensidad;
}

void TorbellinoSR::updateForce(SolidoRigido* solido)
{
	PxRigidDynamic* d = solido->comprobarDinamico();
	if (!d) return;

	Vector3 v = d->getLinearVelocity();
	Vector3 pos = d->getGlobalPose().p;
	Vector3 force = Vector3(- (pos.z - _centro.z), 50 - (pos.y - _centro.y), (pos.x - _centro.x) ) * _intensidad;
	d->addForce(force);
}
