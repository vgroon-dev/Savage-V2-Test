#pragma once
// Helpers de colocacion que comparten Platform, AutoTrap, AutoAnchor, AutoBed y
// AutoCity: el anillo de celdas intentadas hace poco y las cajas de entidades
// que tapan una jaula. Antes vivian en surround_gatyo.h y selftrap_gatyo.h;
// esos modulos se reemplazaron por FeetTrap y SelfTrap de la suite cpvp
// (cpvp_defense_gatyo.h) y estos helpers quedaron aca.

#if defined(__aarch64__)
struct StAttempt {
	uint64_t key;
	uint32_t tick;
};

// Celdas intentadas hace poco: no se repiten hasta que el servidor tuvo
// tiempo de confirmar (o de rechazar) la colocacion.
struct AcRetryRing {
	StAttempt slots[64] = {};
	int head = 0;
	bool Recent(uint64_t key, int ticks) const {
		for (const StAttempt& a : slots) {
			if (a.tick != 0 && a.key == key && AcTicksSince(a.tick) < ticks) return true;
		}
		return false;
	}
	void Note(uint64_t key) {
		slots[head] = {key, g_acTick};
		head = (head + 1) % 64;
	}
	void Clear() {
		memset(slots, 0, sizeof(slots));
		head = 0;
	}
};

static const int kSrRetryTicks = 3;

static std::vector<GaxBox> g_stBlockers;

// Cajas de entidades dentro del volumen de la jaula. Los objetos chicos
// (items, orbes, flechas) no impiden colocar, y los cristales se intentan de
// todos modos: si estorban el servidor lo rechaza y el reintento espera.
static void StCollectBlockers(Level* level, float x0, float y0, float z0, float x1, float y1, float z1) {
	g_stBlockers.clear();
	for (Mob* mob : level->getRuntimeActorList()) {
		if (!GaxValid(mob) || AcIsCrystal(mob)) continue;
		const GaxBox& b = GaxAABB(mob);
		if (b.upper.x - b.lower.x < 0.45f && b.upper.y - b.lower.y < 0.45f) continue;
		if (b.lower.x >= x1 || b.upper.x <= x0 || b.lower.y >= y1 || b.upper.y <= y0 ||
			b.lower.z >= z1 || b.upper.z <= z0) continue;
		g_stBlockers.push_back(b);
	}
}

static bool StCellFree(int x, int y, int z) {
	float x0 = (float)x + 0.001f, x1 = (float)x + 0.999f;
	float y0 = (float)y + 0.001f, y1 = (float)y + 0.999f;
	float z0 = (float)z + 0.001f, z1 = (float)z + 0.999f;
	for (const GaxBox& b : g_stBlockers) {
		if (b.lower.x >= x1 || b.upper.x <= x0) continue;
		if (b.lower.y >= y1 || b.upper.y <= y0) continue;
		if (b.lower.z >= z1 || b.upper.z <= z0) continue;
		return false;
	}
	return true;
}
#endif
