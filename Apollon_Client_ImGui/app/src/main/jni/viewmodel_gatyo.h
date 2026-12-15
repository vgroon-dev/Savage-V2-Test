#pragma once
// ViewModel y SwingSpeed portados de GatoClient.
//
// ViewModel (RenderItemInHandHook / RenderItemInOffhandHook de PC): antes de
// dibujar cada mano se cambia la matriz de arriba de la pila del mundo por
// matriz * trasladar * rotar * escalar, y al volver se deja como estaba. En PC
// el hook va en ItemInHandRenderer::render y pisa la matriz de la segunda mano
// con la guardada; aca se engancha cada mano por separado, asi el ajuste de
// pantallas angostas que hace el juego antes de la segunda mano se conserva.
// La rotacion existia en los ajustes de PC pero el original no la aplicaba.
//
// SwingSpeed (MobSwingDurationHook): Mob::getCurrentSwingDuration devuelve los
// ticks que dura la animacion de golpe (6 normal, menos con Prisa, 8 + 2 por
// nivel con Fatiga); para el jugador local devuelve el valor elegido. Solo
// cambia la animacion: el servidor no la ve.
//
// Direcciones de 1.21.111 arm64 (IDA):
//   ItemInHandRenderer::render              0x7BD3040 (ctx, flags): chequea el emote wheel,
//                                           dibuja la segunda mano dentro de un push y despues la principal
//   ItemInHandRenderer::renderMainhand      0x7BD3DC8 (ctx, Player&, flags): item de this + 56
//   ItemInHandRenderer::renderOffhandItem   0x7BD0CC0 (ctx, Player&, flags): item de this + 208
//   Mob::getCurrentSwingDuration            0xC86D718 (lee MobEffect::DIG_SPEED 0x10717338 y DIG_SLOWDOWN 0x10717340)
//   pila del mundo: ctx + 40 -> + 24 -> + 72 (sub_6AE57BC); es un std::deque<mat4> con
//   el mapa de bloques en + 8, inicio en + 32, tamano en + 40 y "sucio" en + 64
//   (MatrixStack::push 0xE80951C, pop 0xE809B78; bloques de 64 matrices).

#if defined(__aarch64__)
namespace GatyoViewModel {
	enum : uintptr_t {
		RenderMainhand = 0x7BD3DC8,
		RenderOffhand = 0x7BD0CC0,
		SwingDuration = 0xC86D718,
	};
	static const int kCtxScreen = 40;   // BaseActorRenderContext -> ScreenContext*
	static const int kScreenCamera = 24;
	static const int kCameraWorldStack = 72;
	static const int kStackMap = 8, kStackStart = 32, kStackSize = 40, kStackDirty = 64;
}

static char* VmWorldStack(void* ctx) {
	if (!ctx) return nullptr;
	char* screen = *(char**)((char*)ctx + GatyoViewModel::kCtxScreen);
	char* camera = screen ? *(char**)(screen + GatyoViewModel::kScreenCamera) : nullptr;
	return camera ? camera + GatyoViewModel::kCameraWorldStack : nullptr;
}

// La matriz de arriba (la que usa lo que se dibuja ahora); nullptr si la pila esta vacia.
static glm::mat4* VmTop(char* stack) {
	if (!stack) return nullptr;
	size_t start = *(size_t*)(stack + GatyoViewModel::kStackStart);
	size_t size = *(size_t*)(stack + GatyoViewModel::kStackSize);
	char** map = *(char***)(stack + GatyoViewModel::kStackMap);
	if (!size || !map) return nullptr;
	size_t n = start + size - 1;
	char* block = map[n >> 6];
	return block ? (glm::mat4*)(block + ((n & 63) << 6)) : nullptr;
}

static glm::mat4 VmTransform(const glm::mat4& m, const float* pos, const float* rot, const float* scale) {
	glm::mat4 out = glm::translate(m, glm::vec3(pos[0], pos[1], pos[2]));
	if (rot[0] != 0.0f) out = glm::rotate(out, glm::radians(rot[0]), glm::vec3(1, 0, 0));
	if (rot[1] != 0.0f) out = glm::rotate(out, glm::radians(rot[1]), glm::vec3(0, 1, 0));
	if (rot[2] != 0.0f) out = glm::rotate(out, glm::radians(rot[2]), glm::vec3(0, 0, 1));
	return glm::scale(out, glm::vec3(scale[0], scale[1], scale[2]));
}

// Dibuja una mano con la matriz cambiada y la deja como estaba.
template <typename Fn>
static void* VmRenderHand(void* ctx, const float* pos, const float* rot, const float* scale, Fn draw) {
	char* stack = (viewModel && !panic) ? VmWorldStack(ctx) : nullptr;
	glm::mat4* top = VmTop(stack);
	if (!top) return draw();
	glm::mat4 saved = *top;
	*top = VmTransform(saved, pos, rot, scale);
	*(uint8_t*)(stack + GatyoViewModel::kStackDirty) = 1;
	void* result = draw();
	// draw() hace su propio push/pop: la de arriba vuelve a ser la nuestra
	if (VmTop(stack) == top) {
		*top = saved;
		*(uint8_t*)(stack + GatyoViewModel::kStackDirty) = 1;
	}
	return result;
}

void* (*old_ItemInHand_renderMainhand)(void* self, void* ctx, void* player, uint32_t flags);
void* ItemInHand_renderMainhand(void* self, void* ctx, void* player, uint32_t flags) {
	return VmRenderHand(ctx, vmMainPos, vmMainRot, vmMainScale,
		[&] { return old_ItemInHand_renderMainhand(self, ctx, player, flags); });
}

void* (*old_ItemInHand_renderOffhand)(void* self, void* ctx, void* player, uint32_t flags);
void* ItemInHand_renderOffhand(void* self, void* ctx, void* player, uint32_t flags) {
	return VmRenderHand(ctx, vmOffPos, vmOffRot, vmOffScale,
		[&] { return old_ItemInHand_renderOffhand(self, ctx, player, flags); });
}

int (*old_Mob_getCurrentSwingDuration)(void* mob);
int Mob_getCurrentSwingDuration(void* mob) {
	if (swingSpeed && !panic && localPlayer && mob == (void*)localPlayer) return ImClamp(swingDuration, 1, 70);
	return old_Mob_getCurrentSwingDuration(mob);
}

static void ViewModelInstallHooks() {
	A64HookFunction((void*)getAbsoluteAddress(MineLib, GatyoViewModel::RenderMainhand), (void*)ItemInHand_renderMainhand, (void**)&old_ItemInHand_renderMainhand);
	A64HookFunction((void*)getAbsoluteAddress(MineLib, GatyoViewModel::RenderOffhand), (void*)ItemInHand_renderOffhand, (void**)&old_ItemInHand_renderOffhand);
	A64HookFunction((void*)getAbsoluteAddress(MineLib, GatyoViewModel::SwingDuration), (void*)Mob_getCurrentSwingDuration, (void**)&old_Mob_getCurrentSwingDuration);
}
#else
static void ViewModelInstallHooks() {}
#endif

