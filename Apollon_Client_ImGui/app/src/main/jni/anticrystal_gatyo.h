#pragma once
// AntiCrystal: con un paquete de movimiento falso "mete" la mitad de abajo del
// jugador en el bloque de los pies, para que el cristal enemigo pegue menos.
// Portado por RE: el Y del PlayerAuthInputPacket pasa a ser el Y real del
// jugador menos Reduce, siempre o solo parado en el suelo (Only On Ground).
//
// Offsets del paquete (arm64, del write() que ya verifico GatoAuraX):
//   pitch 0x2C, yaw 0x30, x 0x34, y 0x38, z 0x3C, cabeza 0x40.

static const MsItem kAntiCrystalItems[] = {
	MsFloat("antiCrystalReduceY", &antiCrystalReduceY, 0.1f, 1.0f, "%.2f", "Reducir|Reduce", "Cuánto se baja el Y del paquete.|Amount to reduce."),
	MsBool("antiCrystalFeetOnly", &antiCrystalFeetOnly, "Solo en el suelo|Only On Ground", "Solo cambia los paquetes de movimiento parado en el suelo.|Only modify movement packets while standing on the ground."),
};

static void AntiCrystalOnAuthInput(void* packet) {
#if defined(__aarch64__)
	LocalPlayer* lp = localPlayer;
	if (!antiCrystal || panic || !packet || !lp) return;
	if (antiCrystalFeetOnly && !CpOnGround(lp, lp->getDimensionBlockSource())) return;
	const vec3_t* pos = lp->getPosition();
	if (!pos) return;
	*(float*)((char*)packet + 0x38) = pos->y - antiCrystalReduceY;
#else
	(void)packet;
#endif
}

MS_REGISTER(antiCrystal, kAntiCrystalItems);
