#pragma once
// Ambience y Skybox, portados de GatoClient (Render/Ambience y Render/Skybox) con
// los mismos ajustes. En PC se enganchaban funciones del juego (color del cielo,
// de las nubes y de la niebla, uniforms de material, generador del lightmap y el
// cubemap nativo). En Android esas rutas son otras, asi que:
//
//   - La hora: Dimension::getTimeOfDay (vtable 44, 0xD7ABEBC) solo para la
//     Dimension del cliente, igual que en PC.
//   - El color de la niebla: igual que en PC, en
//     OverworldDimension::getBrightnessDependentFogColor (0x5844748). De ese
//     color salen el fondo (clear) detras del horizonte, el borde del cielo y el
//     FogColor de todos los materiales; antes solo se corregia el uniform y el
//     fondo quedaba con la niebla vanilla. Donde ese hook no corre (Nether, End,
//     niebla de agua) sigue el parche del uniform.
//   - Los demas colores y la distancia de la niebla: a nivel GL, justo antes de
//     cada dibujo del juego se corrigen los uniforms SkyColor, CloudColor y
//     FogAndDistanceControl del programa actual (con la misma cuenta del
//     original). Se recuerda el valor original por uniform para no teñir dos
//     veces lo que el juego no volvio a subir.
//   - La luz: el lightmap (16x16 RGBA) se tiñe cuando el juego lo sube con
//     glTexSubImage2D, con la misma tabla del original (capa Grid).
//   - El Skybox: las seis caras se generan en un hilo (skyboxgen_gatyo.h) y se
//     dibujan en el pase del mundo (worldrender_gatyo.h) a la profundidad del
//     fondo, antes del terreno: solo se ven donde queda cielo. Solo la fuente,
//     la imagen y la calidad regeneran; giro, brillo, saturacion y giros de
//     arriba/abajo se aplican en el shader al dibujar (al moverlos no se
//     regenera nada).

#include <dirent.h>
#include <sys/stat.h>
#include "skyboxgen_gatyo.h"

bool amChangeTime = true;
float amHour = 18.0f, amCycleSpeed = 0.0f;
bool amSkyEnabled = false;
float amSkyColor[4] = {1.0f, 0.502f, 0.361f, 1.0f};
float amSkyMix = 1.0f, amSkyIntensity = 1.0f;
bool amCloudEnabled = false;
float amCloudColor[4] = {1.0f, 0.769f, 0.894f, 1.0f};
float amCloudMix = 1.0f, amCloudIntensity = 1.0f;
bool amFogEnabled = false;
float amFogColor[4] = {1.0f, 0.588f, 0.471f, 1.0f};
float amFogMix = 1.0f, amFogIntensity = 1.0f, amFogDensity = 0.0f;
bool amFogSky = true, amFollowNight = true;
float amSkyLightTint[4] = {1.0f, 0.729f, 0.549f, 1.0f};
float amSkyTintStrength = 0.35f, amSkyLightBrightness = 1.0f;
float amBlockLightTint[4] = {1.0f, 0.588f, 0.275f, 1.0f};
float amBlockTintStrength = 0.0f, amBlockLightBrightness = 1.0f;
float amLightBrightness = 1.0f, amLightContrast = 1.0f, amLightSaturation = 1.0f, amMinLight = 0.0f;

int sbSource = 0, sbImage = 0, sbQuality = 1, sbTopTurns = 0, sbBottomTurns = 0;
float sbRotation = 0.0f, sbBrightness = 1.0f, sbSaturation = 1.0f;
bool sbOnlyOverworld = true, sbMatchFog = true;

static bool AmShowTime() { return amChangeTime; }
static bool AmShowSky() { return amSkyEnabled; }
static bool AmShowCloud() { return amCloudEnabled; }
static bool AmShowFog() { return amFogEnabled; }
static bool AmShowFogSky() { return amFogDensity > 0.0f; }
static bool AmShowNight() { return amSkyEnabled || amCloudEnabled || amFogEnabled; }
static bool SbShowImage() { return sbSource == SkyGen::Image; }

static const MsItem kAmbienceItems[] = {
	MsBool("amChangeTime", &amChangeTime, "Cambiar hora|Change time", "Fija la hora solo para ti (el servidor no se entera).|Sets the time only for you (the server doesn't know)."),
	MsFloat("amHour", &amHour, 0.0f, 24.0f, "%.1f", "Hora|Hour", "0 = medianoche, 6 = amanecer, 12 = mediodía, 18 = atardecer.|0 = midnight, 6 = sunrise, 12 = noon, 18 = sunset.", AmShowTime),
	MsFloat("amCycleSpeed", &amCycleSpeed, 0.0f, 1000.0f, "%.0f", "Velocidad del ciclo|Cycle speed", "0 = hora quieta, 1 = velocidad normal, 1000 = un día en ~1 s.|0 = fixed time, 1 = normal speed, 1000 = a day in ~1 s.", AmShowTime),
	MsBool("amSkyEnabled", &amSkyEnabled, "Color del cielo|Sky color"),
	MsColor("amSkyColor", amSkyColor, "Cielo|Sky", AmShowSky),
	MsFloat("amSkyMix", &amSkyMix, 0.0f, 1.0f, "%.2f", "Mezcla del cielo|Sky mix", "0 = color vanilla, 1 = solo tu color.|0 = vanilla color, 1 = only your color.", AmShowSky),
	MsFloat("amSkyIntensity", &amSkyIntensity, 0.0f, 5.0f, "%.2f", "Intensidad del cielo|Sky intensity", "Menos de 1 oscurece; más de 1 aclara y aviva el color.|Below 1 darkens; above 1 brightens and saturates.", AmShowSky),
	MsBool("amCloudEnabled", &amCloudEnabled, "Color de nubes|Cloud color"),
	MsColor("amCloudColor", amCloudColor, "Nubes|Clouds", AmShowCloud),
	MsFloat("amCloudMix", &amCloudMix, 0.0f, 1.0f, "%.2f", "Mezcla de nubes|Cloud mix", nullptr, AmShowCloud),
	MsFloat("amCloudIntensity", &amCloudIntensity, 0.0f, 5.0f, "%.2f", "Intensidad de nubes|Cloud intensity", nullptr, AmShowCloud),
	MsBool("amFogEnabled", &amFogEnabled, "Color de niebla|Fog color", "Cambia el color de la niebla del horizonte.|Changes the color of the horizon fog."),
	MsColor("amFogColor", amFogColor, "Niebla|Fog", AmShowFog),
	MsFloat("amFogMix", &amFogMix, 0.0f, 1.0f, "%.2f", "Mezcla de niebla|Fog mix", nullptr, AmShowFog),
	MsFloat("amFogIntensity", &amFogIntensity, 0.0f, 5.0f, "%.2f", "Intensidad de niebla|Fog intensity", nullptr, AmShowFog),
	MsFloat("amFogDensity", &amFogDensity, 0.0f, 1.0f, "%.2f", "Densidad de niebla|Fog density", "0 = normal, 1 = niebla muy espesa pegada al jugador.|0 = normal, 1 = very thick fog hugging the player."),
	MsBool("amFogSky", &amFogSky, "Cielo con niebla|Fogged sky", "Con niebla densa el cielo también se cubre del color de la niebla.|With dense fog the sky also takes the fog color.", AmShowFogSky),
	MsBool("amFollowNight", &amFollowNight, "Oscurecer de noche|Follow night", "Los colores propios siguen el ciclo día/noche.|Your colors follow the day/night cycle.", AmShowNight),
	MsColor("amSkyLightTint", amSkyLightTint, "Color luz de cielo|Sky light tint"),
	MsFloat("amSkyTintStrength", &amSkyTintStrength, 0.0f, 3.0f, "%.2f", "Fuerza luz de cielo|Sky tint strength", "0 = color normal, 1 = tu color, 3 = exagerado.|0 = normal color, 1 = your color, 3 = exaggerated."),
	MsFloat("amSkyLightBrightness", &amSkyLightBrightness, 0.0f, 5.0f, "%.2f", "Brillo luz de cielo|Sky light brightness"),
	MsColor("amBlockLightTint", amBlockLightTint, "Color luz de bloques|Block light tint"),
	MsFloat("amBlockTintStrength", &amBlockTintStrength, 0.0f, 3.0f, "%.2f", "Fuerza luz de bloques|Block tint strength"),
	MsFloat("amBlockLightBrightness", &amBlockLightBrightness, 0.0f, 5.0f, "%.2f", "Brillo luz de bloques|Block light brightness"),
	MsFloat("amLightBrightness", &amLightBrightness, 0.0f, 5.0f, "%.2f", "Brillo de la luz|Light brightness", "Multiplica toda la luz del mundo.|Multiplies all world light."),
	MsFloat("amLightContrast", &amLightContrast, 0.0f, 3.0f, "%.2f", "Contraste de la luz|Light contrast", "1 = normal, menos = sombras claras, más = sombras profundas.|1 = normal, lower = light shadows, higher = deep shadows."),
	MsFloat("amLightSaturation", &amLightSaturation, 0.0f, 3.0f, "%.2f", "Saturación de la luz|Light saturation"),
	MsFloat("amMinLight", &amMinLight, 0.0f, 1.0f, "%.2f", "Luz mínima|Minimum light", "Aclara las zonas oscuras (1 = todo iluminado).|Brightens dark areas (1 = everything lit)."),
};
static const MsItem kSkyboxItems[] = {
	MsEnum("sbSource", &sbSource, "Atardecer|Sunset;Noche estrellada|Starry night;Aurora|Aurora;Galaxia|Galaxy;Pastel|Pastel;Tema del cliente|Client theme;Imagen propia|Own image", "Fuente|Source"),
	MsInt("sbImage", &sbImage, 0, 31, "Imagen|Image", "Archivo o carpeta en Savage/skybox (0 = el primero).|File or folder in Savage/skybox (0 = the first).", SbShowImage),
	MsFloat("sbRotation", &sbRotation, 0.0f, 360.0f, "%.0f°", "Girar cielo|Rotate sky"),
	MsEnum("sbQuality", &sbQuality, "Baja (512)|Low (512);Media (1024)|Medium (1024);Alta (2048)|High (2048)", "Calidad|Quality"),
	MsFloat("sbBrightness", &sbBrightness, 0.0f, 2.0f, "%.2f", "Brillo|Brightness"),
	MsFloat("sbSaturation", &sbSaturation, 0.0f, 2.0f, "%.2f", "Saturación|Saturation", "0 = blanco y negro.|0 = black and white."),
	MsEnum("sbTopTurns", &sbTopTurns, "0;90;180;270", "Girar arriba|Rotate top"),
	MsEnum("sbBottomTurns", &sbBottomTurns, "0;90;180;270", "Girar abajo|Rotate bottom"),
	MsBool("sbOnlyOverworld", &sbOnlyOverworld, "Solo Overworld|Only Overworld", "No cambia el cielo del Nether ni del End.|Doesn't change the Nether or End sky."),
	MsBool("sbMatchFog", &sbMatchFog, "Niebla a juego|Matching fog", "La niebla del horizonte toma el color del skybox.|The horizon fog takes the skybox color."),
};

// ---------------------------------------------------------------------------
// Estado compartido entre el hilo del juego y el de render
// ---------------------------------------------------------------------------
static std::atomic<void*> g_amClientDimension{nullptr};
static std::atomic<float> g_amCelestial{0.0f};
static std::atomic<bool> g_amOverworld{true};
static std::atomic<float> g_amSeenFog[3] = {{0.7f}, {0.8f}, {1.0f}};
static uint64_t g_amCycleStartMs = 0;
static float g_amCycleStartHour = -1.0f;

static float AmClamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
static float AmSmoothstep(float e0, float e1, float x) {
	float t = AmClamp01((x - e0) / (e1 - e0));
	return t * t * (3.0f - 2.0f * t);
}

static int AmHourToTicks(float h) {
	int t = (int)lroundf((h - 6.0f) * 1000.0f) % 24000;
	return t < 0 ? t + 24000 : t;
}

static void AmApplyIntensity(float* rgb, float intensity) {
	for (int i = 0; i < 3; i++) rgb[i] = ImMax(rgb[i] * intensity, 0.0f);
	float peak = ImMax(rgb[0], ImMax(rgb[1], rgb[2]));
	if (peak <= 1.0f) return;
	for (int i = 0; i < 3; i++) rgb[i] = ImMax(1.0f - (1.0f - rgb[i] / peak) * peak, 0.0f);
}

static void AmBlendInto(float* rgba, const float* color, float scale, float amount, float intensity) {
	for (int i = 0; i < 3; i++) rgba[i] += (color[i] * scale - rgba[i]) * amount;
	AmApplyIntensity(rgba, intensity);
}

static void AmTintTarget(const float* tint, float out[3]) {
	float peak = ImMax(tint[0], ImMax(tint[1], tint[2]));
	for (int c = 0; c < 3; c++) out[c] = peak > 0.001f ? tint[c] / peak : 0.0f;
}

// Brillo del dia como lo calcula el color del cielo: clamp(cos(angulo * 2pi) * 2 + 0.5)
static float AmDayFactor() {
	return AmClamp01(cosf(g_amCelestial.load() * 6.2831853f) * 2.0f + 0.5f);
}

static bool AmOverrideTicks(int& ticks) {
	if (!ambience || panic || !amChangeTime) return false;
	int base = AmHourToTicks(amHour);
	if (amCycleSpeed <= 0.0f) {
		ticks = base;
		g_amCycleStartHour = -1.0f;
		return true;
	}
	uint64_t now = (uint64_t)(AcNow() * 1000.0);
	if (g_amCycleStartHour != amHour) {
		g_amCycleStartHour = amHour;
		g_amCycleStartMs = now;
	}
	double elapsed = (double)(now - g_amCycleStartMs) / 1000.0 * 20.0 * amCycleSpeed;
	ticks = (int)fmod((double)base + elapsed, 24000.0);
	return true;
}

static void AmApplySky(float* rgba) {
	if (amSkyEnabled) AmBlendInto(rgba, amSkyColor, amFollowNight ? AmDayFactor() : 1.0f, amSkyMix, amSkyIntensity);
	if (amFogSky && amFogDensity > 0.0f) {
		float cover = AmSmoothstep(0.15f, 0.75f, amFogDensity);
		for (int i = 0; i < 3; i++) rgba[i] += (g_amSeenFog[i].load() - rgba[i]) * cover;
	}
}

static void AmApplyCloud(float* rgba) {
	if (amCloudEnabled) AmBlendInto(rgba, amCloudColor, amFollowNight ? AmDayFactor() * 0.9f + 0.1f : 1.0f, amCloudMix, amCloudIntensity);
}

static void AmAdjustFogDistance(float& start, float& end, float renderDistance) {
	if (renderDistance < 1.0f) return;
	float d = AmClamp01(amFogDensity);
	float keep = (1.0f - d) * (1.0f - d);
	float endBlocks = ImMax(end * renderDistance * keep, 2.5f);
	float startBlocks = ImMin(start * renderDistance * keep, endBlocks) * (1.0f - d);
	start = startBlocks / renderDistance;
	end = endBlocks / renderDistance;
}

static bool AmLightActive() {
	auto changed = [](float v, float neutral) { return fabsf(v - neutral) > 0.001f; };
	return ambience && !panic &&
	       (changed(amSkyTintStrength, 0.0f) || changed(amBlockTintStrength, 0.0f) || changed(amSkyLightBrightness, 1.0f) ||
	        changed(amBlockLightBrightness, 1.0f) || changed(amLightBrightness, 1.0f) || changed(amLightContrast, 1.0f) ||
	        changed(amLightSaturation, 1.0f) || changed(amMinLight, 0.0f));
}

// La tabla 16x16 del lightmap: pixel i = luz de cielo (i >> 4) + luz de bloque (i & 15).
static void AmTintLightmap(uint32_t* pixels, uint32_t count) {
	float exponent = ImMax(amLightContrast, 0.05f);
	float curve[256];
	for (int v = 0; v < 256; v++) {
		float lit = powf(AmClamp01(v / 255.0f * amLightBrightness), exponent);
		curve[v] = amMinLight + (1.0f - amMinLight) * lit;
	}
	float skyTarget[3], blockTarget[3];
	AmTintTarget(amSkyLightTint, skyTarget);
	AmTintTarget(amBlockLightTint, blockTarget);
	auto luminance = [](uint32_t p) {
		return (0.2126f * (p & 0xFF) + 0.7152f * ((p >> 8) & 0xFF) + 0.0722f * ((p >> 16) & 0xFF)) / 255.0f;
	};
	static float skyWeight[4096];
	float ambient = luminance(pixels[0]);
	for (uint32_t i = 0; i < count; i++) {
		uint32_t skyOnly = (i >> 4) * 16, blockOnly = i & 15;
		float sky = skyOnly < count ? ImMax(luminance(pixels[skyOnly]) - ambient, 0.0f) : 0.0f;
		float block = blockOnly < count ? ImMax(luminance(pixels[blockOnly]) - ambient, 0.0f) : 0.0f;
		skyWeight[i] = sky + block > 1e-4f ? sky / (sky + block) : 1.0f;
	}
	for (uint32_t i = 0; i < count; i++) {
		float ws = skyWeight[i], wb = 1.0f - ws;
		uint32_t p = pixels[i];
		float c[3] = {curve[p & 0xFF], curve[(p >> 8) & 0xFF], curve[(p >> 16) & 0xFF]};
		float lum = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
		for (int k = 0; k < 3; k++) c[k] = lum + (c[k] - lum) * amLightSaturation;
		float value = ImMax(c[0], ImMax(c[1], c[2]));
		float brightness = amSkyLightBrightness * ws + amBlockLightBrightness * wb;
		uint32_t out = p & 0xFF000000u;
		for (int k = 0; k < 3; k++) {
			float v = c[k] + (skyTarget[k] * value - c[k]) * amSkyTintStrength * ws + (blockTarget[k] * value - c[k]) * amBlockTintStrength * wb;
			v *= brightness;
			out |= (uint32_t)(AmClamp01(v) * 255.0f + 0.5f) << (k * 8);
		}
		pixels[i] = out;
	}
}

// ---------------------------------------------------------------------------
// Dimension::getTimeOfDay (hilo del juego y de render)
// ---------------------------------------------------------------------------
#if defined(__aarch64__)
namespace Am {
	enum : uintptr_t {
		DimensionGetTimeOfDay = 0xD7ABEBC,  // vtable de Dimension, slot 44
		OverworldFogColor = 0x5844748,      // getBrightnessDependentFogColor, slot 23 (ver mas abajo)
	};
}
static float (*old_DimensionGetTimeOfDay)(void*, int, float);
static float DimensionGetTimeOfDay(void* dimension, int time, float alpha) {
	if (!dimension || dimension != g_amClientDimension.load()) return old_DimensionGetTimeOfDay(dimension, time, alpha);
	int ticks = 0;
	bool fixed = AmOverrideTicks(ticks);
	// conserva el numero de dia (fase de la luna) y solo cambia la hora
	int day = time >= 0 ? time / 24000 : (time - 23999) / 24000;
	float angle = fixed ? old_DimensionGetTimeOfDay(dimension, day * 24000 + ticks, 0.0f) : old_DimensionGetTimeOfDay(dimension, time, alpha);
	g_amCelestial = angle;
	return angle;
}

// Desde NormalTick: la Dimension del cliente y si es el Overworld.
static void AmbienceOnNormalTick(LocalPlayer* lp) {
	BlockSource* region = lp ? lp->getDimensionBlockSource() : nullptr;
	void* dim = nullptr;
	if (region) ExSafeRead((uintptr_t)region + Ex::kBlockSourceDimension, &dim, 8);
	g_amClientDimension = dim;
	int d = ExDimensionOf(region);
	g_amOverworld = d == EX_DIM_OVERWORLD || d == EX_DIM_UNKNOWN;
}
#else
static void AmbienceOnNormalTick(LocalPlayer*) {}
#endif

// ---------------------------------------------------------------------------
// Skybox: generacion en segundo plano
// ---------------------------------------------------------------------------
struct SbJob {
	std::mutex mutex;
	bool running = false;
	std::shared_ptr<SkyGen::Result> ready;   // caras listas para subir
	uint64_t readyKey = 0, runningKey = 0, imageKey = 0;
	uint64_t wantKey = 0;                    // ultimo ajuste visto y desde cuando
	double wantSince = 0.0;
	std::atomic<bool> cancel{false};
	std::string error;
};
static SbJob g_sb;
// Color medio del horizonte de las caras (sin brillo/saturacion): lo leen la
// niebla a juego en cada dibujo y el hook del color de niebla, sin mutex.
static std::atomic<float> g_sbHorizon[3] = {{0.6f}, {0.7f}, {0.9f}};
static std::atomic<bool> g_sbHorizonValid{false};

// Brillo y saturacion del Skybox, la misma cuenta que el shader del cielo.
static void SbAdjustColor(const float in[3], float out[3]) {
	float lum = 0.2126f * in[0] + 0.7152f * in[1] + 0.0722f * in[2];
	float sat = ImMax(sbSaturation, 0.0f), bright = ImMax(sbBrightness, 0.0f);
	for (int i = 0; i < 3; i++) out[i] = AmClamp01((lum + (in[i] - lum) * sat) * bright);
}

static bool SbHorizon(float out[3]) {
	if (!g_sbHorizonValid.load()) return false;
	float raw[3] = {g_sbHorizon[0].load(), g_sbHorizon[1].load(), g_sbHorizon[2].load()};
	SbAdjustColor(raw, out);
	return true;
}

static std::vector<std::string> SbImageFiles() {
	std::vector<std::string> out;
	std::string dir = GatyoDir() + "/skybox";
	DIR* d = opendir(dir.c_str());
	if (!d) return out;
	while (dirent* e = readdir(d)) {
		std::string n = e->d_name;
		if (n == "." || n == "..") continue;
		out.push_back(n);
	}
	closedir(d);
	std::sort(out.begin(), out.end());
	return out;
}

// Solo lo que cambia las caras. Giro, brillo, saturacion y giros de arriba/abajo
// van en el shader: antes cada paso de esos sliders relanzaba la generacion
// entera (y subia 24-96 MB de texturas), lo que trababa juego y GUI.
static uint64_t SbKey() {
	uint64_t key = 0xCBF29CE484222325ULL;
	auto mix = [&](const void* p, size_t n) {
		for (size_t i = 0; i < n; i++) key = (key ^ ((const uint8_t*)p)[i]) * 0x100000001B3ULL;
	};
	int ints[] = {sbSource, sbSource == SkyGen::Image ? sbImage : 0, sbQuality};
	mix(ints, sizeof(ints));
	if (sbSource == SkyGen::Theme) mix(uiAccent, sizeof(float) * 3);
	return key | 1;  // nunca 0: readyKey == 0 es "todavia nada"
}

static void SbRequest() {
	uint64_t key = SbKey();
	double now = GatyoNow();
	std::lock_guard<std::mutex> lock(g_sb.mutex);
	if (key != g_sb.wantKey) {
		g_sb.wantKey = key;
		g_sb.wantSince = now;
	}
	if (key == g_sb.readyKey || (g_sb.running && key == g_sb.runningKey)) return;
	if (g_sb.running) {
		g_sb.cancel = true;  // el hilo viejo termina solo; el nuevo arranca cuando avise
		return;
	}
	// Espera a que el ajuste se quede quieto (combo, slider de imagen, color del
	// tema): una sola generacion al soltar en vez de una por cada paso.
	if (g_sb.readyKey != 0 && now - g_sb.wantSince < 0.35) return;
	SkyGen::Params p;
	p.source = sbSource;
	p.faceSize = sbQuality == 0 ? 512 : (sbQuality == 2 ? 2048 : 1024);
	// pocos hilos: el juego y la GUI siguen teniendo nucleos libres
	p.threads = ImClamp((int)std::thread::hardware_concurrency() / 2 - 1, 1, 3);
	if (sbSource == SkyGen::Theme) {
		// el tema del cliente: acento al cenit, una version clara al horizonte
		for (int i = 0; i < 3; i++) {
			p.theme1[i] = uiAccent[i];
			p.theme2[i] = uiAccent[i] * 0.5f + 0.5f;
		}
	}
	if (sbSource == SkyGen::Image) {
		mkdir((GatyoDir() + "/skybox").c_str(), 0777);
		std::vector<std::string> files = SbImageFiles();
		if (files.empty()) {
			g_sb.error = "Savage/skybox";
			g_sb.readyKey = key;
			return;
		}
		std::string name = files[ImClamp(sbImage, 0, (int)files.size() - 1)];
		p.imagePath = GatyoDir() + "/skybox/" + name;
		DIR* d = opendir(p.imagePath.c_str());
		p.imageIsDir = d != nullptr;
		if (d) closedir(d);
	}
	g_sb.running = true;
	g_sb.runningKey = key;
	g_sb.cancel = false;
	g_sb.error.clear();
	std::thread([p, key]() {
		SkyGen::lowerThreadPriority();  // tambien la lectura de la imagen
		auto res = std::make_shared<SkyGen::Result>();
		SkyGen::generate(p, *res, &g_sb.cancel);
		std::lock_guard<std::mutex> lock(g_sb.mutex);
		g_sb.running = false;
		if (g_sb.cancel.load()) return;
		g_sb.readyKey = key;
		if (res->ok) {
			g_sb.ready = res;
			g_sb.imageKey = key;
			for (int i = 0; i < 3; i++) g_sbHorizon[i] = res->horizon[i];
			g_sbHorizonValid = true;
		} else {
			g_sb.error = res->error;
		}
	}).detach();
}

// Siempre una linea corta: la de "Generando" aparecia y desaparecia encima de
// los sliders y los movia bajo el dedo (ver tambien la reserva en MsDraw).
static std::string SkyboxStatus() {
	uint64_t key = SbKey();
	std::lock_guard<std::mutex> lock(g_sb.mutex);
	if (g_sb.running || (key != g_sb.readyKey && !inMenu)) return uiLang == 1 ? "Generating the sky..." : "Generando el cielo...";
	if (!g_sb.error.empty()) return (uiLang == 1 ? "Couldn't load: " : "No se pudo cargar: ") + g_sb.error;
	if (sbSource == SkyGen::Image) {
		std::vector<std::string> files = SbImageFiles();
		if (!files.empty()) return files[ImClamp(sbImage, 0, (int)files.size() - 1)];
	}
	return uiLang == 1 ? "Sky ready" : "Cielo listo";
}

// Desde el hilo de ImGui (cada frame): pide la generacion si cambio algo.
static void SkyboxOnFrame() {
	if (!skybox || panic) return;
	SbRequest();
}

// ---------------------------------------------------------------------------
// Render: uniforms, lightmap y el cielo (hilo de render del juego)
// ---------------------------------------------------------------------------
struct AmUniforms {
	GLint fogColor = -1, fogControl = -1, skyColor = -1, skyHorizon = -1, cloudColor = -1, lightmap = -1;
};
struct AmCached {
	float written[4];
	float original[4];
	bool valid = false;
};
static thread_local std::unordered_map<GLint, AmUniforms> g_amPrograms;
static thread_local std::unordered_map<uint64_t, AmCached> g_amCache;
static thread_local GLint g_amLightmapTex = 0;
static thread_local EGLContext g_amContext = EGL_NO_CONTEXT;

static const AmUniforms& AmProgram(GLint program) {
	auto it = g_amPrograms.find(program);
	if (it != g_amPrograms.end()) return it->second;
	AmUniforms u;
	u.fogColor = glGetUniformLocation(program, "FogColor");
	u.fogControl = glGetUniformLocation(program, "FogAndDistanceControl");
	u.skyColor = glGetUniformLocation(program, "SkyColor");
	u.skyHorizon = glGetUniformLocation(program, "SkyHorizonColor");
	u.cloudColor = glGetUniformLocation(program, "CloudColor");
	u.lightmap = glGetUniformLocation(program, "s_LightMapTexture");
	if (g_amPrograms.size() > 512) g_amPrograms.clear();
	return g_amPrograms.emplace(program, u).first->second;
}

// Lee el uniform, recupera el original (si el juego no lo volvio a subir, sigue
// el que escribimos) y escribe el corregido. `cache` es de quien parchea (el
// GlintColor de vfx_gatyo.h lleva la suya).
template <typename Fn>
static void AmPatchIn(std::unordered_map<uint64_t, AmCached>& cache, GLint program, GLint loc, Fn fn) {
	if (loc < 0) return;
	float cur[4];
	glGetUniformfv(program, loc, cur);
	uint64_t key = ((uint64_t)(uint32_t)program << 32) | (uint32_t)loc;
	AmCached& c = cache[key];
	float orig[4];
	if (c.valid && memcmp(cur, c.written, sizeof(cur)) == 0) memcpy(orig, c.original, sizeof(orig));
	else memcpy(orig, cur, sizeof(orig));
	float out[4];
	memcpy(out, orig, sizeof(out));
	if (!fn(out)) {
		if (c.valid && memcmp(cur, c.written, sizeof(cur)) == 0) glUniform4fv(loc, 1, orig);
		c.valid = false;
		return;
	}
	glUniform4fv(loc, 1, out);
	memcpy(c.written, out, sizeof(out));
	memcpy(c.original, orig, sizeof(orig));
	c.valid = true;
}

template <typename Fn>
static void AmPatch(GLint program, GLint loc, Fn fn) {
	AmPatchIn(g_amCache, program, loc, fn);
}

bool SkyboxDrawsSky() {
	return skybox && !panic && !inMenu && (!sbOnlyOverworld || g_amOverworld.load());
}

// Color de niebla propio: el de Ambience manda; si no, el horizonte del skybox
// (niebla a juego). `day` = brillo del dia 0..1, para oscurecer de noche con la
// misma cuenta que OverworldDimension aplica al verde (0.94 * brillo + 0.06).
static bool AmFogOverride(float* rgba, float day) {
	if (ambience && !panic && !inMenu && amFogEnabled) {
		AmBlendInto(rgba, amFogColor, amFollowNight ? AmClamp01(day) * 0.94f + 0.06f : 1.0f, amFogMix, amFogIntensity);
		return true;
	}
	float horizon[3];
	if (SkyboxDrawsSky() && sbMatchFog && SbHorizon(horizon)) {
		memcpy(rgba, horizon, sizeof(horizon));
		return true;
	}
	return false;
}

// Ultima vez que el hook de abajo puso nuestro color (0 = nunca). Mientras corra,
// el FogColor de los shaders ya viene con nuestro color y no se vuelve a tocar.
static std::atomic<double> g_amFogHookAt{0.0};

#if defined(__aarch64__)
// OverworldDimension::getBrightnessDependentFogColor (vtable de Dimension slot 23,
// 0x5844748; en Dimension/Nether ese slot es 0xD7A9460 y devuelve el color tal
// cual). x0 = this, x1 = color base, s0 = brillo del dia; devuelve mce::Color en
// s0..s3. LevelRendererPlayer (0x7C016A4) la llama en cada frame y guarda el
// resultado como color de niebla: de ahi salen el fondo, el borde del cielo y el
// FogColor de todos los materiales.
struct AmColor { float r, g, b, a; };
static AmColor (*old_OverworldFogColor)(void*, const AmColor*, float);
static AmColor OverworldFogColor(void* dimension, const AmColor* base, float brightness) {
	AmColor c = old_OverworldFogColor(dimension, base, brightness);
	if (!dimension || dimension != g_amClientDimension.load()) return c;
	float rgba[4] = {c.r, c.g, c.b, c.a};
	if (!AmFogOverride(rgba, brightness)) return c;
	g_amFogHookAt = GatyoNow();
	return AmColor{rgba[0], rgba[1], rgba[2], rgba[3]};
}
#endif

// Antes de cada dibujo del juego (Chams.h). Al apagarse sigue un par de
// segundos devolviendo los valores originales y despues no toca nada.
static thread_local double g_amActiveUntil = 0.0;
void AmbienceOnDraw() {
	bool amb = ambience && !panic && !inMenu;
	bool matchFog = SkyboxDrawsSky() && sbMatchFog && g_sbHorizonValid.load();
	EGLContext ctx = eglGetCurrentContext();
	if (ctx == EGL_NO_CONTEXT) return;
	if (ctx != g_amContext) {
		g_amContext = ctx;
		g_amPrograms.clear();
		g_amCache.clear();
		g_amLightmapTex = 0;
	}
	double now = GatyoNow();
	if (amb || matchFog) g_amActiveUntil = now + 2.0;
	else if (now > g_amActiveUntil) {
		if (!g_amCache.empty()) g_amCache.clear();
		return;
	}
	GLint program = 0;
	glGetIntegerv(GL_CURRENT_PROGRAM, &program);
	if (!program) return;
	const AmUniforms& u = AmProgram(program);
	if (u.fogColor < 0 && u.fogControl < 0 && u.skyColor < 0 && u.skyHorizon < 0 && u.cloudColor < 0 && u.lightmap < 0) return;
	if (u.lightmap >= 0) {
		GLint unit = 0;
		glGetUniformiv(program, u.lightmap, &unit);
		GLint active = 0, tex = 0;
		glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
		glActiveTexture(GL_TEXTURE0 + unit);
		glGetIntegerv(GL_TEXTURE_BINDING_2D, &tex);
		glActiveTexture(active);
		g_amLightmapTex = tex;
	}
	// Si el hook del color de niebla corrio hace poco, el juego ya subio nuestro
	// color (con el oscurecer del atardecer y la lluvia encima): solo se anota.
	// Si no (Nether, End, niebla de agua), se corrige el uniform como antes.
	bool fogByGame = now - g_amFogHookAt.load() < 0.5;
	auto fogFn = [&](float* c) {
		if (fogByGame) {
			for (int i = 0; i < 3; i++) g_amSeenFog[i] = c[i];
			return false;
		}
		bool changed = AmFogOverride(c, AmDayFactor());
		if (changed) for (int i = 0; i < 3; i++) g_amSeenFog[i] = c[i];
		return changed;
	};
	AmPatch(program, u.fogColor, fogFn);
	AmPatch(program, u.skyHorizon, fogFn);
	AmPatch(program, u.skyColor, [&](float* c) {
		if (!amb || (!amSkyEnabled && !(amFogSky && amFogDensity > 0.0f))) return false;
		AmApplySky(c);
		return true;
	});
	AmPatch(program, u.cloudColor, [&](float* c) {
		if (!amb || !amCloudEnabled) return false;
		AmApplyCloud(c);
		return true;
	});
	AmPatch(program, u.fogControl, [&](float* c) {
		if (!amb || amFogDensity <= 0.001f) return false;
		AmAdjustFogDistance(c[0], c[1], c[2]);
		return true;
	});
}

// glTexSubImage2D: el lightmap se tiñe al subirlo.
static void (*old_glTexSubImage2D)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void*);
static void new_glTexSubImage2D(GLenum target, GLint level, GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, const void* data) {
	if (data && target == GL_TEXTURE_2D && level == 0 && w * h == 256 && w == 16 && format == GL_RGBA && type == GL_UNSIGNED_BYTE &&
	    g_amLightmapTex && AmLightActive()) {
		GLint bound = 0;
		glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
		if (bound == g_amLightmapTex) {
			uint32_t pixels[256];
			memcpy(pixels, data, sizeof(pixels));
			AmTintLightmap(pixels, 256);
			return old_glTexSubImage2D(target, level, x, y, w, h, format, type, pixels);
		}
	}
	old_glTexSubImage2D(target, level, x, y, w, h, format, type, data);
}

// Las seis caras como texturas propias; el cielo se dibuja con ellas. Las nuevas
// se suben de a una cara por frame a g_sbNext y se cambian juntas al final.
static thread_local GLuint g_sbTex[6] = {0, 0, 0, 0, 0, 0};
static thread_local GLuint g_sbNext[6] = {0, 0, 0, 0, 0, 0};
static thread_local int g_sbNextFace = 0;
static thread_local uint64_t g_sbNextKey = 0;
static thread_local GLuint g_sbProgram = 0, g_sbVbo = 0, g_sbVao = 0;
static thread_local GLint g_sbLocMvp = -1, g_sbLocTex = -1, g_sbLocFar = -1;
static thread_local GLint g_sbLocTurns = -1, g_sbLocBright = -1, g_sbLocSat = -1;
static thread_local EGLContext g_sbContext = EGL_NO_CONTEXT;
static thread_local uint64_t g_sbUploadedKey = 0;

static GLuint SbCompile(GLenum type, const char* src) {
	GLuint s = glCreateShader(type);
	glShaderSource(s, 1, &src, nullptr);
	glCompileShader(s);
	GLint ok = 0;
	glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		glDeleteShader(s);
		return 0;
	}
	return s;
}

static bool SbEnsureResources() {
	EGLContext ctx = eglGetCurrentContext();
	if (ctx == EGL_NO_CONTEXT) return false;
	if (ctx != g_sbContext) {
		// otro contexto (se recreo la superficie): todo de nuevo
		g_sbContext = ctx;
		g_sbProgram = g_sbVbo = g_sbVao = 0;
		for (GLuint& t : g_sbTex) t = 0;
		for (GLuint& t : g_sbNext) t = 0;
		g_sbNextFace = 0;
		g_sbNextKey = 0;
		g_sbUploadedKey = 0;
	}
	if (g_sbProgram) return true;
	// u_turns gira la UV de arriba/abajo de a 90 grados (horario, como el
	// rotateFace del generador); brillo y saturacion con la cuenta del generador.
	static const char* vs =
		"#version 300 es\n"
		"layout(location = 0) in vec3 a_pos;\n"
		"layout(location = 1) in vec2 a_uv;\n"
		"uniform mat4 u_mvp;\n"
		"uniform float u_far;\n"
		"uniform int u_turns;\n"
		"out vec2 v_uv;\n"
		"void main() {\n"
		"  vec4 p = u_mvp * vec4(a_pos, 0.0);\n"
		"  gl_Position = vec4(p.xy, u_far * p.w, p.w);\n"
		"  vec2 uv = a_uv;\n"
		"  if (u_turns == 1) uv = vec2(uv.y, 1.0 - uv.x);\n"
		"  else if (u_turns == 2) uv = vec2(1.0) - uv;\n"
		"  else if (u_turns == 3) uv = vec2(1.0 - uv.y, uv.x);\n"
		"  v_uv = uv;\n"
		"}\n";
	static const char* fs =
		"#version 300 es\n"
		"precision mediump float;\n"
		"in vec2 v_uv;\n"
		"uniform sampler2D u_tex;\n"
		"uniform float u_bright;\n"
		"uniform float u_sat;\n"
		"out vec4 o_color;\n"
		"void main() {\n"
		"  vec3 c = texture(u_tex, v_uv).rgb;\n"
		"  float l = dot(c, vec3(0.2126, 0.7152, 0.0722));\n"
		"  o_color = vec4(clamp(mix(vec3(l), c, u_sat) * u_bright, 0.0, 1.0), 1.0);\n"
		"}\n";
	GLuint v = SbCompile(GL_VERTEX_SHADER, vs), f = SbCompile(GL_FRAGMENT_SHADER, fs);
	if (!v || !f) {
		if (v) glDeleteShader(v);
		if (f) glDeleteShader(f);
		return false;
	}
	g_sbProgram = glCreateProgram();
	glAttachShader(g_sbProgram, v);
	glAttachShader(g_sbProgram, f);
	glLinkProgram(g_sbProgram);
	glDeleteShader(v);
	glDeleteShader(f);
	GLint ok = 0;
	glGetProgramiv(g_sbProgram, GL_LINK_STATUS, &ok);
	if (!ok) {
		glDeleteProgram(g_sbProgram);
		g_sbProgram = 0;
		return false;
	}
	g_sbLocMvp = glGetUniformLocation(g_sbProgram, "u_mvp");
	g_sbLocTex = glGetUniformLocation(g_sbProgram, "u_tex");
	g_sbLocFar = glGetUniformLocation(g_sbProgram, "u_far");
	g_sbLocTurns = glGetUniformLocation(g_sbProgram, "u_turns");
	g_sbLocBright = glGetUniformLocation(g_sbProgram, "u_bright");
	g_sbLocSat = glGetUniformLocation(g_sbProgram, "u_sat");
	// seis caras, dos triangulos cada una, con la convencion del generador
	static const float kCenter[6][3] = {{0, 0, 1}, {1, 0, 0}, {0, 0, -1}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
	static const float kU[6][3] = {{1, 0, 0}, {0, 0, -1}, {-1, 0, 0}, {0, 0, 1}, {1, 0, 0}, {1, 0, 0}};
	static const float kV[6][3] = {{0, -1, 0}, {0, -1, 0}, {0, -1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
	std::vector<float> verts;
	static const float kCorners[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
	for (int k = 0; k < 6; k++) {
		for (const auto& c : kCorners) {
			for (int a = 0; a < 3; a++) verts.push_back(kCenter[k][a] + kU[k][a] * c[0] + kV[k][a] * c[1]);
			verts.push_back((c[0] + 1.0f) * 0.5f);
			verts.push_back((c[1] + 1.0f) * 0.5f);
		}
	}
	glGenVertexArrays(1, &g_sbVao);
	glGenBuffers(1, &g_sbVbo);
	glBindVertexArray(g_sbVao);
	glBindBuffer(GL_ARRAY_BUFFER, g_sbVbo);
	glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
	return true;
}

// Devuelve si hay un cielo completo para dibujar. Un cielo nuevo se sube de a
// una cara por frame (subir las seis juntas, 24-96 MB, trababa el frame) y
// mientras tanto se sigue viendo el anterior.
static bool SbUpload() {
	std::shared_ptr<SkyGen::Result> res;
	uint64_t key;
	{
		std::lock_guard<std::mutex> lock(g_sb.mutex);
		res = g_sb.ready;
		key = g_sb.imageKey;
	}
	bool have = g_sbTex[0] != 0;
	if (!res || !res->ok || key == g_sbUploadedKey) return have;
	if (key != g_sbNextKey) {
		GLint maxSize = 0;
		glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
		if (res->size <= 0 || res->size > maxSize) return have;
		for (const auto& face : res->faces) {
			if (face.size() != (size_t)res->size * res->size * 4) return have;
		}
		g_sbNextKey = key;
		g_sbNextFace = 0;
	}
	int k = g_sbNextFace;
	if (!g_sbNext[k]) glGenTextures(1, &g_sbNext[k]);
	glBindTexture(GL_TEXTURE_2D, g_sbNext[k]);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, res->size, res->size, 0, GL_RGBA, GL_UNSIGNED_BYTE, res->faces[k].data());
	if (++g_sbNextFace < 6) return have;
	// las seis listas: se cambian y se liberan las viejas (no quedan dos juegos en la GPU)
	for (int i = 0; i < 6; i++) std::swap(g_sbTex[i], g_sbNext[i]);
	glDeleteTextures(6, g_sbNext);
	for (GLuint& t : g_sbNext) t = 0;
	g_sbUploadedKey = key;
	g_sbNextKey = 0;
	g_sbNextFace = 0;
	return true;
}

// Desde el pase del mundo (worldrender_gatyo.h), antes del primer dibujo del
// terreno: el cielo queda a la profundidad del fondo y el terreno lo tapa.
void SkyboxDrawWorld(const float* proj, const float* view) {
	if (!SkyboxDrawsSky() || eglGetCurrentContext() == EGL_NO_CONTEXT) return;
	// Guardar ANTES de crear el VAO/VBO: el primer frame de un cielo nuevo
	// dejaba nuestro VAO (sin index buffer) en el dibujo indexado del terreno.
	GLint prevProgram = 0, prevVao = 0, prevArray = 0, prevActive = 0, prevTex = 0, prevDepthFunc = 0, prevSampler = 0;
	GLint prevPbo = 0, prevAlign = 0, prevRow = 0, prevSkipRows = 0, prevSkipPixels = 0;
	GLboolean prevDepthMask = GL_TRUE;
	glGetIntegerv(GL_CURRENT_PROGRAM, &prevProgram);
	glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prevArray);
	glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActive);
	glActiveTexture(GL_TEXTURE0);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
	glGetIntegerv(GL_SAMPLER_BINDING, &prevSampler);
	glGetIntegerv(GL_DEPTH_FUNC, &prevDepthFunc);
	glGetBooleanv(GL_DEPTH_WRITEMASK, &prevDepthMask);
	glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &prevPbo);
	glGetIntegerv(GL_UNPACK_ALIGNMENT, &prevAlign);
	glGetIntegerv(GL_UNPACK_ROW_LENGTH, &prevRow);
	glGetIntegerv(GL_UNPACK_SKIP_ROWS, &prevSkipRows);
	glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &prevSkipPixels);
	GLboolean blend = glIsEnabled(GL_BLEND), cull = glIsEnabled(GL_CULL_FACE), depth = glIsEnabled(GL_DEPTH_TEST);
	glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
	glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
	glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
	glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
	if (SbEnsureResources() && SbUpload()) {
		GLfloat clearDepth = 1.0f;
		glGetFloatv(GL_DEPTH_CLEAR_VALUE, &clearDepth);
		glm::mat4 v = glm::mat4(glm::mat3(glm::make_mat4(view)));  // solo la rotacion
		// Girar cielo: el generador muestreaba la direccion d con R(d) (giro en Y);
		// girar el cubo con la inversa de R da la misma imagen sin regenerar.
		float rot = sbRotation * 0.017453293f, cr = cosf(rot), sr = sinf(rot);
		glm::mat4 model(1.0f);
		model[0][0] = cr;
		model[0][2] = sr;
		model[2][0] = -sr;
		model[2][2] = cr;
		glm::mat4 mvp = glm::make_mat4(proj) * v * model;
		glUseProgram(g_sbProgram);
		glUniformMatrix4fv(g_sbLocMvp, 1, GL_FALSE, glm::value_ptr(mvp));
		glUniform1i(g_sbLocTex, 0);
		glUniform1f(g_sbLocBright, ImMax(sbBrightness, 0.0f));
		glUniform1f(g_sbLocSat, ImMax(sbSaturation, 0.0f));
		// el fondo del buffer de profundidad (lo que se limpio), un pelo adentro
		bool reversed = clearDepth < 0.5f;
		glUniform1f(g_sbLocFar, reversed ? -0.99999f : 0.99999f);
		glBindSampler(0, 0);
		glBindVertexArray(g_sbVao);
		glDisable(GL_BLEND);
		glDisable(GL_CULL_FACE);
		glEnable(GL_DEPTH_TEST);
		glDepthMask(GL_FALSE);
		// profundidad invertida (se limpia a 0): el fondo es 0 y gana GEQUAL
		glDepthFunc(reversed ? GL_GEQUAL : GL_LEQUAL);
		for (int k = 0; k < 6; k++) {
			if (!g_sbTex[k]) continue;
			int turns = k == 4 ? sbTopTurns : (k == 5 ? sbBottomTurns : 0);
			glUniform1i(g_sbLocTurns, ((turns % 4) + 4) % 4);
			glBindTexture(GL_TEXTURE_2D, g_sbTex[k]);
			glDrawArrays(GL_TRIANGLES, k * 6, 6);
		}
	}
	glUseProgram(prevProgram);
	glBindVertexArray(prevVao);
	glBindBuffer(GL_ARRAY_BUFFER, prevArray);
	glBindBuffer(GL_PIXEL_UNPACK_BUFFER, prevPbo);
	glPixelStorei(GL_UNPACK_ALIGNMENT, prevAlign);
	glPixelStorei(GL_UNPACK_ROW_LENGTH, prevRow);
	glPixelStorei(GL_UNPACK_SKIP_ROWS, prevSkipRows);
	glPixelStorei(GL_UNPACK_SKIP_PIXELS, prevSkipPixels);
	glBindTexture(GL_TEXTURE_2D, prevTex);
	glBindSampler(0, prevSampler);
	glActiveTexture(prevActive);
	glDepthFunc(prevDepthFunc);
	glDepthMask(prevDepthMask);
	if (blend) glEnable(GL_BLEND);
	if (cull) glEnable(GL_CULL_FACE);
	else glDisable(GL_CULL_FACE);
	if (!depth) glDisable(GL_DEPTH_TEST);
}

static void AmbienceInstall() {
#if defined(__aarch64__)
	A64HookFunction((void*)getAbsoluteAddress(MineLib, Am::DimensionGetTimeOfDay), (void*)DimensionGetTimeOfDay, (void**)&old_DimensionGetTimeOfDay);
	A64HookFunction((void*)getAbsoluteAddress(MineLib, Am::OverworldFogColor), (void*)OverworldFogColor, (void**)&old_OverworldFogColor);
	void* sub = dlsym(handle, OBFUSCATE("glTexSubImage2D"));
	if (!sub) sub = dlsym(RTLD_DEFAULT, "glTexSubImage2D");
	if (sub) DobbyHook(sub, (void*)new_glTexSubImage2D, (void**)&old_glTexSubImage2D);
#endif
}

MS_REGISTER(ambience, kAmbienceItems);
MS_REGISTER(skybox, kSkyboxItems, SkyboxStatus);
