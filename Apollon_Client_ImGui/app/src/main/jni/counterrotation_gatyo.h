#pragma once
// CounterRotation (portado de GatoClient, Combat/CounterRotation.cpp): sigue
// al rival mas cercano, mide hacia donde se mueve y gira tu yaw en contra de
// ese movimiento, como mucho Counter Strength * 15 grados por tick. Con Show
// Debug escribe cada segundo la posicion, la velocidad y la direccion del
// rival en el log ("Gatyo", etiqueta counterrot), igual que el
// Logs_CounterRotation.txt del original.
//
// El rival sale de los mismos objetivos que la suite de cristales
// (AcCollectTargets: amigos, bots, antibot y el jugador falso incluido).
// GatoClient escribe la rotacion en Actor::setRot; aca se calcula en el
// NormalTick y se aplica en el hook Intersects, junto a la de GatoAuraX.

float crTrackRange = 8.0f;
float crStrength = 1.0f;
bool crApplyRot = true;
bool crShowDebug = true;

static const MsItem kCounterRotationItems[] = {
	MsFloat("crTrackRange", &crTrackRange, 2.0f, 60.0f, "%.1f", "Distancia de rastreo|Track range", "Distancia máxima para rastrear al rival.|Maximum distance to track the rival."),
	MsFloat("crStrength", &crStrength, 0.0f, 2.0f, "%.2f", "Fuerza|Counter strength", "Fuerza de la rotación en contra (0 = solo mirar).|Strength of the counter rotation (0 = only watch)."),
	MsBool("crApplyRot", &crApplyRot, "Aplicar rotación|Apply rotation", "Gira tu cámara en contra del movimiento del rival.|Turns your camera against the rival's movement."),
	MsBool("crShowDebug", &crShowDebug, "Registro de depuración|Show debug", "Escribe los movimientos del rival en el log cada segundo.|Writes the rival's movement to the log every second."),
};

#if defined(__aarch64__)
struct CrTrack {
	uint64_t rid = 0;
	GaxV3 lastPos{0, 0, 0};
	GaxV3 moveDir{0, 0, 0};
	int lastTick = 0;
	int consecutiveTicks = 0;
};
static std::vector<CrTrack> g_crRivals;
static int g_crTick = 0;
static bool g_crApply = false;   // hay un yaw en contra para este tick
static float g_crYaw = 0.0f;

static float CrWrap180(float a) {
	a = fmodf(a + 180.0f, 360.0f);
	if (a < 0.0f) a += 360.0f;
	return a - 180.0f;
}

// El rival mas cercano dentro de Track Range.
static bool CrClosestRival(LocalPlayer* lp, Level* level, AcEntity& out) {
	std::vector<AcEntity> targets = AcCollectTargets(lp, level, crTrackRange, false);
	float best = crTrackRange;
	bool found = false;
	for (const AcEntity& e : targets) {
		if (e.dist <= crTrackRange && e.dist < best) {
			best = e.dist;
			out = e;
			found = true;
		}
	}
	return found;
}

static GaxV3 CrMoveDir(const GaxV3& cur, CrTrack& track, int tick) {
	GaxV3 dir{0, 0, 0};
	if (track.lastTick > 0 && tick - track.lastTick <= 5) {
		float dx = cur.x - track.lastPos.x, dy = cur.y - track.lastPos.y, dz = cur.z - track.lastPos.z;
		float dist = sqrtf(dx * dx + dy * dy + dz * dz);
		if (dist > 0.01f) dir = {dx / dist, dy / dist, dz / dist};
		track.consecutiveTicks++;
	} else {
		track.consecutiveTicks = 1;
	}
	track.lastPos = cur;
	track.lastTick = tick;
	return dir;
}

static void CounterRotationReset() {
	g_crRivals.clear();
	g_crApply = false;
}

static void CounterRotationOnNormalTick(LocalPlayer* lp, Level* level) {
	static bool wasOn = false;
	if (!counterRotation || panic || !lp || !level) {
		if (wasOn) CounterRotationReset();
		wasOn = false;
		return;
	}
	if (!wasOn) CounterRotationReset();  // onEnable
	wasOn = true;
	int tick = ++g_crTick;
	g_crApply = false;

	AcEntity rival;
	bool have = CrClosestRival(lp, level, rival);
	// el jugador falso virtual no tiene runtime ID: su clave es 0
	uint64_t rid = rival.fake ? 0 : rival.rid;
	std::vector<CrTrack> next;
	if (have) {
		bool found = false;
		for (CrTrack& tr : g_crRivals) {
			if (tr.rid == rid) {
				tr.moveDir = CrMoveDir(rival.pos, tr, tick);
				next.push_back(tr);
				found = true;
				break;
			}
		}
		if (!found) {
			CrTrack fresh;
			fresh.rid = rid;
			fresh.lastPos = rival.pos;
			fresh.lastTick = tick;
			fresh.consecutiveTicks = 1;
			next.push_back(fresh);
		}
	}
	g_crRivals = next;
	if (!have) return;

	GaxV3 dir = g_crRivals.front().moveDir;
	if (crShowDebug) {
		static int lastPrint = -999;
		if (tick - lastPrint >= 20) {
			GaxV3 vel = GaxVel(rival.actor);
			float speed = sqrtf(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z);
			__android_log_print(ANDROID_LOG_INFO, "Savage", "counterrot: rival pos=(%.2f,%.2f,%.2f) vel=(%.2f,%.2f,%.2f) speed=%.2f dir=(%.2f,%.2f,%.2f)",
				rival.pos.x, rival.pos.y, rival.pos.z, vel.x, vel.y, vel.z, speed, dir.x, dir.y, dir.z);
			lastPrint = tick;
		}
	}

	// onUpdateRotation: sin movimiento no hay rotacion en contra
	if (!crApplyRot) return;
	float moveMag = sqrtf(dir.x * dir.x + dir.z * dir.z);
	if (moveMag < 0.01f) return;
	float counterYaw = CrWrap180(-atan2f(dir.x, dir.z) * 57.29578f + 180.0f);
	vec2_t* rot = lp->getRotation();
	if (!rot) return;
	float yawDiff = CrWrap180(counterYaw - rot->y);
	float step = crStrength * 15.0f;  // grados por tick
	yawDiff = ImClamp(yawDiff, -step, step);
	g_crYaw = CrWrap180(rot->y + yawDiff);
	g_crApply = true;
}

// Desde el hook Intersects del jugador: camara, cabeza y cuerpo.
static void CounterRotationApplyLocalRotation(LocalPlayer* lp) {
	if (!g_crApply || !counterRotation || panic) return;
	lp->setRotationY(g_crYaw);
	lp->setYHeadRot(g_crYaw);
	lp->setYBodyRotation(g_crYaw);
}

static std::string CounterRotationStatus() {
	if (g_crRivals.empty()) return uiLang == 1 ? "No rival in range" : "Sin rival en el alcance";
	return "";
}
#else
static void CounterRotationReset() {}
static void CounterRotationOnNormalTick(LocalPlayer*, Level*) {}
static void CounterRotationApplyLocalRotation(LocalPlayer*) {}
static std::string CounterRotationStatus() { return ""; }
#endif

MS_REGISTER(counterRotation, kCounterRotationItems, CounterRotationStatus);
