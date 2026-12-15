#pragma once
// NoRender de GatoClient: deja de dibujar entidades, bloques con entidad
// (cofres, carteles, cabezas...), particulas y clima. Igual que el original,
// usa las opciones de desarrollador del juego, que el render de 1.21.111 sigue
// leyendo en cada frame (LevelRendererPlayer: getOption(0x117..0x11B) y
// BoolOption::getValue).
//
// Las opciones estan en Options como un arreglo de Option* en +0x18 indexado
// por OptionID (BaseOptions::getOption, 0x6C6A658). El valor de un BoolOption
// esta en +0x10; si otra opcion la reemplaza (info +8 -> +0x148) vale la de
// esa, como en BoolOption::getValue (0xA061EFC).
//
// Solo se tocan mientras estas en un mundo y se devuelven a "apagado" al salir,
// al apagar el modulo o con el boton de panico.

#include <sys/uio.h>

#if defined(__aarch64__)
namespace GatyoNoRender {
	enum : uintptr_t {
		OptionsVtable = 0x1003B608,  // _ZTV7Options + 0x10
	};
	static const int kClientOptions = 0x338;  // ClientInstance -> Options* (asi lo lee LevelRendererPlayer)
	static const int kOptionsArray = 0x18, kOptionInfo = 0x8, kInfoOverride = 0x148, kBoolValue = 0x10;
	static const int kIds[4] = {
		0x117,  // options.dev_disableRenderEntities
		0x118,  // options.dev_disableRenderBlockEntities
		0x119,  // options.dev_disableRenderParticles
		0x11B,  // options.dev_disableRenderWeather
	};
}

// Lectura que falla en vez de crashear si la direccion no es valida.
static bool GatyoSafeRead(uintptr_t address, void* out, size_t size) {
	struct iovec local = {out, size}, remote = {(void*)address, size};
	return process_vm_readv(getpid(), &local, 1, &remote, 1, 0) == (ssize_t)size;
}

static uintptr_t g_noRenderOptions = 0;
static bool* g_noRenderValues[4] = {};
static bool g_noRenderApplied[4] = {};
static int g_noRenderRetry = 0;

static bool NoRenderIsOptions(uintptr_t p) {
	uintptr_t vtable = 0;
	return p && (p & 7) == 0 && GatyoSafeRead(p, &vtable, 8) && vtable == OffhandBase() + GatyoNoRender::OptionsVtable;
}

// Options del ClientInstance: primero donde lo lee el render y, si no esta,
// en cualquier campo de los primeros 4 KB.
static uintptr_t NoRenderFindOptions(ClientInstance* ci) {
	uintptr_t base = (uintptr_t)ci, p = 0;
	if (GatyoSafeRead(base + GatyoNoRender::kClientOptions, &p, 8) && NoRenderIsOptions(p)) return p;
	for (int offset = 8; offset < 0x1000; offset += 8) {
		if (GatyoSafeRead(base + offset, &p, 8) && NoRenderIsOptions(p)) {
			__android_log_print(ANDROID_LOG_INFO, "Savage", "norender: Options en ClientInstance+0x%x", offset);
			return p;
		}
	}
	return 0;
}

static bool* NoRenderOptionValue(uintptr_t options, int id) {
	uintptr_t option = 0;
	if (!GatyoSafeRead(options + GatyoNoRender::kOptionsArray + id * 8, &option, 8) || !option) return nullptr;
	for (int depth = 0; depth < 8; depth++) {
		uintptr_t info = 0, replacement = 0;
		if (!GatyoSafeRead(option + GatyoNoRender::kOptionInfo, &info, 8) || !info) break;
		if (!GatyoSafeRead(info + GatyoNoRender::kInfoOverride, &replacement, 8) || !replacement) break;
		option = replacement;
	}
	return (bool*)(option + GatyoNoRender::kBoolValue);
}

// Desde ClientInstance::onTick, antes del corte por panico.
void NoRenderOnClientTick(ClientInstance* ci) {
	bool active = noRender && !panic && !inMenu;
	bool want[4] = {active && noRenderEntities, active && noRenderBlockEntities, active && noRenderParticles, active && noRenderWeather};
	bool needed = false;
	for (int i = 0; i < 4; i++) needed = needed || want[i] || g_noRenderApplied[i];
	if (!needed || !ci) return;
	if (!g_noRenderOptions) {
		if (g_noRenderRetry > 0) {
			g_noRenderRetry--;
			return;
		}
		g_noRenderOptions = NoRenderFindOptions(ci);
		if (!g_noRenderOptions) {
			__android_log_print(ANDROID_LOG_WARN, "Savage", "norender: no se encontraron las opciones del juego");
			g_noRenderRetry = 200;  // ~10 s
			return;
		}
		for (int i = 0; i < 4; i++) g_noRenderValues[i] = NoRenderOptionValue(g_noRenderOptions, GatyoNoRender::kIds[i]);
		__android_log_print(ANDROID_LOG_INFO, "Savage", "norender: Options %p, valores %p %p %p %p", (void*)g_noRenderOptions,
			(void*)g_noRenderValues[0], (void*)g_noRenderValues[1], (void*)g_noRenderValues[2], (void*)g_noRenderValues[3]);
	}
	for (int i = 0; i < 4; i++) {
		bool* value = g_noRenderValues[i];
		if (!value) continue;
		// tambien si el juego lo volvio a poner por su cuenta
		if (want[i] != g_noRenderApplied[i] || (want[i] && !*value)) *value = want[i];
		g_noRenderApplied[i] = want[i];
	}
}
#else
void NoRenderOnClientTick(ClientInstance*) {}
#endif
