#pragma once
// HoleESP y AllESP portados de la seccion Render de GatoClient.
//
// Los dos buscan bloques en el hilo del juego (NormalTick) con un presupuesto
// por tick, como los originales, y publican cajas listas para dibujar en
// g_worldEspShared con g_worldMutex tomado. El overlay copia eso una vez por
// frame y dibuja desde la copia, sin tocar punteros del juego.
//
// - HoleESP: hoyos de 1x1 y 2x1 con piso y paredes de bedrock u obsidiana,
//   con las mismas reglas y el mismo barrido que HoleESP.cpp.
// - AllESP: los bloques de las reglas elegidas o de la lista propia, y las
//   entidades por tipo. El nombre de cada tipo de bloque se compara una sola
//   vez (cache por BlockType); el barrido es el de AllESP.cpp.

struct HoleBox {
	glm::vec3 lo, hi;
	uint8_t type;
};

struct EspBox {
	glm::vec3 lo, hi;
	ImU32 color;
};

struct WorldEspSnapshot {
	std::vector<HoleBox> holes;
	std::vector<EspBox> blocks;
	std::vector<EspBox> entities;
	int found = 0;  // bloques de AllESP encontrados, se dibujen o no
};
static WorldEspSnapshot g_worldEspShared;  // la escribe el juego con g_worldMutex
static WorldEspSnapshot g_worldEsp;        // copia del overlay

// ---------------------------------------------------------------------------
// HoleESP
// ---------------------------------------------------------------------------
enum HoleKind : uint8_t { HOLE_KIND_OTHER, HOLE_KIND_AIR, HOLE_KIND_OBSIDIAN, HOLE_KIND_BEDROCK };
enum HoleType : uint8_t { HOLE_INVALID, HOLE_BEDROCK, HOLE_OBSIDIAN, HOLE_MIXED };

struct HoleEntry {
	int x, y, z;
	uint8_t type;
	uint8_t shape;  // 0 = 1x1, 1 = 2x1 en X, 2 = 2x1 en Z
};

static std::unordered_map<BlockType*, uint8_t> g_holeKinds;  // tipo de bloque -> HoleKind
static std::unordered_map<uint64_t, HoleEntry> g_holes;
static int g_holeCursorX = 0, g_holeCursorY = 0, g_holeCursorZ = 0;  // barrido, relativo al jugador

static uint8_t HoleKindAt(BlockSource* region, int x, int y, int z) {
	Block* block = AcBlockAt(region, x, y, z);
	if (AcIsAir(block)) return HOLE_KIND_AIR;
	BlockType* type = block->getBlockTypeClassCustom();
	if (!type) return HOLE_KIND_OTHER;
	auto it = g_holeKinds.find(type);
	if (it != g_holeKinds.end()) return it->second;
	uint8_t kind = AcIsBedrock(block) ? HOLE_KIND_BEDROCK : (AcIsObsidian(block) ? HOLE_KIND_OBSIDIAN : HOLE_KIND_OTHER);
	g_holeKinds.emplace(type, kind);
	return kind;
}

// Lugar para pararse: el bloque y el de arriba libres.
static bool HoleOpen(BlockSource* region, int x, int y, int z) {
	return HoleKindAt(region, x, y, z) == HOLE_KIND_AIR && HoleKindAt(region, x, y + 1, z) == HOLE_KIND_AIR;
}

struct HoleWalls {
	BlockSource* region;
	int bedrock, obsidian;
	// pared de bedrock u obsidiana; cuenta cada una para el tipo del hoyo
	bool At(int x, int y, int z) {
		uint8_t kind = HoleKindAt(region, x, y, z);
		bedrock += kind == HOLE_KIND_BEDROCK;
		obsidian += kind == HOLE_KIND_OBSIDIAN;
		return kind == HOLE_KIND_BEDROCK || kind == HOLE_KIND_OBSIDIAN;
	}
};

// Un 2x1 se reconoce desde su bloque de -X o -Z; desde el otro bloque su
// lado +X/+Z es pared y no cuenta dos veces.
static uint8_t HoleTypeAt(BlockSource* region, int x, int y, int z, uint8_t* shape) {
	if (!HoleOpen(region, x, y, z)) return HOLE_INVALID;
	HoleWalls w = {region, 0, 0};
	if (!w.At(x, y - 1, z) || !w.At(x - 1, y, z) || !w.At(x, y, z - 1)) return HOLE_INVALID;
	bool wallX = w.At(x + 1, y, z), wallZ = w.At(x, y, z + 1);
	if (wallX && wallZ) {
		*shape = 0;
	} else if (!wallX && wallZ) {
		if (!HoleOpen(region, x + 1, y, z) || !w.At(x + 1, y - 1, z) || !w.At(x + 2, y, z) || !w.At(x + 1, y, z - 1) || !w.At(x + 1, y, z + 1)) return HOLE_INVALID;
		*shape = 1;
	} else if (wallX && !wallZ) {
		if (!HoleOpen(region, x, y, z + 1) || !w.At(x, y - 1, z + 1) || !w.At(x, y, z + 2) || !w.At(x - 1, y, z + 1) || !w.At(x + 1, y, z + 1)) return HOLE_INVALID;
		*shape = 2;
	} else {
		return HOLE_INVALID;
	}
	if (w.bedrock > 0 && w.obsidian == 0) return HOLE_BEDROCK;
	if (w.obsidian > 0 && w.bedrock == 0) return HOLE_OBSIDIAN;
	return HOLE_MIXED;
}

static void HoleEspTick(BlockSource* region, const vec3_t& feet, std::vector<HoleBox>& out) {
	int cx = (int)floorf(feet.x), cy = (int)floorf(feet.y + 0.5f), cz = (int)floorf(feet.z);
	int hr = holeEspRadiusH, vr = holeEspRadiusV;
	if (abs(g_holeCursorX) > hr || abs(g_holeCursorZ) > hr || abs(g_holeCursorY) > vr) {
		g_holeCursorX = g_holeCursorZ = -hr;
		g_holeCursorY = -vr;
	}
	int total = (2 * hr + 1) * (2 * hr + 1) * (2 * vr + 1);
	for (int i = 0, budget = ImMin(1024, total); i < budget; i++) {
		int x = cx + g_holeCursorX, y = cy + g_holeCursorY, z = cz + g_holeCursorZ;
		uint8_t shape = 0;
		uint8_t type = HoleTypeAt(region, x, y, z, &shape);
		uint64_t key = OreKey(x, y, z);
		if (type != HOLE_INVALID) g_holes[key] = {x, y, z, type, shape};
		else g_holes.erase(key);
		if (++g_holeCursorX > hr) {
			g_holeCursorX = -hr;
			if (++g_holeCursorZ > hr) {
				g_holeCursorZ = -hr;
				if (++g_holeCursorY > vr) g_holeCursorY = -vr;
			}
		}
	}
	// lo que quedo fuera del barrido ya no se revisa: se saca
	float maxDistance = (float)holeEspDistance;
	for (auto it = g_holes.begin(); it != g_holes.end();) {
		const HoleEntry& h = it->second;
		if (abs(h.x - cx) > hr + 1 || abs(h.z - cz) > hr + 1 || abs(h.y - cy) > vr + 1) {
			it = g_holes.erase(it);
			continue;
		}
		float dx = h.x + 0.5f - feet.x, dy = h.y - feet.y, dz = h.z + 0.5f - feet.z;
		if (dx * dx + dy * dy + dz * dz <= maxDistance * maxDistance) {
			glm::vec3 lo((float)h.x, (float)h.y, (float)h.z);
			glm::vec3 hi(lo.x + (h.shape == 1 ? 2.0f : 1.0f), lo.y + holeEspHeight, lo.z + (h.shape == 2 ? 2.0f : 1.0f));
			out.push_back({lo, hi, h.type});
		}
		++it;
	}
}

static void HoleEspReset() {
	g_holes.clear();
	g_holeKinds.clear();
	g_holeCursorX = g_holeCursorY = g_holeCursorZ = 0;
}

// ---------------------------------------------------------------------------
// AllESP: reglas de bloques
// ---------------------------------------------------------------------------
enum AllEspCategory : uint8_t {
	AE_STORAGE, AE_UTILITY, AE_SPAWNER, AE_PORTAL, AE_ORE, AE_VALUABLE, AE_NETHER, AE_REDSTONE, AE_LIGHT, AE_NATURE, AE_WORLD, AE_CATEGORIES
};
static const StrId kAllEspCategoryNames[AE_CATEGORIES] = {
	S_CatStorage, S_CatUtility, S_CatSpawner, S_CatPortal, S_CatOre, S_CatValuable, S_CatNether, S_CatRedstone, S_CatLight, S_CatNature, S_CatWorld,
};

// `match`: nombres de bloque (lo que va despues de "tile.") separados por '|';
// con '~' delante alcanza con que el nombre lo contenga. Colores de AllESP.cpp
// (los muy oscuros, aclarados para que se vean sobre el overlay).
// Los nombres y los patrones se comparan sin mayusculas ni '_' (ver
// AllEspNormalize): varios bloques siguen con el nombre viejo en camelCase,
// como "shulkerBoxLime" o "seaLantern".
struct AllEspRule {
	const char* id;  // clave en la config
	uint8_t category;
	const char* es;
	const char* en;
	const char* match;
	ImU32 color;
};

static const AllEspRule kAllEspRules[] = {
	{"chest", AE_STORAGE, "Cofre", "Chest", "chest", IM_COL32(255, 165, 0, 255)},
	{"trapped_chest", AE_STORAGE, "Cofre trampa", "Trapped chest", "trapped_chest", IM_COL32(255, 100, 0, 255)},
	{"ender_chest", AE_STORAGE, "Cofre de ender", "Ender chest", "ender_chest", IM_COL32(200, 0, 200, 255)},
	{"shulker_box", AE_STORAGE, "Cajas de shulker", "Shulker boxes", "~shulker_box", IM_COL32(170, 60, 200, 255)},
	{"barrel", AE_STORAGE, "Barril", "Barrel", "barrel", IM_COL32(155, 75, 0, 255)},
	{"hopper", AE_STORAGE, "Tolva", "Hopper", "hopper", IM_COL32(128, 128, 128, 255)},

	{"furnace", AE_UTILITY, "Horno", "Furnace", "furnace|lit_furnace", IM_COL32(110, 110, 110, 255)},
	{"blast_furnace", AE_UTILITY, "Alto horno", "Blast furnace", "blast_furnace|lit_blast_furnace", IM_COL32(100, 100, 120, 255)},
	{"smoker", AE_UTILITY, "Ahumador", "Smoker", "smoker|lit_smoker", IM_COL32(120, 100, 90, 255)},
	{"brewing_stand", AE_UTILITY, "Soporte para pociones", "Brewing stand", "brewing_stand", IM_COL32(255, 200, 0, 255)},
	{"enchanting_table", AE_UTILITY, "Mesa de encantamientos", "Enchanting table", "enchanting_table", IM_COL32(130, 40, 220, 255)},
	{"crafting_table", AE_UTILITY, "Mesa de trabajo", "Crafting table", "crafting_table", IM_COL32(170, 110, 60, 255)},
	{"anvil", AE_UTILITY, "Yunque", "Anvil", "~anvil", IM_COL32(120, 120, 120, 255)},
	{"beacon", AE_UTILITY, "Faro", "Beacon", "beacon", IM_COL32(0, 255, 255, 255)},
	{"bed", AE_UTILITY, "Cama", "Bed", "bed", IM_COL32(255, 50, 50, 255)},
	{"bell", AE_UTILITY, "Campana", "Bell", "bell", IM_COL32(255, 215, 0, 255)},
	{"lectern", AE_UTILITY, "Atril", "Lectern", "lectern", IM_COL32(170, 120, 60, 255)},
	{"jukebox", AE_UTILITY, "Tocadiscos", "Jukebox", "jukebox", IM_COL32(170, 90, 40, 255)},
	{"sign", AE_UTILITY, "Carteles", "Signs", "~sign", IM_COL32(190, 140, 80, 255)},
	{"campfire", AE_UTILITY, "Fogatas", "Campfires", "campfire|soul_campfire", IM_COL32(255, 140, 0, 255)},
	{"cauldron", AE_UTILITY, "Caldero", "Cauldron", "~cauldron", IM_COL32(110, 110, 110, 255)},
	{"grindstone", AE_UTILITY, "Afiladora", "Grindstone", "grindstone", IM_COL32(150, 150, 150, 255)},
	{"stonecutter", AE_UTILITY, "Cortapiedras", "Stonecutter", "stonecutter_block|stonecutter", IM_COL32(160, 160, 160, 255)},
	{"smithing_table", AE_UTILITY, "Mesa de herrería", "Smithing table", "smithing_table", IM_COL32(90, 90, 110, 255)},
	{"loom", AE_UTILITY, "Telar", "Loom", "loom", IM_COL32(180, 150, 100, 255)},
	{"cartography_table", AE_UTILITY, "Mesa de cartografía", "Cartography table", "cartography_table", IM_COL32(160, 120, 70, 255)},
	{"fletching_table", AE_UTILITY, "Mesa de flechas", "Fletching table", "fletching_table", IM_COL32(180, 150, 90, 255)},
	{"conduit", AE_UTILITY, "Canalizador", "Conduit", "conduit", IM_COL32(0, 200, 200, 255)},
	{"cake", AE_UTILITY, "Pastel", "Cake", "cake", IM_COL32(255, 200, 200, 255)},
	{"command_block", AE_UTILITY, "Bloques de comandos", "Command blocks", "~command_block", IM_COL32(255, 100, 0, 255)},
	{"structure_block", AE_UTILITY, "Bloque estructural", "Structure block", "structure_block", IM_COL32(170, 60, 170, 255)},

	{"mob_spawner", AE_SPAWNER, "Generador de mobs", "Monster spawner", "mob_spawner", IM_COL32(80, 80, 255, 255)},
	{"trial_spawner", AE_SPAWNER, "Generador de desafío", "Trial spawner", "trial_spawner", IM_COL32(200, 100, 0, 255)},
	{"vault", AE_SPAWNER, "Bóveda", "Vault", "vault", IM_COL32(200, 110, 30, 255)},

	{"obsidian", AE_PORTAL, "Obsidiana", "Obsidian", "obsidian", IM_COL32(110, 50, 190, 255)},
	{"crying_obsidian", AE_PORTAL, "Obsidiana llorosa", "Crying obsidian", "crying_obsidian", IM_COL32(150, 60, 230, 255)},
	{"respawn_anchor", AE_PORTAL, "Nexo de reaparición", "Respawn anchor", "respawn_anchor", IM_COL32(130, 30, 190, 255)},
	{"portal", AE_PORTAL, "Portal del Nether", "Nether portal", "portal", IM_COL32(140, 40, 255, 255)},
	{"end_portal_frame", AE_PORTAL, "Marco del portal del End", "End portal frame", "end_portal_frame", IM_COL32(40, 160, 140, 255)},
	{"end_portal", AE_PORTAL, "Portal del End", "End portal", "end_portal", IM_COL32(30, 120, 120, 255)},
	{"end_gateway", AE_PORTAL, "Acceso al End", "End gateway", "end_gateway", IM_COL32(110, 50, 160, 255)},
	{"lodestone", AE_PORTAL, "Magnetita", "Lodestone", "lodestone", IM_COL32(170, 170, 170, 255)},

	{"diamond_ore", AE_ORE, "Diamante", "Diamond", "diamond_ore|deepslate_diamond_ore", IM_COL32(0, 255, 255, 255)},
	{"emerald_ore", AE_ORE, "Esmeralda", "Emerald", "emerald_ore|deepslate_emerald_ore", IM_COL32(0, 255, 0, 255)},
	{"gold_ore", AE_ORE, "Oro", "Gold", "gold_ore|deepslate_gold_ore", IM_COL32(255, 215, 0, 255)},
	{"iron_ore", AE_ORE, "Hierro", "Iron", "iron_ore|deepslate_iron_ore", IM_COL32(210, 180, 140, 255)},
	{"lapis_ore", AE_ORE, "Lapislázuli", "Lapis", "lapis_ore|deepslate_lapis_ore", IM_COL32(40, 70, 255, 255)},
	{"redstone_ore", AE_ORE, "Redstone", "Redstone", "~redstone_ore", IM_COL32(255, 0, 0, 255)},
	{"coal_ore", AE_ORE, "Carbón", "Coal", "coal_ore|deepslate_coal_ore", IM_COL32(90, 90, 90, 255)},
	{"copper_ore", AE_ORE, "Cobre", "Copper", "copper_ore|deepslate_copper_ore", IM_COL32(184, 115, 51, 255)},
	{"amethyst", AE_ORE, "Amatista", "Amethyst", "amethyst_cluster|~amethyst_bud", IM_COL32(170, 0, 255, 255)},
	{"budding_amethyst", AE_ORE, "Amatista brotante", "Budding amethyst", "budding_amethyst", IM_COL32(190, 70, 255, 255)},

	{"diamond_block", AE_VALUABLE, "Bloque de diamante", "Diamond block", "diamond_block", IM_COL32(0, 255, 255, 255)},
	{"emerald_block", AE_VALUABLE, "Bloque de esmeralda", "Emerald block", "emerald_block", IM_COL32(0, 255, 0, 255)},
	{"gold_block", AE_VALUABLE, "Bloque de oro", "Gold block", "gold_block", IM_COL32(255, 215, 0, 255)},
	{"iron_block", AE_VALUABLE, "Bloque de hierro", "Iron block", "iron_block", IM_COL32(220, 220, 220, 255)},
	{"netherite_block", AE_VALUABLE, "Bloque de netherita", "Netherite block", "netherite_block", IM_COL32(110, 90, 90, 255)},
	{"lapis_block", AE_VALUABLE, "Bloque de lapislázuli", "Lapis block", "lapis_block", IM_COL32(40, 70, 255, 255)},

	{"ancient_debris", AE_NETHER, "Escombros ancestrales", "Ancient debris", "ancient_debris", IM_COL32(170, 90, 40, 255)},
	{"nether_gold_ore", AE_NETHER, "Oro del Nether", "Nether gold ore", "nether_gold_ore", IM_COL32(255, 200, 0, 255)},
	{"quartz_ore", AE_NETHER, "Cuarzo", "Quartz ore", "quartz_ore", IM_COL32(230, 230, 230, 255)},
	{"gilded_blackstone", AE_NETHER, "Piedra negra dorada", "Gilded blackstone", "gilded_blackstone", IM_COL32(200, 170, 50, 255)},
	{"magma", AE_NETHER, "Bloque de magma", "Magma block", "magma", IM_COL32(220, 90, 0, 255)},
	{"soul_sand", AE_NETHER, "Arena de almas", "Soul sand", "soul_sand", IM_COL32(130, 100, 70, 255)},
	{"nether_wart", AE_NETHER, "Verruga del Nether", "Nether wart", "nether_wart", IM_COL32(180, 20, 20, 255)},

	{"tnt", AE_REDSTONE, "TNT", "TNT", "tnt", IM_COL32(255, 0, 0, 255)},
	{"dispenser", AE_REDSTONE, "Dispensador", "Dispenser", "dispenser", IM_COL32(130, 130, 130, 255)},
	{"dropper", AE_REDSTONE, "Soltador", "Dropper", "dropper", IM_COL32(120, 120, 120, 255)},
	{"observer", AE_REDSTONE, "Observador", "Observer", "observer", IM_COL32(130, 130, 130, 255)},
	{"piston", AE_REDSTONE, "Pistones", "Pistons", "piston|sticky_piston", IM_COL32(160, 160, 70, 255)},
	{"redstone_block", AE_REDSTONE, "Bloque de redstone", "Redstone block", "redstone_block", IM_COL32(220, 0, 0, 255)},
	{"redstone_wire", AE_REDSTONE, "Polvo de redstone", "Redstone dust", "redstone_wire", IM_COL32(200, 0, 0, 255)},
	{"redstone_torch", AE_REDSTONE, "Antorcha de redstone", "Redstone torch", "redstone_torch|unlit_redstone_torch", IM_COL32(200, 30, 30, 255)},
	{"repeater", AE_REDSTONE, "Repetidor", "Repeater", "unpowered_repeater|powered_repeater", IM_COL32(190, 40, 40, 255)},
	{"comparator", AE_REDSTONE, "Comparador", "Comparator", "unpowered_comparator|powered_comparator", IM_COL32(180, 50, 50, 255)},
	{"redstone_lamp", AE_REDSTONE, "Lámpara de redstone", "Redstone lamp", "redstone_lamp|lit_redstone_lamp", IM_COL32(220, 160, 0, 255)},
	{"lever", AE_REDSTONE, "Palanca", "Lever", "lever", IM_COL32(150, 130, 100, 255)},
	{"button", AE_REDSTONE, "Botones", "Buttons", "~button", IM_COL32(160, 160, 160, 255)},
	{"pressure_plate", AE_REDSTONE, "Placas de presión", "Pressure plates", "~pressure_plate", IM_COL32(150, 150, 150, 255)},
	{"target", AE_REDSTONE, "Diana", "Target", "target", IM_COL32(220, 60, 60, 255)},
	{"daylight_detector", AE_REDSTONE, "Sensor de luz solar", "Daylight detector", "daylight_detector|daylight_detector_inverted", IM_COL32(210, 190, 110, 255)},
	{"noteblock", AE_REDSTONE, "Bloque musical", "Note block", "noteblock", IM_COL32(170, 90, 40, 255)},
	{"tripwire_hook", AE_REDSTONE, "Gancho de cuerda", "Tripwire hook", "tripwire_hook", IM_COL32(170, 170, 170, 255)},
	{"sculk_sensor", AE_REDSTONE, "Sensores de sculk", "Sculk sensors", "sculk_sensor|calibrated_sculk_sensor", IM_COL32(0, 140, 170, 255)},
	{"sculk_shrieker", AE_REDSTONE, "Chillador de sculk", "Sculk shrieker", "sculk_shrieker", IM_COL32(0, 160, 190, 255)},
	{"sculk_catalyst", AE_REDSTONE, "Catalizador de sculk", "Sculk catalyst", "sculk_catalyst", IM_COL32(0, 120, 150, 255)},

	{"glowstone", AE_LIGHT, "Piedra luminosa", "Glowstone", "glowstone", IM_COL32(255, 255, 100, 255)},
	{"sea_lantern", AE_LIGHT, "Linterna marina", "Sea lantern", "sea_lantern", IM_COL32(150, 220, 255, 255)},
	{"shroomlight", AE_LIGHT, "Brillongo", "Shroomlight", "shroomlight", IM_COL32(255, 180, 50, 255)},
	{"froglight", AE_LIGHT, "Ranaluces", "Froglights", "~froglight", IM_COL32(200, 255, 150, 255)},
	{"end_rod", AE_LIGHT, "Vara del End", "End rod", "end_rod", IM_COL32(255, 255, 200, 255)},
	{"torch", AE_LIGHT, "Antorchas", "Torches", "torch|soul_torch|copper_torch", IM_COL32(255, 200, 50, 255)},
	{"lantern", AE_LIGHT, "Faroles", "Lanterns", "lantern|soul_lantern", IM_COL32(255, 180, 50, 255)},
	{"candle", AE_LIGHT, "Velas", "Candles", "~candle", IM_COL32(255, 220, 150, 255)},
	{"jack_o_lantern", AE_LIGHT, "Calabaza iluminada", "Jack o'lantern", "lit_pumpkin", IM_COL32(255, 160, 0, 255)},

	{"bee_nest", AE_NATURE, "Panales", "Bee nests and hives", "bee_nest|beehive", IM_COL32(255, 200, 50, 255)},
	{"cactus", AE_NATURE, "Cactus", "Cactus", "cactus", IM_COL32(0, 170, 0, 255)},
	{"sugar_cane", AE_NATURE, "Caña de azúcar", "Sugar cane", "reeds|sugar_cane", IM_COL32(100, 200, 50, 255)},
	{"bamboo", AE_NATURE, "Bambú", "Bamboo", "bamboo", IM_COL32(80, 180, 50, 255)},
	{"chorus", AE_NATURE, "Coro", "Chorus", "chorus_flower|chorus_plant", IM_COL32(200, 100, 255, 255)},
	{"sweet_berry", AE_NATURE, "Arbusto de bayas", "Sweet berry bush", "sweet_berry_bush", IM_COL32(220, 50, 50, 255)},
	{"moss_block", AE_NATURE, "Bloque de musgo", "Moss block", "moss_block", IM_COL32(70, 170, 70, 255)},
	{"dripstone", AE_NATURE, "Espeleotema", "Dripstone", "dripstone_block|pointed_dripstone", IM_COL32(170, 140, 100, 255)},
	{"sponge", AE_NATURE, "Esponjas", "Sponges", "sponge|wet_sponge", IM_COL32(255, 255, 0, 255)},

	{"water", AE_WORLD, "Agua", "Water", "water|flowing_water", IM_COL32(0, 110, 255, 255)},
	{"lava", AE_WORLD, "Lava", "Lava", "lava|flowing_lava", IM_COL32(255, 90, 0, 255)},
};
static const int kAllEspRuleCount = (int)IM_ARRAYSIZE(kAllEspRules);

struct AllEspMatcher {
	std::string pattern;
	bool contains;
	ImU32 color;
};

struct AllEspBlock {
	int x, y, z;
	ImU32 color;
};

static std::vector<AllEspMatcher> g_allEspMatchers;
static std::unordered_map<BlockType*, ImU32> g_allEspTypeColor;  // 0 = no se marca
static std::unordered_map<uint64_t, AllEspBlock> g_allEspBlocks;
static uint64_t g_allEspFilterHash = 0;
static int g_allEspFilterTick = 0;
static int g_allEspCursorX = 0, g_allEspCursorY = 0, g_allEspCursorZ = 0;
static vec3_ti g_allEspCenter = {0, 0, 0};  // centro del barrido actual
static bool g_allEspCenterValid = false;

// "shulkerBoxLime" -> "shulkerboxlime", "shulker_box" -> "shulkerbox"
static std::string AllEspNormalize(const char* begin, const char* end) {
	std::string out;
	for (const char* p = begin; p < end; p++) {
		if (*p != '_') out.push_back((char)tolower((unsigned char)*p));
	}
	return out;
}

static uint64_t AllEspHash(uint64_t h, const std::string& s) {
	for (unsigned char c : s) {
		h ^= c;
		h *= 1099511628211ull;
	}
	return (h ^ 0xFF) * 1099511628211ull;  // separador entre cadenas
}

// Color estable por texto (FNV-1a), como los de la lista propia del original.
static ImU32 AllEspTokenColor(const std::string& token) {
	uint32_t h = 2166136261u;
	for (unsigned char c : token) {
		h ^= c;
		h *= 16777619u;
	}
	return IM_COL32(80 + (h & 0x7F), 80 + ((h >> 8) & 0x7F), 80 + ((h >> 16) & 0x7F), 255);
}

// "dark oak, Sign" -> {"dark_oak", "sign"}
static std::vector<std::string> AllEspParseList(const std::string& src) {
	std::vector<std::string> out;
	std::string cur;
	auto flush = [&]() {
		while (!cur.empty() && cur.back() == '_') cur.pop_back();
		if (!cur.empty()) out.push_back(cur);
		cur.clear();
	};
	for (char raw : src) {
		if (raw == ',' || raw == ';' || raw == '\n') {
			flush();
			continue;
		}
		char c = (char)tolower((unsigned char)raw);
		if (c == ' ' || c == '\t') {
			if (cur.empty()) continue;
			c = '_';
		}
		cur.push_back(c);
	}
	flush();
	return out;
}

static void AllEspResetScan() {
	g_allEspCursorX = g_allEspCursorZ = -allEspRadius;
	g_allEspCursorY = -allEspYRange;
}

// Cada 10 ticks mira si cambiaron las reglas o la lista propia (las cambian
// el menu, el dialogo de texto o una config); si cambiaron, se rearma todo.
static void AllEspUpdateFilter() {
	if (g_allEspFilterHash && ++g_allEspFilterTick < 10) return;
	g_allEspFilterTick = 0;
	std::vector<std::string> selected;
	std::string custom;
	{
		std::lock_guard<std::mutex> lock(g_textMutex);
		selected = allEspSelected;
		custom = allEspCustom;
	}
	uint64_t h = 1469598103934665603ull;
	for (const std::string& id : selected) h = AllEspHash(h, id);
	h = AllEspHash(h, custom);
	if (h == g_allEspFilterHash) return;
	g_allEspFilterHash = h;

	g_allEspMatchers.clear();
	for (const AllEspRule& rule : kAllEspRules) {
		if (std::find(selected.begin(), selected.end(), rule.id) == selected.end()) continue;
		const char* p = rule.match;
		while (*p) {
			const char* end = strchr(p, '|');
			if (!end) end = p + strlen(p);
			bool contains = *p == '~';
			std::string pattern = AllEspNormalize(p + (contains ? 1 : 0), end);
			if (!pattern.empty()) g_allEspMatchers.push_back({pattern, contains, rule.color});
			p = *end ? end + 1 : end;
		}
	}
	for (const std::string& token : AllEspParseList(custom)) {
		std::string pattern = AllEspNormalize(token.data(), token.data() + token.size());
		if (!pattern.empty()) g_allEspMatchers.push_back({pattern, true, AllEspTokenColor(token)});
	}
	g_allEspTypeColor.clear();
	g_allEspBlocks.clear();
	AllEspResetScan();
}

static ImU32 AllEspColorOf(Block* block) {
	BlockType* type = block->getBlockTypeClassCustom();
	if (!type) return 0;
	auto it = g_allEspTypeColor.find(type);
	if (it != g_allEspTypeColor.end()) return it->second;
	// nombre tras el ultimo '.' o ':' ("tile.chest" -> "chest"), como AcBlockIs
	const std::string& full = *(const std::string*)((char*)type + 8);
	size_t cut = full.find_last_of(".:");
	std::string name = AllEspNormalize(full.c_str() + (cut == std::string::npos ? 0 : cut + 1), full.c_str() + full.size());
	ImU32 color = 0;
	for (const AllEspMatcher& m : g_allEspMatchers) {
		if (m.contains ? name.find(m.pattern) != std::string::npos : m.pattern == name) {
			color = m.color;
			break;
		}
	}
	g_allEspTypeColor.emplace(type, color);
	return color;
}

static void AllEspScanBlocks(BlockSource* region, const vec3_t& feet, const vec3_t& eyes, std::vector<EspBox>& out) {
	int r = allEspRadius, yr = allEspYRange;
	vec3_ti center = {(int)floorf(feet.x), (int)floorf(feet.y + 0.5f), (int)floorf(feet.z)};
	// al alejarse mucho del centro del barrido se empieza de nuevo desde el
	// jugador; lo ya encontrado se conserva
	if (!g_allEspCenterValid || abs(center.x - g_allEspCenter.x) > ImMax(16, r / 4) || abs(center.z - g_allEspCenter.z) > ImMax(16, r / 4) ||
	    abs(center.y - g_allEspCenter.y) > ImMax(8, yr / 8) || abs(g_allEspCursorX) > r || abs(g_allEspCursorZ) > r || abs(g_allEspCursorY) > yr) {
		g_allEspCenter = center;
		g_allEspCenterValid = true;
		AllEspResetScan();
	}
	if (!g_allEspMatchers.empty()) {
		for (int i = 0; i < allEspBudget; i++) {
			int x = g_allEspCenter.x + g_allEspCursorX, y = g_allEspCenter.y + g_allEspCursorY, z = g_allEspCenter.z + g_allEspCursorZ;
			if (y >= -64 && y < 320) {
				Block* block = AcBlockAt(region, x, y, z);
				ImU32 color = AcIsAir(block) ? 0 : AllEspColorOf(block);
				uint64_t key = OreKey(x, y, z);
				if (color) g_allEspBlocks[key] = {x, y, z, color};
				else if (!g_allEspBlocks.empty()) g_allEspBlocks.erase(key);
			}
			if (++g_allEspCursorX > r) {
				g_allEspCursorX = -r;
				if (++g_allEspCursorZ > r) {
					g_allEspCursorZ = -r;
					if (++g_allEspCursorY > yr) g_allEspCursorY = -yr;
				}
			}
		}
	}
	// fuera del rango se saca; lo demas, de lo mas cercano a lo mas lejano
	struct Candidate {
		float distance;
		const AllEspBlock* block;
	};
	std::vector<Candidate> candidates;
	candidates.reserve(g_allEspBlocks.size());
	for (auto it = g_allEspBlocks.begin(); it != g_allEspBlocks.end();) {
		const AllEspBlock& b = it->second;
		if (abs(b.x - center.x) > r || abs(b.z - center.z) > r || abs(b.y - center.y) > yr) {
			it = g_allEspBlocks.erase(it);
			continue;
		}
		float dx = b.x + 0.5f - eyes.x, dy = b.y + 0.5f - eyes.y, dz = b.z + 0.5f - eyes.z;
		candidates.push_back({dx * dx + dy * dy + dz * dz, &b});
		++it;
	}
	size_t keep = ImMin(candidates.size(), (size_t)allEspMaxBoxes);
	auto closer = [](const Candidate& a, const Candidate& b) { return a.distance < b.distance; };
	if (keep < candidates.size()) std::nth_element(candidates.begin(), candidates.begin() + keep, candidates.end(), closer);
	for (size_t i = 0; i < keep; i++) {
		const AllEspBlock& b = *candidates[i].block;
		glm::vec3 lo((float)b.x, (float)b.y, (float)b.z);
		out.push_back({lo, lo + glm::vec3(1.0f), b.color});
	}
}

// ActorType del juego: los mobs llevan la marca 0x100; el resto se mira por el
// byte bajo (vagonetas y botes vienen en varias variantes).
static ImU32 AllEspEntityColor(int type) {
	if (type == 319) return allEspPlayers ? IM_COL32(255, 50, 50, 255) : 0;
	if (type & 0x100) return allEspMobs ? IM_COL32(100, 200, 255, 255) : 0;
	switch (type & 0xFF) {
		case 64: return allEspItems ? IM_COL32(255, 255, 100, 255) : 0;
		case 69: return allEspXp ? IM_COL32(100, 255, 100, 255) : 0;
		case 71: return allEspCrystals ? IM_COL32(255, 0, 255, 255) : 0;
		case 65: return allEspTnt ? IM_COL32(255, 0, 0, 255) : 0;
		case 90: case 218: return allEspBoats ? IM_COL32(170, 110, 60, 255) : 0;
		case 84: case 96: case 97: case 98: case 100: return allEspMinecarts ? IM_COL32(170, 170, 170, 255) : 0;
	}
	return 0;
}

static void AllEspCollectEntities(const std::vector<EntityStruct>& entities, const vec3_t& eyes, std::vector<EspBox>& out) {
	float maxDistance = (float)allEspRadius * 1.5f;
	for (const EntityStruct& e : entities) {
		ImU32 color = AllEspEntityColor(e.typeId);
		if (!color) continue;
		float dx = e.position.x - eyes.x, dy = e.position.y - eyes.y, dz = e.position.z - eyes.z;
		if (dx * dx + dy * dy + dz * dz > maxDistance * maxDistance) continue;
		// la posicion de un jugador es la de sus ojos; la del resto, los pies
		float width = ImMax(e.hitBox.x, 0.2f), height = ImMax(e.hitBox.y, 0.2f);
		float feetY = e.typeId == 319 ? e.position.y - 1.62f : e.position.y;
		glm::vec3 lo(e.position.x - width * 0.5f, feetY, e.position.z - width * 0.5f);
		out.push_back({lo, lo + glm::vec3(width, height, width), color});
	}
}

static void AllEspReset() {
	g_allEspMatchers.clear();
	g_allEspTypeColor.clear();
	g_allEspBlocks.clear();
	g_allEspFilterHash = 0;
	g_allEspCenterValid = false;
}

// ---------------------------------------------------------------------------
// Hilo del juego
// ---------------------------------------------------------------------------

// Al salir del mundo (InMainMenu).
void WorldEspReset() {
	HoleEspReset();
	AllEspReset();
	std::lock_guard<std::mutex> lock(g_worldMutex);
	g_worldEspShared = WorldEspSnapshot();
}

// Desde NormalTick, con las entidades del tick ya leidas.
void WorldEspOnNormalTick(LocalPlayer* lp, BlockSource* region, const std::vector<EntityStruct>& entities) {
	WorldEspSnapshot snap;
	if (lp && region && !panic) {
		vec3_t eyes = *lp->getPosition();
		vec3_t feet = {eyes.x, eyes.y - 1.62f, eyes.z};
		if (holeEsp) HoleEspTick(region, feet, snap.holes);
		else if (!g_holes.empty()) HoleEspReset();
		if (allEsp) {
			AllEspUpdateFilter();
			AllEspScanBlocks(region, feet, eyes, snap.blocks);
			AllEspCollectEntities(entities, eyes, snap.entities);
			snap.found = (int)g_allEspBlocks.size();
		} else if (g_allEspFilterHash) {
			AllEspReset();
		}
	}
	std::lock_guard<std::mutex> lock(g_worldMutex);
	g_worldEspShared = std::move(snap);
}

// ---------------------------------------------------------------------------
// Overlay
// ---------------------------------------------------------------------------
static void RenderHoles(ImDrawList* dl) {
	float thickness = 1.5f * scaleGlobal;
	for (const HoleBox& h : g_worldEsp.holes) {
		const float* rgb = h.type == HOLE_BEDROCK ? holeBedrockColor : (h.type == HOLE_OBSIDIAN ? holeObsidianColor : holeMixedColor);
		ImVec4 bottom(rgb[0], rgb[1], rgb[2], holeEspOpacity), top(rgb[0], rgb[1], rgb[2], 0.0f);
		glm::vec3 c[8];
		GatyoBoxCorners(h.lo, h.hi, c);
		if (holeEspFill) {
			// piso lleno y costados que se desvanecen hacia arriba (drawBox3dGradient2)
			GatyoFillPolygon3D(dl, g_view, c, 4, GatyoU32(bottom));
			static const int sides[4][4] = {{0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}};
			const ImVec4 colors[4] = {bottom, bottom, top, top};
			for (const auto& s : sides) {
				glm::vec3 face[4] = {c[s[0]], c[s[1]], c[s[2]], c[s[3]]};
				GatyoFillPolygon3DColors(dl, g_view, face, colors, 4);
			}
		}
		if (holeEspOutline) {
			ImU32 line = GatyoU32(ImVec4(rgb[0], rgb[1], rgb[2], 0.9f));
			for (int i = 0; i < 4; i++) GatyoLine3D(dl, g_view, c[i], c[(i + 1) % 4], line, thickness);
		}
	}
}

static void RenderEspBoxes(ImDrawList* dl, const std::vector<EspBox>& boxes) {
	bool box = allEspMode != 1, tracer = allEspMode != 0;
	float thickness = 1.5f * scaleGlobal;
	ImVec2 origin(screenWidth * 0.5f, screenHeight * 0.5f);
	for (const EspBox& b : boxes) {
		ImU32 line = (b.color & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, 220);
		if (box) {
			ImU32 fill = allEspOpacity > 0.01f ? (b.color & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, (int)(allEspOpacity * 255.0f)) : 0;
			GatyoBox3D(dl, g_view, b.lo, b.hi, line, thickness, fill);
		}
		if (tracer) {
			ImVec2 end;
			if (GatyoWorldToScreen(g_view, (b.lo + b.hi) * 0.5f, end)) dl->AddLine(origin, end, line, thickness);
		}
	}
}

void RenderWorldEsp(ImDrawList* dl) {
	if (!holeEsp && !allEsp) return;
	{
		std::lock_guard<std::mutex> lock(g_worldMutex);
		g_worldEsp = g_worldEspShared;
	}
	if (holeEsp) RenderHoles(dl);
	if (allEsp) {
		RenderEspBoxes(dl, g_worldEsp.blocks);
		RenderEspBoxes(dl, g_worldEsp.entities);
	}
}

// ---------------------------------------------------------------------------
// Ajustes. `narrow` pone cada control en su linea, para las ventanas del
// ClickGUI.
// ---------------------------------------------------------------------------
void DrawHoleEspSettings(float width, bool narrow) {
	ImGui::PushItemWidth(width);
	ModToggle(MOD_holeEspFill);
	if (!narrow) ImGui::SameLine();
	ModToggle(MOD_holeEspOutline);
	auto slider = [&](StrId label, const char* id, int* value, int lo, int hi) {
		if (narrow) MutedText(T(label));
		ImGui::SliderInt(narrow ? id : TL(label), value, lo, hi);
	};
	slider(S_HoleRadiusH, "##holerh", &holeEspRadiusH, 1, 20);
	if (!narrow) ImGui::SameLine();
	slider(S_HoleRadiusV, "##holerv", &holeEspRadiusV, 1, 10);
	slider(S_HoleDistance, "##holedist", &holeEspDistance, 10, 100);
	if (narrow) MutedText(T(S_HoleHeight));
	ImGui::SliderFloat(narrow ? "##holeh" : TL(S_HoleHeight), &holeEspHeight, 0.05f, 1.0f, "%.2f");
	if (!narrow) ImGui::SameLine();
	if (narrow) MutedText(T(S_Opacity));
	ImGui::SliderFloat(narrow ? "##holeop" : TL(S_Opacity), &holeEspOpacity, 0.05f, 1.0f, "%.2f");
	ColorEditT(S_HoleBedrock, holeBedrockColor);
	Tip(S_TipHoleColors);
	if (!narrow) ImGui::SameLine();
	ColorEditT(S_HoleObsidian, holeObsidianColor);
	if (!narrow) ImGui::SameLine();
	ColorEditT(S_HoleMixed, holeMixedColor);
	ImGui::PopItemWidth();
}

static std::string g_allEspListFilter;  // lo escribe el dialogo de texto (g_textMutex)

static bool AllEspContainsNoCase(const char* text, const std::string& needle) {
	if (needle.empty()) return true;
	std::string hay(text);
	for (char& c : hay) c = (char)tolower((unsigned char)c);
	return hay.find(needle) != std::string::npos;
}

void DrawAllEspSettings(float width, bool narrow) {
	ImGui::PushItemWidth(width);
	static const StrId modes[] = {S_AllEspBox, S_AllEspTracer, S_AllEspBoth};
	if (narrow) MutedText(T(S_AllEspRender));
	ComboT(narrow ? "##aemode" : TL(S_AllEspRender), &allEspMode, modes, IM_ARRAYSIZE(modes));
	if (allEspMode != 1) {
		if (!narrow) ImGui::SameLine();
		if (narrow) MutedText(T(S_Opacity));
		ImGui::SliderFloat(narrow ? "##aeop" : TL(S_Opacity), &allEspOpacity, 0.0f, 1.0f, "%.2f");
	}
	auto slider = [&](StrId label, const char* id, int* value, int lo, int hi, StrId tip) {
		if (narrow) MutedText(T(label));
		ImGui::SliderInt(narrow ? id : TL(label), value, lo, hi);
		if (tip != S_COUNT) Tip(tip);
	};
	slider(S_AllEspRadius, "##aeradius", &allEspRadius, 16, 128, S_COUNT);
	if (!narrow) ImGui::SameLine();
	slider(S_AllEspYRange, "##aeyrange", &allEspYRange, 8, 128, S_COUNT);
	slider(S_AllEspBudget, "##aebudget", &allEspBudget, 1024, 32768, S_TipAllEspBudget);
	if (!narrow) ImGui::SameLine();
	slider(S_AllEspMaxBoxes, "##aemax", &allEspMaxBoxes, 50, 2000, S_TipAllEspMaxBoxes);
	MutedText(TF(S_AllEspFound, g_worldEsp.found).c_str());

	SectionTitle(S_SectionAllEspEntities);
	static const int entityMods[] = {
		MOD_allEspPlayers, MOD_allEspMobs, MOD_allEspItems, MOD_allEspXp, MOD_allEspCrystals, MOD_allEspTnt, MOD_allEspBoats, MOD_allEspMinecarts,
	};
	for (int i = 0; i < IM_ARRAYSIZE(entityMods); i++) {
		if (!narrow && i % 3 != 0) ImGui::SameLine();
		ModToggle(entityMods[i]);
	}

	SectionTitle(S_SectionAllEspBlocks);
	ChatTextField(S_AllEspCustom, &allEspCustom, width);
	Tip(S_TipAllEspCustom);
	ChatTextField(S_AllEspFilter, &g_allEspListFilter, width);
	std::string filter;
	{
		std::lock_guard<std::mutex> lock(g_textMutex);
		filter = g_allEspListFilter;
	}
	for (char& c : filter) c = (char)tolower((unsigned char)c);
	MutedText(TF(S_AllEspSelectedCount, (int)allEspSelected.size()).c_str());
	if (!allEspSelected.empty()) {
		if (!narrow) ImGui::SameLine();
		if (ImGui::Button(TL(S_AllEspClear))) {
			std::lock_guard<std::mutex> lock(g_textMutex);
			allEspSelected.clear();
		}
	}

	float column = ImGui::GetContentRegionAvail().x / 3.0f;
	for (int category = 0; category < AE_CATEGORIES; category++) {
		bool titled = false;
		int shown = 0;
		for (const AllEspRule& rule : kAllEspRules) {
			if (rule.category != category) continue;
			const char* label = uiLang == 1 ? rule.en : rule.es;
			if (!AllEspContainsNoCase(label, filter) && !AllEspContainsNoCase(rule.id, filter)) continue;
			if (!titled) {
				SectionTitle(kAllEspCategoryNames[category]);
				titled = true;
			}
			if (!narrow && shown % 3 != 0) ImGui::SameLine(ImGui::GetStyle().WindowPadding.x + column * (shown % 3));
			shown++;
			auto it = std::find(allEspSelected.begin(), allEspSelected.end(), rule.id);
			bool on = it != allEspSelected.end();
			ImVec4 swatch = ImGui::ColorConvertU32ToFloat4(rule.color);
			ImGui::PushStyleColor(ImGuiCol_CheckMark, swatch);
			char id[96];
			snprintf(id, sizeof(id), "%s##ae_%s", label, rule.id);
			if (ImGui::Checkbox(id, &on)) {
				std::lock_guard<std::mutex> lock(g_textMutex);
				if (on) allEspSelected.push_back(rule.id);
				else allEspSelected.erase(it);
			}
			ImGui::PopStyleColor();
		}
	}
	ImGui::PopItemWidth();
}
