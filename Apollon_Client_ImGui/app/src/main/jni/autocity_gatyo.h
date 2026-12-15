#pragma once
// AutoCity, portado por RE: mina el surround del rival con el motor de
// PacketMine. Elige el bloque mas cercano dentro de Range entre los cuatro
// costados de los pies del rival (y el bloque de sus pies con Burrow), lo
// manda a PacketMine y lo sigue hasta que se rompe; con Auto Disable se apaga
// despues. Sin Priority espera a que PacketMine este libre; con Priority le
// quita el bloque que estuviera minando.

float ctTargetRange = 6.0f;
bool ctBurrowFeet = false, ctPriority = false, ctAutoDisable = false;

static const MsItem kAutoCityItems[] = {
	MsFloat("ctTargetRange", &ctTargetRange, 1.0f, 8.0f, "%.1f", "Alcance|Range", "Distancia máxima al rival y al bloque.|Maximum distance to the target and block."),
	MsBool("ctBurrowFeet", &ctBurrowFeet, "Burrow|Burrow", "Mina el bloque de los pies del rival.|Mine the block at the target's feet."),
	MsBool("ctPriority", &ctPriority, "Prioridad|Priority", "Le quita a PacketMine el bloque que esté minando.|Take over PacketMine's current block."),
	MsBool("ctAutoDisable", &ctAutoDisable, "Apagar al terminar|Auto Disable", "Se apaga cuando se rompe el bloque elegido.|Turn off after the chosen block breaks."),
};

static ExOverlay g_ctOverlay;

#if defined(__aarch64__)
struct CtState {
	bool tracking = false;
	vec3_ti block{0, 0, 0};
	int idleTicks = 0;
};
static CtState g_ct;

// Bloque que PacketMine puede romper: macizo y no irrompible.
static bool CtMinable(BlockSource* region, const vec3_ti& c) {
	Block* b = AcBlockAt(region, c);
	if (AcIsAir(b) || ExIsLiquid(b)) return false;
	const char* n = ExBlockName(b);
	return strcmp(n, "bedrock") != 0 && strcmp(n, "barrier") != 0 && !strstr(n, "portal") && strcmp(n, "end_portal_frame") != 0;
}

static bool CtPick(LocalPlayer* lp, Level* level, BlockSource* region, vec3_ti& out) {
	std::vector<AcEntity> targets = AcCollectTargets(lp, level, ctTargetRange + 2.0f, false);
	GaxV3 eye = GaxPos(lp);
	float best = 3.4e38f;
	bool found = false, burrowFound = false;
	static const int kSides[4][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}};
	for (const AcEntity& t : targets) {
		vec3_ti feet{(int)floorf(t.pos.x), (int)floorf(t.pos.y) - 1, (int)floorf(t.pos.z)};
		if (ctBurrowFeet && CtMinable(region, feet)) {
			float d = CpDistToCell(eye, feet);
			if (d <= ctTargetRange) {
				if (!burrowFound) best = 3.4e38f;  // el bloque de los pies gana a los costados
				if (d < best) {
					best = d;
					out = feet;
					found = burrowFound = true;
				}
			}
		}
		for (const auto& s : kSides) {
			vec3_ti c{feet.x + s[0], feet.y + s[1], feet.z + s[2]};
			if (!CtMinable(region, c)) continue;
			float d = CpDistToCell(eye, c);
			if (d <= ctTargetRange && !burrowFound && d < best) {
				best = d;
				out = c;
				found = true;
			}
		}
	}
	return found;
}

static void AutoCityOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm) {
	static bool wasOn = false;
	if (!autoCity || panic || !lp || !level || !gm) {
		if (wasOn && gm && g_ct.tracking && PmActiveOn(g_ct.block)) PmCancel(gm);
		g_ct = CtState();
		if (wasOn) ExPublish(g_ctOverlay, {});
		wasOn = false;
		return;
	}
	wasOn = true;
	BlockSource* region = lp->getDimensionBlockSource();
	if (!region) return;
	if (g_ct.tracking) {
		if (!PmActiveOn(g_ct.block)) {
			if (!CtMinable(region, g_ct.block)) {
				// se rompio
				ExBurstAtCell(g_ct.block, blastLineColor, 0.6f);
				g_ct = CtState();
				ExPublish(g_ctOverlay, {});
				if (ctAutoDisable) {
					autoCity = false;
					return;
				}
			} else if (!PmActive()) {
				// PacketMine solto el bloque: unos ticks de gracia y se suelta
				if (++g_ct.idleTicks <= 6) return;
				g_ct = CtState();
			} else if (!ctPriority) {
				g_ct = CtState();  // PacketMine mina otra cosa
				return;
			}
		} else {
			g_ct.idleTicks = 0;
			ExMark m = ExMarkCell(g_ct.block, EXM_CITY, 1);
			m.progress = PmProgress();
			ExPublish(g_ctOverlay, {m});
			return;
		}
	}
	if (CpUsingItem(lp)) return;
	if (!ctPriority && PmActive()) return;
	vec3_ti block;
	if (!CtPick(lp, level, region, block)) {
		ExPublish(g_ctOverlay, {});
		return;
	}
	unsigned char face = ExFaceToward(GaxPos(lp), block);
	if (PmActive() && !PmActiveOn(block)) PmCancel(gm);
	if (!PmBegin(lp, gm, block, face, PM_OWNER_CITY)) return;
	g_ct.tracking = true;
	g_ct.block = block;
	g_ct.idleTicks = 0;
}

static void AutoCityReset() {
	g_ct = CtState();
	ExPublish(g_ctOverlay, {});
}
#else
static void AutoCityOnNormalTick(LocalPlayer*, Level*, GameMode*) {}
static void AutoCityReset() {}
#endif

static void RenderAutoCity(ImDrawList* dl) {
	ExRenderOverlay(dl, g_ctOverlay, autoCity, true, blastFillColor, blastLineColor);
}

MS_REGISTER(autoCity, kAutoCityItems);
