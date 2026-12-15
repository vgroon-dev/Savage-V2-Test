#pragma once
// Movimiento de la suite cpvp: Phase, Clip, Step, ReverseStep, Speed y
// Velocity, portados por RE con sus mismos ajustes y defaults. Lo que el
// original lee de las teclas (W/A/S/D, espacio, shift) sale del joystick y de
// las banderas del PlayerAuthInputPacket (cpvp_common_gatyo.h).
//
//   Phase       aplasta el alto del AABB (arriba = abajo) para atravesar
//               paredes; al apagarlo le devuelve 1.8
//   Clip        angosta el AABB (Value * 0.35 por lado) y sobre una cama,
//               moviendose, tambien lo aplasta
//   Step        Height = altura de subida nativa; PM1 sube bordes libres con
//               un impulso vertical acotado (Motion Speed / Acceleration)
//   ReverseStep PM1 baja suave hasta un piso a menos de Height; sin PM1 cae a
//               1 bloque por tick
//   Speed       Motion (velocidad al azar entre Min y Max, con rangos de agua
//               y lava), Timer, LowHop, IGNStrict, IGN y TickShift
//   Velocity    reemplaza al Anti empuje: el empuje que llega se escala por
//               Horizontal / Vertical % (0 = nada de empuje)

// ---------------------------------------------------------------------------
// Ajustes
// ---------------------------------------------------------------------------
float clipValue = 0.25f;

float stHeight = 1.0f;
bool stPM1 = true;
float stMotionSpeed = 0.42f;
float stAccel = 0.1f;

bool rsPM1 = true;
float rsHeight = 3.0f;
float rsSpeed = 0.4f;
float rsAccel = 0.1f;

int spMode = 0;          // Motion, Timer, LowHop, IGNStrict, IGN, TickShift
bool spAutoJump = false;
bool spEatSlowdown = false;
int spSprint = 0;        // Always, Smart
float spMinSpeed = 0.15f, spMaxSpeed = 0.2f;
bool spWater = false;
float spWaterMin = 0.15f, spWaterMax = 0.2f;
bool spLava = false;
float spLavaMin = 0.15f, spLavaMax = 0.2f;
float spAccel = 0.1f;
int spInterval = 10;
int spTps = 20;
float spLowHopSpeed = 0.4f, spLowHopAir = 0.3f;
float spStrictSpeed = 1.0f, spIgnSpeed = 1.0f;
int spMinTps = 20, spMaxTps = 20;

float velHorizontal = 0.0f, velVertical = 0.0f;

static bool StShowPM1() { return stPM1; }
static bool RsShowPM1() { return rsPM1; }
static bool SpShowMotion() { return spMode == 0; }
static bool SpShowWater() { return spMode == 0 && spWater; }
static bool SpShowLava() { return spMode == 0 && spLava; }
static bool SpShowTimer() { return spMode == 1; }
static bool SpShowLowHop() { return spMode == 2; }
static bool SpShowStrict() { return spMode == 3; }
static bool SpShowIgn() { return spMode == 4; }
static bool SpShowTickShift() { return spMode == 5; }
static bool SpShowSprint() { return spMode != 2; }

static const MsItem kClipItems[] = {
	MsFloat("clipValue", &clipValue, 0.0f, 1.0f, "%.2f", "Valor|Value", "Cuanto más, más adentro.|The more the deeper."),
};
static const MsItem kStepItems[] = {
	MsFloat("stHeight", &stHeight, 0.6f, 5.0f, "%.2f", "Altura|Height", "Altura máxima de subida.|Maximum step height."),
	MsBool("stPM1", &stPM1, "PM1", "Sube bordes libres con un impulso nativo acotado.|Climb clear ledges with bounded native motion."),
	MsFloat("stMotionSpeed", &stMotionSpeed, 0.1f, 0.42f, "%.2f", "Velocidad de impulso|Motion Speed", "Impulso hacia arriba máximo por tick.|Maximum upward motion per tick.", StShowPM1),
	MsFloat("stAccel", &stAccel, 0.01f, 0.2f, "%.2f", "Aceleración|Acceleration", "Cambio máximo del impulso por tick.|Maximum upward motion change per tick.", StShowPM1),
};
static const MsItem kReverseStepItems[] = {
	MsBool("rsPM1", &rsPM1, "PM1", "Baja suave solo cuando hay un piso cerca.|Smooth downward motion only when a landing is nearby."),
	MsFloat("rsHeight", &rsHeight, 0.6f, 5.0f, "%.2f", "Altura|Height", "Distancia máxima hasta el piso de abajo.|Maximum landing distance below the player."),
	MsFloat("rsSpeed", &rsSpeed, 0.1f, 1.0f, "%.2f", "Velocidad|Speed", "Bajada asistida máxima.|Maximum assisted downward motion.", RsShowPM1),
	MsFloat("rsAccel", &rsAccel, 0.01f, 0.2f, "%.2f", "Aceleración|Acceleration", "Cambio máximo de la bajada por tick.|Maximum downward motion change per tick.", RsShowPM1),
};
static const MsItem kSpeedItems[] = {
	MsEnum("spMode", &spMode, "Motion;Timer;LowHop;IGNStrict;IGN;TickShift", "Modo|Mode",
		"Motion: velocidad horizontal suave con rangos de agua y lava. Timer: sube los ticks por segundo. LowHop: saltos muy bajos. IGNStrict / IGN: bypass de velocidad. TickShift: TPS al azar entre el mínimo y el máximo.|"
		"Motion: smooth horizontal speed with water and lava ranges. Timer: raises the ticks per second. LowHop: very low hops. IGNStrict / IGN: speed bypass. TickShift: random TPS between min and max."),
	MsBool("spAutoJump", &spAutoJump, "Salto automático|AutoJump"),
	MsBool("spEatSlowdown", &spEatSlowdown, "Frenar al comer|EatSlowdown"),
	MsEnum("spSprint", &spSprint, "Siempre|Always;Inteligente|Smart", "Sprint|Sprint", "Tipo de sprint.|Type of sprint.", SpShowSprint),
	MsFloat("spMinSpeed", &spMinSpeed, 0.0f, 1.0f, "%.2f", "Velocidad mín.|Min Speed", nullptr, SpShowMotion),
	MsFloat("spMaxSpeed", &spMaxSpeed, 0.0f, 1.0f, "%.2f", "Velocidad máx.|Max Speed", nullptr, SpShowMotion),
	MsBool("spWater", &spWater, "Agua|Water", nullptr, SpShowMotion),
	MsFloat("spWaterMin", &spWaterMin, 0.0f, 1.0f, "%.2f", "Agua mín.|Water Min Speed", nullptr, SpShowWater),
	MsFloat("spWaterMax", &spWaterMax, 0.0f, 1.0f, "%.2f", "Agua máx.|Water Max Speed", nullptr, SpShowWater),
	MsBool("spLava", &spLava, "Lava|Lava", nullptr, SpShowMotion),
	MsFloat("spLavaMin", &spLavaMin, 0.0f, 1.0f, "%.2f", "Lava mín.|Lava Min Speed", nullptr, SpShowLava),
	MsFloat("spLavaMax", &spLavaMax, 0.0f, 1.0f, "%.2f", "Lava máx.|Lava Max Speed", nullptr, SpShowLava),
	MsFloat("spAccel", &spAccel, 0.01f, 1.0f, "%.2f", "Aceleración|Acceleration", "Cambio máximo del vector horizontal por tick.|Maximum horizontal vector change per tick.", SpShowMotion),
	MsInt("spInterval", &spInterval, 1, 40, "Intervalo|Speed Interval", "Ticks entre velocidades al azar.|Ticks between random Motion targets.", SpShowMotion),
	MsInt("spTps", &spTps, 1, 100, "TPS|TPS", "Ticks por segundo, 20 es lo normal.|Ticks per second value, 20 is normal.", SpShowTimer),
	MsFloat("spLowHopSpeed", &spLowHopSpeed, 0.0f, 2.0f, "%.2f", "Velocidad|Speed", nullptr, SpShowLowHop),
	MsFloat("spLowHopAir", &spLowHopAir, 0.0f, 2.0f, "%.2f", "Velocidad en el aire|Air Speed", nullptr, SpShowLowHop),
	MsFloat("spStrictSpeed", &spStrictSpeed, 0.0f, 2.0f, "%.2f", "Velocidad Strict|Strict Speed", nullptr, SpShowStrict),
	MsFloat("spIgnSpeed", &spIgnSpeed, 0.0f, 2.0f, "%.2f", "Velocidad IGN|IGN Speed", nullptr, SpShowIgn),
	MsInt("spMinTps", &spMinTps, 1, 100, "TPS mín.|Min TPS", nullptr, SpShowTickShift),
	MsInt("spMaxTps", &spMaxTps, 1, 100, "TPS máx.|Max TPS", nullptr, SpShowTickShift),
};
static const MsItem kVelocityItems[] = {
	MsFloat("velHorizontal", &velHorizontal, 0.0f, 100.0f, "%.0f%%", "Horizontal|Horizontal", "Cuánto del empuje horizontal se aplica.|How much horizontal knockback is applied."),
	MsFloat("velVertical", &velVertical, 0.0f, 100.0f, "%.0f%%", "Vertical|Vertical", "Cuánto del empuje vertical se aplica.|How much vertical knockback is applied."),
};

// TPS que pide Speed (Timer / TickShift); 0 = no toca el reloj. Lo aplica
// TimerOnClientTick (timer_gatyo.h) cuando el Timer propio esta apagado.
static std::atomic<float> g_speedTps{0.0f};

#if defined(__aarch64__)
// El original no corre con la ventana del juego sin foco, montado, en agua o
// lava, ni con un vuelo encima.
static bool CpMovementAllowed(LocalPlayer* lp, BlockSource* region) {
	if (!lp || !region || !inHudScreen || panic) return false;
	if (gatoFly || bypassFly || creativeFly || forceCreativeFly) return false;
	if (CpInWater(lp, region) || CpInLava(lp, region)) return false;
	return CpAABB(lp) && CpVel(lp);
}

// ---------------------------------------------------------------------------
// Phase
// ---------------------------------------------------------------------------
static void PhaseOnNormalTick(LocalPlayer* lp) {
	static bool wasOn = false;
	GaxBox* b = CpAABB(lp);
	if (!mvPhase || panic) {
		if (wasOn && b && b->upper.y == b->lower.y) b->upper.y += 1.8f;  // onDisable
		wasOn = false;
		return;
	}
	wasOn = true;
	if (b) b->upper.y = b->lower.y;
}

// ---------------------------------------------------------------------------
// Clip
// ---------------------------------------------------------------------------
static void ClipOnNormalTick(LocalPlayer* lp, BlockSource* region) {
	static bool wasOn = false;
	GaxBox* b = CpAABB(lp);
	if (!b) return;
	float v = clipValue * 0.35f;
	if (!mvClip || panic) {
		if (wasOn) {  // onDisable: devuelve el ancho
			if (b->upper.x - b->lower.x < 0.5f) {
				b->lower.x -= v;
				b->upper.x += v;
			}
			if (b->upper.z - b->lower.z < 0.5f) {
				b->lower.z -= v;
				b->upper.z += v;
			}
		}
		wasOn = false;
		return;
	}
	wasOn = true;
	if (b->upper.x - b->lower.x > 0.5f) {
		b->lower.x += v;
		b->upper.x -= v;
	}
	if (b->upper.z - b->lower.z > 0.5f) {
		b->lower.z += v;
		b->upper.z -= v;
	}
	const vec3_t* p = lp->getPosition();
	vec3_ti under{(int)floorf(p->x), (int)floorf(p->y) - 1, (int)floorf(p->z)};
	if (ExIsBedBlock(AcBlockAt(region, under))) {
		if (CpReadKeys(lp).Moving()) b->upper.y = b->lower.y;
	} else if (b->upper.y == b->lower.y) {
		b->upper.y += 1.8f;
	}
}

// ---------------------------------------------------------------------------
// Step
// ---------------------------------------------------------------------------
static const float kCpDefaultStep = 0.5625f;

struct StState {
	float top = 0.0f;     // borde que se esta subiendo
	float motion = 0.0f;  // impulso vertical actual
	int ticks = 0;        // ticks que le quedan a la subida
	int pause = 0;        // pausa tras una correccion del servidor
};
static StState g_st;

static void StepOnNormalTick(LocalPlayer* lp, BlockSource* region, bool correction) {
	static bool wasOn = false;
	if (!step || panic || isLANGame) {
		if (wasOn) {
			g_st = StState();
			lp->initializeMaxAutoStep(kCpDefaultStep);
		}
		wasOn = false;
		return;
	}
	if (!wasOn) g_st = StState();  // onEnable
	wasOn = true;
	if (correction) g_st.pause = 20;
	bool paused = false;
	if (g_st.pause > 0) {
		paused = true;
		g_st.pause--;
	}
	if (!CpMovementAllowed(lp, region) || paused) {
		lp->initializeMaxAutoStep(kCpDefaultStep);
		g_st.ticks = 0;
		return;
	}
	if (!stPM1) {
		g_st.ticks = 0;
		lp->initializeMaxAutoStep(std::isfinite(stHeight) ? ImMax(stHeight, 0.6f) : kCpDefaultStep);
		return;
	}
	lp->initializeMaxAutoStep(kCpDefaultStep);
	CpKeys k = CpReadKeys(lp);
	if (k.jump || !(k.Forward() | k.Strafe())) {
		g_st.ticks = 0;
		return;
	}
	GaxBox box = *CpAABB(lp);
	vec3_t* vel = CpVel(lp);
	if (g_st.ticks == 0) {
		if (!CpOnGround(lp, region) || !CpHorizontalCollision(lp, region)) return;
		vec2_t* rot = lp->getRotation();
		if (!rot || !std::isfinite(rot->y)) return;
		float angle = atan2f((float)k.Strafe(), (float)k.Forward()) + (rot->y + 90.0f) * 0.017453292f;
		float ox = cosf(angle) * 0.35f, oz = sinf(angle) * 0.35f;
		GaxBox probe = box;
		probe.lower.x += ox; probe.upper.x += ox;
		probe.lower.z += oz; probe.upper.z += oz;
		float height = std::isfinite(stHeight) ? ImClamp(stHeight, 0.6f, 5.0f) : 0.6f;
		if (!CpLedgeTop(region, probe, box.lower.y, box.lower.y + height, g_st.top)) return;
		float lift = (g_st.top - box.lower.y) + 0.02f;
		GaxBox raised = probe;
		raised.lower.y += lift; raised.upper.y += lift;
		if (!CpBoxFree(region, raised)) return;
		GaxBox column = box;
		column.upper.y = (g_st.top - box.lower.y) + box.upper.y;
		if (!CpBoxFree(region, column)) return;
		g_st.ticks = 16;
		g_st.motion = ImMax(vel->y, 0.0f);
	}
	if (box.lower.y >= g_st.top - 0.02f || !CpHorizontalCollision(lp, region)) {
		g_st.ticks = 0;
		return;
	}
	g_st.ticks--;
	float speed = std::isfinite(stMotionSpeed) ? ImClamp(stMotionSpeed, 0.1f, 0.42f) : 0.42f;
	float acc = std::isfinite(stAccel) ? ImClamp(stAccel, 0.01f, 0.2f) : 0.1f;
	float remaining = g_st.top - box.lower.y;
	float want = ImMin(remaining, speed);
	if (vel->y <= want) {
		float delta = ImClamp(want - g_st.motion, -acc, acc);
		g_st.motion = ImMin(remaining, g_st.motion + delta);
		GaxBox raised = box;
		raised.lower.y += g_st.motion;
		raised.upper.y += g_st.motion;
		if (CpBoxFree(region, raised)) vel->y = g_st.motion;
		else g_st.ticks = 0;
	}
}

// ---------------------------------------------------------------------------
// ReverseStep
// ---------------------------------------------------------------------------
struct RsState {
	bool wasGround = false;
	bool armed = false;   // se dejo el suelo cayendo: hay que asistir la bajada
	int pause = 0;
};
static RsState g_rs;

static void ReverseStepOnNormalTick(LocalPlayer* lp, BlockSource* region, bool correction) {
	static bool wasOn = false;
	if (!mvReverseStep || panic || isLANGame) {
		wasOn = false;
		return;
	}
	if (!wasOn) g_rs = RsState();
	wasOn = true;
	if (correction) g_rs.pause = 20;
	bool paused = false;
	if (g_rs.pause > 0) {
		paused = true;
		g_rs.pause--;
	}
	CpKeys k = CpReadKeys(lp);
	if (!CpMovementAllowed(lp, region) || paused || k.jump) {
		g_rs.wasGround = g_rs.armed = false;
		return;
	}
	bool ground = CpOnGround(lp, region);
	vec3_t* vel = CpVel(lp);
	if (!g_rs.wasGround || ground || vel->y > 0.0f) {
		g_rs.wasGround = ground;
		if (ground) {
			g_rs.armed = false;
			return;
		}
	} else {
		g_rs.armed = true;
		g_rs.wasGround = false;
	}
	if (vel->y > 0.0f) {
		g_rs.armed = false;
		return;
	}
	if (!g_rs.armed) return;
	GaxBox box = *CpAABB(lp);
	float height = std::isfinite(rsHeight) ? ImClamp(rsHeight, 0.6f, 5.0f) : 3.0f;
	float landing;
	if (!CpLedgeTop(region, box, box.lower.y - height, box.lower.y, landing)) {
		g_rs.armed = false;
		return;
	}
	float maxDown = rsPM1 && std::isfinite(rsSpeed) ? ImClamp(rsSpeed, 0.1f, 1.0f) : 1.0f;
	if (-maxDown < vel->y) {
		float acc = std::isfinite(rsAccel) ? ImClamp(rsAccel, 0.01f, 0.2f) : 0.1f;
		vel->y = rsPM1 ? ImMax(vel->y - acc, -maxDown) : -maxDown;
	}
}

// ---------------------------------------------------------------------------
// Speed
// ---------------------------------------------------------------------------
struct SpState {
	int counter = 0;       // ticks hasta la proxima velocidad al azar
	float target = 0.0f;   // velocidad elegida
	float vx = 0.0f, vz = 0.0f;
	int liquid = 0;        // 0 tierra, 1 agua, 2 lava
	bool usedTimer = false;
};
static SpState g_sp;

static void SpResetMotion() {
	g_sp.counter = 0;
	g_sp.target = 0.0f;
	g_sp.vx = g_sp.vz = 0.0f;
	g_sp.liquid = 0;
}

static float SpRand01() { return (float)rand() / (float)RAND_MAX; }

// Motion: velocidad al azar entre Min y Max (por medio: tierra, agua o lava)
// cada Interval ticks, y el vector horizontal se acerca con Acceleration.
static void SpMotion(LocalPlayer* lp, BlockSource* region, const CpKeys& k) {
	int liquid = CpInLava(lp, region) ? 2 : (CpInWater(lp, region) ? 1 : 0);
	bool skip = CpHorizontalCollision(lp, region) || (liquid == 1 && !spWater) || (liquid == 2 && !spLava) ||
	            (spEatSlowdown && CpUsingItem(lp));
	if (skip) {
		SpResetMotion();
		return;
	}
	if (liquid != g_sp.liquid) {
		g_sp.counter = 0;
		g_sp.target = 0.0f;
		g_sp.vx = g_sp.vz = 0.0f;
		g_sp.liquid = liquid;
	}
	float lo = liquid == 1 ? spWaterMin : (liquid == 2 ? spLavaMin : spMinSpeed);
	float hi = liquid == 1 ? spWaterMax : (liquid == 2 ? spLavaMax : spMaxSpeed);
	lo = std::isfinite(lo) ? ImClamp(lo, 0.0f, 1.0f) : 0.15f;
	hi = std::isfinite(hi) ? ImClamp(hi, 0.0f, 1.0f) : 0.2f;
	float tx = 0.0f, tz = 0.0f;
	if (!(k.Forward() | k.Strafe())) {
		g_sp.counter = 0;
		g_sp.target = 0.0f;
	} else {
		float mn = ImMin(lo, hi), mx = ImMax(lo, hi);
		if (g_sp.counter <= 0 || mn > g_sp.target || g_sp.target > mx) {
			g_sp.target = mn != mx ? SpRand01() * (mx - mn) + mn : mn;
			g_sp.counter = ImClamp(spInterval, 1, 40);
		}
		g_sp.counter--;
		vec2_t* rot = lp->getRotation();
		if (!rot || !std::isfinite(rot->y)) {
			SpResetMotion();
			return;
		}
		float angle = atan2f((float)k.Strafe(), (float)k.Forward()) + (rot->y + 90.0f) * 0.017453292f;
		tx = cosf(angle) * g_sp.target;
		tz = sinf(angle) * g_sp.target;
	}
	float acc = std::isfinite(spAccel) ? ImClamp(spAccel, 0.01f, 1.0f) : 0.1f;
	float dx = tx - g_sp.vx, dz = tz - g_sp.vz;
	float len = sqrtf(dx * dx + dz * dz);
	float f = len <= acc ? 1.0f : acc / len;
	g_sp.vx += f * dx;
	g_sp.vz += f * dz;
	vec3_t* v = CpVel(lp);
	v->x = g_sp.vx;
	v->z = g_sp.vz;
}

static void SpeedOnNormalTick(LocalPlayer* lp, BlockSource* region) {
	static bool wasOn = false;
	if (!mvSpeed || panic || isLANGame || !lp || !region || !CpVel(lp)) {
		if (wasOn) {
			SpResetMotion();
			g_speedTps = 0.0f;  // onDisable: el reloj vuelve a 20
		}
		wasOn = false;
		return;
	}
	if (!wasOn) SpResetMotion();
	wasOn = true;
	if (spMode != 0) SpResetMotion();
	if (spMode != 1 && spMode != 5) g_speedTps = 0.0f;

	CpKeys k = CpReadKeys(lp);
	bool ground = CpOnGround(lp, region);
	bool using_ = CpUsingItem(lp);
	vec3_t* vel = CpVel(lp);

	if (spMode != 2) {
		if (spSprint == 0) lp->setSprinting(true);
		else if (spSprint == 1) lp->setSprinting(!using_);
	}
	if (spAutoJump && ground) vel->y = 0.42f;

	switch (spMode) {
		case 0:
			SpMotion(lp, region, k);
			return;
		case 1:  // Timer
			g_speedTps = k.Moving() ? (float)ImClamp(spTps, 1, 100) : 20.0f;
			return;
		case 5: {  // TickShift
			float mx = (float)spMaxTps, mn = (float)spMinTps;
			float tps = SpRand01() * (mx - mn) + mn;
			g_speedTps = k.Moving() ? ImClamp(tps, 1.0f, 100.0f) : 20.0f;
			return;
		}
		case 2: {  // LowHop
			float speed = spLowHopSpeed * 0.2f, air = spLowHopAir * 0.3f;
			lp->setSprinting(!using_);
			if (CpInWater(lp, region) || CpInLava(lp, region)) return;
			if ((!using_ || !spEatSlowdown) && !CpHorizontalCollision(lp, region)) {
				if (!k.w) {
					if (k.s || k.a || k.d) CpSetHorizontal(lp, k, 0.3f);
				} else {
					if (!ground) CpSetHorizontal(lp, k, air);
					if (ground) {
						CpSetHorizontal(lp, k, speed);
						vel->y = 0.4f;
					}
				}
				if (!k.jump && ground) vel->y = -1.0f;
			}
			if (using_ && k.w && spEatSlowdown) CpSetHorizontal(lp, k, 0.15f);
			return;
		}
		case 3:
		case 4: {  // IGNStrict / IGN
			bool strict = spMode == 3;
			if (k.Moving()) {
				if (ground) vel->y = 0.4f;
				if (!k.jump && ground) vel->y = 1e-7f - 3.3333333e-8f;
			}
			if (strict) lp->setSprinting(!using_);
			float base = strict ? spStrictSpeed : spIgnSpeed;
			float v = base * (ground ? 0.33f : 0.36f);
			if (CpInWater(lp, region) || CpInLava(lp, region)) {
				if (k.sneak) v = base * ((strict && using_) ? 0.35f : 0.39f);
			} else {
				bool airborne = false;
				if ((!using_ && strict) || !strict) {
					if (!k.sneak) {
						if (!ground) airborne = true;
						v = base * 0.42f;
					}
				}
				if (using_ && !k.sneak && strict) v = base * 0.36f;
				if (airborne) v = v * (base * 0.94f);
			}
			if (k.Moving()) CpSetHorizontal(lp, k, v);
			return;
		}
	}
}

// ---------------------------------------------------------------------------
// Velocity: Actor::lerpMotion del jugador local
// ---------------------------------------------------------------------------
static void (*old_ActorLerpMotion)(Actor*, vec3_t*);
static void ActorLerpMotion(Actor* actor, vec3_t* motion) {
	if (!panic && antiKnockback && !isLANGame && motion && actor && actor == (Actor*)localPlayer) {
		vec3_t* v = CpVel(actor);
		if (v) {
			float h = velHorizontal / 100.0f, vv = velVertical / 100.0f;
			motion->x = (motion->x - v->x) * h + v->x;
			motion->y = (motion->y - v->y) * vv + v->y;
			motion->z = (motion->z - v->z) * h + v->z;
		}
	}
	old_ActorLerpMotion(actor, motion);
}

// Todo el grupo, desde NormalTick (antes de que el juego mueva al jugador).
static void CpvpMovementOnNormalTick(LocalPlayer* lp, BlockSource* region) {
	g_cpLocalRuntimeId = AcRuntimeId(lp);
	bool correction = g_cpServerCorrection.exchange(false);
	PhaseOnNormalTick(lp);
	ClipOnNormalTick(lp, region);
	StepOnNormalTick(lp, region, correction);
	ReverseStepOnNormalTick(lp, region, correction);
	SpeedOnNormalTick(lp, region);
}

static void CpvpMovementReset() {
	g_st = StState();
	g_rs = RsState();
	SpResetMotion();
	g_speedTps = 0.0f;
}
#else
static void CpvpMovementOnNormalTick(LocalPlayer*, BlockSource*) {}
static void CpvpMovementReset() {}
#endif

static std::string VelocityStatus() {
	char buf[32];
	snprintf(buf, sizeof(buf), "H%d%% V%d%%", (int)roundf(velHorizontal), (int)roundf(velVertical));
	return buf;
}

MS_REGISTER_TOGGLE(mvPhase);
MS_REGISTER(mvClip, kClipItems);
MS_REGISTER(step, kStepItems);
MS_REGISTER(mvReverseStep, kReverseStepItems);
MS_REGISTER(mvSpeed, kSpeedItems);
MS_REGISTER(antiKnockback, kVelocityItems, VelocityStatus);
