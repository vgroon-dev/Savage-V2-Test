#pragma once
// CrystalPlacer, portado por RE: con obsidiana en la mano, al tocar un bloque
// de obsidiana se le pone un cristal encima en ese mismo momento. Cambia al
// cristal de la hotbar (mano del cliente + MobEquipment), hace buildBlock en el
// bloque tocado y devuelve el slot (y el anuncio al servidor) si cambio.
//
// El original mira cada tick el bloque apuntado mientras se mantiene el clic
// derecho; aca el toque llega por el hook de GameMode::useItemOn (FastBridge
// en ARM64), que solo anota la intencion: el trabajo sale del NormalTick.

#if defined(__aarch64__)
static bool g_acpPending = false;
static vec3_ti g_acpClicked = {0, 0, 0};
static uint32_t g_acpTick = 0;

static void AcPlacerOnUseItemOn(void* gm, void* stack, const vec3_ti* bpos, int face) {
	(void)face;
	if (!crystalPlacer || panic || !localPlayer || !bpos) return;
	// solo el toque del propio jugador (en un mundo local el servidor comparte proceso)
	if (!gm || (void*)gm != (void*)localPlayer->getGameMode()) return;
	if (!stack || !AcIsObsidianItem(stack)) return;
	BlockSource* region = localPlayer->getDimensionBlockSource();
	if (!AcIsObsidian(AcBlockAt(region, *bpos))) return;
	g_acpClicked = *bpos;
	g_acpTick = g_acTick;
	g_acpPending = true;
}

static void CrystalPlacerOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm) {
	(void)level;
	if (!crystalPlacer || panic || inMenu || !lp || !gm || !GaxValid(lp)) {
		g_acpPending = false;
		return;
	}
	AcAdvanceTick();
	if (!g_acpPending) return;
	g_acpPending = false;
	if (AcTicksSince(g_acpTick) > 2) return;
	int slot = AcFindHotbarItem(lp, Ac::NameEndCrystal);
	if (slot < 0) return;
	int before = AcClientSlot(lp);
	void* ci = (void*)CI;
	AcWriteClientSlot(lp, slot);
	AcSendMobEquipment(lp, ci, slot);
	OffhandFn<void (*)(void*, const void*, unsigned char, bool)>(Ac::GameModeBuildBlock)((void*)gm, &g_acpClicked, 0, false);
	if (before >= 0 && before < kAcHotbarSlots && before != slot) {
		AcWriteClientSlot(lp, before);
		AcSendMobEquipment(lp, ci, before);
	}
	lp->swing();
}
#else
static void CrystalPlacerOnNormalTick(LocalPlayer*, Level*, GameMode*) {}
static void AcPlacerOnUseItemOn(void*, void*, const vec3_ti*, int) {}
#endif
