#pragma once
// Platform: pone el bloque que tienes en la mano debajo de ti y alrededor
// (un cuadrado de Radio bloques hacia cada lado). Portado del Platform de
// GatoClient con las rutas de la suite: buildBlock apoyado en un vecino, sin
// cambio de slot (usa la mano) y con los reintentos del Surround.
//
//   Soporte, como el original: si ninguna celda de la plataforma tiene donde
//   apoyarse, pone un bloque junto al bloque solido mas cercano, en direccion
//   a la plataforma; tick a tick queda un camino hasta ella.

// Estado para la UI.
enum PlatformStatus { PF_ST_IDLE, PF_ST_DONE, PF_ST_PLACING, PF_ST_NO_BLOCK, PF_ST_NO_ANCHOR };
static std::atomic<int> g_pfStatus{PF_ST_IDLE};

static const char* PlatformStatusText() {
	switch (g_pfStatus.load()) {
		case PF_ST_DONE: return T(S_PlatformStDone);
		case PF_ST_PLACING: return T(S_PlatformStPlacing);
		case PF_ST_NO_BLOCK: return T(S_PlatformStNoBlock);
		case PF_ST_NO_ANCHOR: return T(S_PlatformStNoAnchor);
	}
	return T(S_SurroundStIdle);
}

#if defined(__aarch64__)

static const int kAcStackBlock = 0x18;  // ItemStackBase: Block* (nulo si el item no es un bloque; lo lee isNull 0xD3E3D80)
static const int kPfMaxBpt = 25;
static bool g_pfWas = false;
static uint32_t g_pfLastPlace = 0;
static AcRetryRing g_pfRetry;

// La mano tiene un bloque que se puede poner (no un item comun).
static bool PlatformHoldsBlock(LocalPlayer* lp) {
	void* stack = AcHeldItem(lp);
	if (!stack || OffhandFn<bool (*)(void*)>(GatyoInventory::ItemStackIsNull)(stack)) return false;
	return *(void**)((char*)stack + kAcStackBlock) != nullptr;
}

static void PlatformOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm) {
	if (!platform) {
		if (g_pfWas) {
			g_pfWas = false;
			g_pfLastPlace = 0;
			g_pfRetry.Clear();
		}
		g_pfStatus = PF_ST_IDLE;
		return;
	}
	g_pfWas = true;
	AcAdvanceTick();
	if (panic || inMenu || !lp || !level || !gm || !GaxValid(lp) || lp->getHealth() <= 0) return;
	BlockSource* region = lp->getDimensionBlockSource();
	if (!region) return;
	if (!PlatformHoldsBlock(lp)) {
		g_pfStatus = PF_ST_NO_BLOCK;
		return;
	}
	if (g_pfLastPlace && AcTicksSince(g_pfLastPlace) < platformDelay) return;

	// Centro: la celda bajo el centro del AABB; la capa va un bloque bajo los pies.
	const GaxBox& me = GaxAABB(lp);
	int cx = (int)floorf((me.lower.x + me.upper.x) * 0.5f), cz = (int)floorf((me.lower.z + me.upper.z) * 0.5f);
	int y = (int)floorf(me.lower.y + 0.05f) - 1;
	int r = ImClamp(platformRadius, 0, 4);
	const int budget = ImClamp(platformBlocksPerTick, 1, kPfMaxBpt);

	// Celdas de la capa de la mas cercana a la mas lejana del centro.
	struct Cell {
		vec3_ti cell;
		int ring;
	};
	std::vector<Cell> layer;
	for (int dx = -r; dx <= r; dx++) {
		for (int dz = -r; dz <= r; dz++) {
			if (!AcIsAir(AcBlockAt(region, cx + dx, y, cz + dz))) continue;
			layer.push_back({vec3_ti{cx + dx, y, cz + dz}, dx * dx + dz * dz});
		}
	}
	if (layer.empty()) {
		g_pfStatus = PF_ST_DONE;
		return;
	}
	std::sort(layer.begin(), layer.end(), [](const Cell& a, const Cell& b) { return a.ring < b.ring; });

	struct Cand {
		vec3_ti clicked;
		unsigned char face;
		uint64_t key;
	};
	std::vector<Cand> cands;
	bool blockersReady = false;
	auto tryCell = [&](const vec3_ti& cell) {
		if ((int)cands.size() >= budget) return;
		uint64_t key = AcPackCell(cell.x, cell.y, cell.z);
		if (g_pfRetry.Recent(key, kSrRetryTicks)) return;
		vec3_ti clicked = cell;
		unsigned char face = 0;
		if (!AcxAnchor(region, cell, clicked, face)) return;
		if (!blockersReady) {
			int reach = r + ImClamp(platformProximity, 1, 6) + 1;
			StCollectBlockers(level, (float)(cx - reach), (float)(y - reach), (float)(cz - reach), (float)(cx + reach + 1), (float)(y + 3), (float)(cz + reach + 1));
			blockersReady = true;
		}
		if (!StCellFree(cell.x, cell.y, cell.z)) return;  // nunca dentro de una entidad (ni de ti)
		cands.push_back({clicked, face, key});
	};
	for (const Cell& c : layer) tryCell(c.cell);

	// Soporte: nada de la capa se puede apoyar todavia. Se busca, dentro del
	// alcance, la celda de aire apoyable mas cercana a la del centro y se pone
	// esa; el tick siguiente el camino sigue desde ahi.
	if (cands.empty() && platformSupport) {
		int p = ImClamp(platformProximity, 1, 6);
		const vec3_ti& goal = layer.front().cell;
		const int kNone = 1 << 30;
		int best = kNone;
		vec3_ti bestCell{0, 0, 0};
		for (int dx = -p; dx <= p; dx++) {
			for (int dy = -p; dy <= 0; dy++) {  // desde abajo: el soporte sube hacia la capa
				for (int dz = -p; dz <= p; dz++) {
					vec3_ti cell{goal.x + dx, goal.y + dy, goal.z + dz};
					int d = dx * dx + dy * dy + dz * dz;
					if (d == 0 || d >= best) continue;
					if (!AcIsAir(AcBlockAt(region, cell))) continue;
					vec3_ti clicked;
					unsigned char face;
					if (!AcxAnchor(region, cell, clicked, face)) continue;
					best = d;
					bestCell = cell;
				}
			}
		}
		if (best != kNone) tryCell(bestCell);
	}

	if (cands.empty()) {
		g_pfStatus = PF_ST_NO_ANCHOR;
		return;
	}
	for (const Cand& c : cands) {
		OffhandFn<void (*)(void*, const void*, unsigned char, bool)>(Ac::GameModeBuildBlock)((void*)gm, &c.clicked, c.face, false);
		g_pfRetry.Note(c.key);
	}
	lp->swing();
	g_pfLastPlace = g_acTick;
	g_pfStatus = PF_ST_PLACING;
}

#else
// Otros ABIs: no-op con la misma firma.
static void PlatformOnNormalTick(LocalPlayer*, Level*, GameMode*) {}
#endif
