#pragma once
// PopCounter portado de GatoClient: cuenta los totems que usa cada jugador, lo
// avisa en tu chat y, al morir, avisa cuantos uso. Con "Mensaje al popear" o
// "Mensaje al morir" tambien lo escribe en el chat del servidor con uno de los
// mensajes de la lista (palabras clave del original: !player!, !pops!,
// !totem!, !clientname!; $ en lugar de §).
//
// Se detecta por las dos vias del original:
//  - el sonido del totem (LevelEventPacket SoundTotemUsed 1052), la opcion por
//    defecto de GatoClient: el servidor lo manda a todos los que estan cerca,
//    con la posicion del que lo uso, y se le asigna al jugador mas cercano.
//  - el ActorEventPacket TALISMAN_ACTIVATE (65), el que dibuja la animacion,
//    con el runtime id exacto. Varios servidores solo se lo mandan al que lo
//    uso, por eso no alcanza solo (asi no contaba los pops de los demas).
// Un pop que llega por las dos vias cuenta una vez. La muerte llega como
// ActorEvent DEATH (3) o con la vida en 0.
//
// Tus propios pops salen solo del ActorEvent (el servidor siempre te lo manda:
// es el que dibuja la animacion). Antes el sonido se le daba al jugador mas
// cercano, y peleando cuerpo a cuerpo tu sonido caia en el rival (o el suyo en
// ti) porque las posiciones remotas llegan con retraso. Ahora cada sonido
// espera unos ms: si en ese tiempo llego tu ActorEvent, el sonido mas cercano a
// ti es el de ese totem y se descarta; los demas van al rival mas cercano sin
// contarte nunca a ti. El emparejamiento mira tambien los sonidos que aun
// esperan (si no, el sonido de un rival que popea justo antes se llevaba tu
// ActorEvent y tu sonido acababa en el rival) y un sonido que esta tan cerca de
// ti como del rival se descarta en vez de adivinar.
//
// El servidor pone tu sonido donde te tenia el (tu posicion de hace un ping),
// no donde estas ahora: con knockback de cristales, strafe o ping alto tu
// sonido quedaba mas cerca del rival, el emparejamiento lo saltaba por no estar
// "mas cerca de ti" y acababa contado como pop del rival. Ahora la distancia a
// ti es la minima a tus posiciones de los ultimos kPopSelfTrail ms, y tu
// ActorEvent se queda con el sonido mas cercano a ese recorrido aunque el rival
// este aun mas cerca (el ActorEvent dice que ese totem fue tuyo).

#include <unordered_map>

#if defined(__aarch64__)
namespace GatyoPop {
	enum : uintptr_t {
		HandleActorEvent = 0x6DBAFB0,  // ClientNetworkHandler::handle(NetworkIdentifier const&, ActorEventPacket const&)
		HandleLevelEvent = 0x6DBB6C0,  // ClientNetworkHandler::handle(NetworkIdentifier const&, LevelEventPacket const&) (slot 0x198)
		LevelUsable = 0xD6B0C28,       // lo que ese handler comprueba del Level antes de buscar el actor
	};
	static const int kHandlerReady = 144;              // ClientNetworkHandler: bandera que el handler mira primero
	static const int kHandlerLevel = 160;              // ClientNetworkHandler -> Level*
	static const int kLevelGetRuntimeEntity = 0x1E8;   // vtable de Level: getRuntimeEntity(ActorRuntimeID, bool)
	static const int kPacketRuntimeId = 48;            // ActorEventPacket: runtime id del actor
	static const int kPacketEvent = 56;                // ActorEventPacket: ActorEvent (uint8)
	static const uint8_t kEventDeath = 3;
	static const uint8_t kEventTotem = 65;             // TALISMAN_ACTIVATE
	static const int kTypePlayer = 319;                // getEntityTypeId() de un jugador
	static const int kLevelPacketEvent = 44;           // LevelEventPacket: LevelEvent (int)
	static const int kLevelPacketPos = 48;             // LevelEventPacket: posicion (vec3)
	static const int kLevelEventTotemSound = 1052;     // SoundTotemUsed
	static const float kTotemSoundRadius = 4.0f;       // bloques del sonido al jugador (la posicion remota llega con retraso)
	static const float kSelfSoundRadius = 3.0f;        // tu sonido, medido contra tu recorrido reciente: aunque el rival este mas cerca
	static const float kPlayerEyeHeight = 1.62f;       // getPosition() de un jugador esta a la altura de los ojos
}
#endif

typedef std::chrono::steady_clock::time_point PopTime;
static std::unordered_map<std::string, int> g_popCounts;  // nombre -> totems desde su ultima muerte
// ultimo pop por nombre (hora de llegada de la señal): el sonido y el
// ActorEvent del mismo totem llegan juntos
struct PopSignal { PopTime at; bool actorEvent; };
static std::unordered_map<std::string, std::vector<PopSignal>> g_popLastSignal;
static const auto kPopSignalMerge = std::chrono::milliseconds(600);
// sonidos de totem esperando a saber de quien son
struct PopSound {
	vec3_t pos;
	PopTime at;
	bool self = false;  // ya emparejado con un pop tuyo: no es de nadie mas
	float selfDistance = FLT_MAX, otherDistance = FLT_MAX, nextDistance = FLT_MAX;
	std::string other;  // candidato al llegar el paquete, no 600 ms despues
};
static std::vector<PopSound> g_popSounds;
static std::vector<PopTime> g_popSelfEvents;  // tus pops por ActorEvent, aun sin su sonido
// tus posiciones (ojos) de cada tick: el sonido trae la que tenia el servidor
struct PopTrailPoint { PopTime at; vec3_t eye; };
static std::vector<PopTrailPoint> g_popSelfTrail;
static const auto kPopSelfTrail = std::chrono::milliseconds(500);   // cubre pings de hasta ~400 ms
static const auto kPopSoundWait = std::chrono::milliseconds(600);   // tolerar paquetes tardios antes de atribuir el sonido
static const auto kPopSelfMatch = std::chrono::milliseconds(600);   // ventana para emparejar tu pop con su sonido
static size_t g_popMessageNext = 0, g_popDeathNext = 0;

#if defined(__aarch64__)
static bool PopSoundIsOpponent(const PopSound& sound) {
	return !sound.self && !sound.other.empty() && sound.otherDistance < GatyoPop::kTotemSoundRadius &&
	       sound.selfDistance > sound.otherDistance + 0.75f && sound.nextDistance > sound.otherDistance + 0.75f;
}
static void PopCounterOnNetPop(const std::string& name, bool self, bool allowPublic, PopTime at, bool actorEvent = true);
#endif

void VisualsOnPop(const std::string& name, bool self);  // visuals_gatyo.h (sesion)
void CharmsOnPop(const std::string& name, bool self);   // charms_gatyo.h (fantasma)
void CharmsOnDeath(const std::string& name, bool self); // charms_gatyo.h (efecto)
void GaxMindOnPop(const std::string& name, bool self);   // gaxmind_gatyo.h (memoria del rival)
void GaxMindOnDeath(const std::string& name, bool self);
void NetCaptureContext(void* callback, void* source);  // netinject_gatyo.h
bool FakePlayerIsNpc(Actor* actor);                    // fakeplayer_gatyo.h

// La cuenta tambien la usan los nametags del ESP, el TargetHUD, la sesion y
// los Charms; los avisos al chat siguen siendo solo del PopCounter.
static bool PopTracking() {
	return popCounter || (esp && espPops) || targetHud || sessionHud || charms;
}

// Al salir del mundo.
void PopCounterReset() {
	g_popCounts.clear();
	g_popLastSignal.clear();
	g_popSounds.clear();
	g_popSelfEvents.clear();
	g_popSelfTrail.clear();
}

static bool PopIsFriend(const std::string& name) {
	return std::find(friendList.begin(), friendList.end(), name) != friendList.end();
}

static const char* PopTotemWord(int pops) {
	return T(pops == 1 ? S_PopTotem : S_PopTotems);
}

static void PopShow(const std::string& text) {
	if (localPlayer) localPlayer->displayClientMessage(text, "");
}

// Uno de la lista (al azar o en orden), sin los vacios.
static std::string PopPickMessage(const std::vector<std::string>& list, size_t& next) {
	std::lock_guard<std::mutex> lock(g_textMutex);
	std::vector<const std::string*> usable;
	for (const std::string& message : list) {
		if (!message.empty()) usable.push_back(&message);
	}
	if (usable.empty()) return "";
	size_t pick;
	if (popRandomMessage) {
		static std::mt19937 rng{std::random_device{}()};
		pick = std::uniform_int_distribution<size_t>(0, usable.size() - 1)(rng);
	} else {
		pick = next++ % usable.size();
	}
	return *usable[pick];
}

static std::string PopFormat(std::string text, const std::string& name, int pops) {
	std::string clientName;
	{
		std::lock_guard<std::mutex> lock(g_textMutex);
		clientName = chatClientName.empty() ? "Savage" : chatClientName;
	}
	auto replaceAll = [&text](const std::string& from, const std::string& to) {
		for (size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) text.replace(at, from.size(), to);
	};
	replaceAll("$", "§");
	replaceAll("!clientname!", clientName);
	replaceAll("!player!", name);
	replaceAll("!pops!", std::to_string(pops));
	replaceAll("!totem!", pops == 1 ? "totem" : "totems");
	return text;
}

static void PopSendPublic(const std::vector<std::string>& list, size_t& next, const std::string& name, int pops) {
	std::string message = PopPickMessage(list, next);
	if (!message.empty()) QueueSend(PopFormat(message, name, pops));
}

// `allowPublic` en false (jugador falso) nunca escribe en el chat del servidor.
static void PopCounterOnPop(const std::string& name, bool self, bool allowPublic = true) {
	if (name.empty()) return;
	int pops = ++g_popCounts[name];
	VisualsOnPop(name, self);
	CharmsOnPop(name, self);
	GaxMindOnPop(name, self);
	if (!popCounter) return;
	if (self) {
		if (popCountSelf) PopShow(TF(S_PopChatSelf, pops, PopTotemWord(pops)));
		return;
	}
	if (PopIsFriend(name)) {
		if (popCountFriends) PopShow(TF(S_PopChatPop, "§9", name.c_str(), pops, PopTotemWord(pops)));
		return;
	}
	PopShow(TF(S_PopChatPop, "§c", name.c_str(), pops, PopTotemWord(pops)));
	if (popSendPop && allowPublic) PopSendPublic(popMessages, g_popMessageNext, name, pops);
}

// Tambien desde NormalTick con la vida en 0: la cuenta se borra, asi que la
// segunda señal de la misma muerte no repite el aviso.
void PopCounterOnDeath(const std::string& name, bool self, bool allowPublic = true) {
	for (PopSound& sound : g_popSounds) {
#if defined(__aarch64__)
		// Puede morir antes de vencer la espera del sonido. Contar primero
		// sus pops pendientes para que el aviso de muerte no desaparezca.
		if (!self && sound.other == name && PopSoundIsOpponent(sound))
			PopCounterOnNetPop(name, false, allowPublic, sound.at, false);
#endif
		if ((self && sound.selfDistance <= sound.otherDistance + 0.75f) || sound.other == name) sound.self = true;
	}
	g_popLastSignal.erase(name);
	CharmsOnDeath(name, self);  // repite cada tick con la vida en 0: los Charms lo filtran
	GaxMindOnDeath(name, self);  // la Mente tambien filtra
	auto it = g_popCounts.find(name);
	if (it == g_popCounts.end()) return;
	int pops = it->second;
	g_popCounts.erase(it);
	if (pops <= 0 || !popCounter) return;
	if (self) {
		if (popCountSelf) PopShow(TF(S_PopChatSelfDeath, pops, PopTotemWord(pops)));
		return;
	}
	bool isFriend = PopIsFriend(name);
	PopShow(TF(S_PopChatDeath, isFriend ? "§c[-]" : "§a[+]", isFriend ? "§9" : "§c", name.c_str(), pops, PopTotemWord(pops)));
	if (!isFriend && popSendDeath && allowPublic) PopSendPublic(popDeathMessages, g_popDeathNext, name, pops);
}

#if defined(__aarch64__)
void OffhandOnSelfPop(LocalPlayer* player);  // offhand_engines_gatyo.h
void OffhandOnSelfDeath(LocalPlayer* player, const char* how);  // offhand_engines_gatyo.h

// Un pop que llego del servidor (sonido o ActorEvent). `at`: cuando llego la
// señal (el sonido se resuelve unos ms despues).
static void PopCounterOnNetPop(const std::string& name, bool self, bool allowPublic, PopTime at, bool actorEvent) {
	auto& signals = g_popLastSignal[name];
	PopTime now = std::chrono::steady_clock::now();
	signals.erase(std::remove_if(signals.begin(), signals.end(), [&](const PopSignal& s) {
		return now - s.at > kPopSignalMerge + kPopSoundWait;
	}), signals.end());
	// Emparejar una señal de cada tipo, una sola vez. Dos ActorEvent
	// consecutivos son dos pops aunque lleguen juntos tras un pico de lag.
	for (auto it = signals.begin(); it != signals.end(); ++it) {
		auto gap = at > it->at ? at - it->at : it->at - at;
		if (it->actorEvent != actorEvent && gap <= kPopSignalMerge) {
			signals.erase(it);
			return;
		}
	}
	signals.push_back({at, actorEvent});
	PopCounterOnPop(name, self, allowPublic);
}

// Lo que el handler del juego comprueba antes de procesar el paquete.
static bool PopHandlerReady(char* handler) {
	uint8_t* ready = *(uint8_t**)(handler + GatyoPop::kHandlerReady);
	void* level = *(void**)(handler + GatyoPop::kHandlerLevel);
	if (!ready || !*ready || !level) return false;
	static auto usable = (bool (*)(void*))getAbsoluteAddress(MineLib, GatyoPop::LevelUsable);
	return usable(level);
}

static void PopCounterOnActorEvent(char* handler, char* packet) {
	uint8_t event = *(uint8_t*)(packet + GatyoPop::kPacketEvent);
	if (event != GatyoPop::kEventTotem && event != GatyoPop::kEventDeath) return;
	if (!PopHandlerReady(handler)) return;
	void* level = *(void**)(handler + GatyoPop::kHandlerLevel);
	typedef Actor* (*GetRuntimeEntity)(void*, uint64_t, bool);
	GetRuntimeEntity getEntity = (*(GetRuntimeEntity**)level)[GatyoPop::kLevelGetRuntimeEntity / 8];
	uint64_t runtimeId = *(uint64_t*)(packet + GatyoPop::kPacketRuntimeId);
	Actor* actor = getEntity(level, runtimeId, false);
	bool player = actor && actor->getEntityTypeId() == GatyoPop::kTypePlayer;
	bool self = player && localPlayer && actor == (Actor*)localPlayer;
	if (!PopTracking()) return;
	std::string name = player ? ((Player*)actor)->getName() : "";
	__android_log_print(ANDROID_LOG_INFO, "Savage", "pop: ActorEvent %d rid=%llu -> %s", event,
		(unsigned long long)runtimeId, player ? name.c_str() : (actor ? "(no jugador)" : "(sin actor)"));
	if (!player) return;
	bool allowPublic = name != kFakePlayerName;  // el jugador falso nunca sale al chat del servidor
	if (event != GatyoPop::kEventTotem) {
		PopCounterOnDeath(name, self, allowPublic);
		return;
	}
	PopTime now = std::chrono::steady_clock::now();
	if (self) {
		g_popSelfEvents.push_back(now);
	}
	PopCounterOnNetPop(name, self, allowPublic, now);
}

// Distancia del sonido al cuerpo del jugador (getPosition() esta en los ojos;
// el servidor manda la posicion en los pies o en los ojos segun cual sea).
static float PopEyeDistance(const vec3_t& eye, const vec3_t& at) {
	float dx = eye.x - at.x, dz = eye.z - at.z;
	float dy = ImClamp(at.y, eye.y - GatyoPop::kPlayerEyeHeight, eye.y) - at.y;
	return sqrtf(dx * dx + dy * dy + dz * dz);
}

static float PopSoundDistance(Player* player, const vec3_t& at) {
	vec3_t* eye = player ? player->getPosition() : nullptr;
	return eye ? PopEyeDistance(*eye, at) : FLT_MAX;
}

// Contra ti: la mas corta a donde estas y a donde estuviste hace poco.
static float PopSelfSoundDistance(LocalPlayer* lp, const vec3_t& at, PopTime now) {
	float best = PopSoundDistance((Player*)lp, at);
	for (const PopTrailPoint& p : g_popSelfTrail) {
		if (now - p.at <= kPopSelfTrail) best = fminf(best, PopEyeDistance(p.eye, at));
	}
	return best;
}

// El sonido trae la posicion del que uso el totem. Se guarda y se resuelve en
// PopCounterOnTick, cuando ya paso la espera.
static void PopCounterOnLevelEvent(char* handler, char* packet) {
	if (*(int*)(packet + GatyoPop::kLevelPacketEvent) != GatyoPop::kLevelEventTotemSound) return;
	if (!localPlayer || !PopHandlerReady(handler)) return;
	vec3_t at = *(vec3_t*)(packet + GatyoPop::kLevelPacketPos);
	if (!std::isfinite(at.x) || !std::isfinite(at.y) || !std::isfinite(at.z)) return;
	PopSound sound{at, std::chrono::steady_clock::now(), false};
	sound.selfDistance = PopSelfSoundDistance(localPlayer, at, sound.at);
	Level* level = localPlayer->getLevel();
	GameplayUserManager* users = level ? level->getGameplayUserManager() : nullptr;
	if (!users) return;
	users->forEachActivePlayer([&](Player& player) {
		if (&player == (Player*)localPlayer || FakePlayerIsNpc(&player)) return true;
		float d = PopSoundDistance(&player, at);
		if (d < sound.otherDistance) {
			sound.nextDistance = sound.otherDistance;
			sound.otherDistance = d;
			sound.other = player.getName();
		} else if (d < sound.nextDistance) sound.nextDistance = d;
		return true;
	}, true);
	if (g_popSounds.size() < 256) g_popSounds.push_back(std::move(sound));
}

// Desde NormalTick (hilo del juego, el mismo que procesa los paquetes).
void PopCounterOnTick(LocalPlayer* lp) {
	PopTime now = std::chrono::steady_clock::now();
	g_popSelfTrail.erase(std::remove_if(g_popSelfTrail.begin(), g_popSelfTrail.end(),
		[&](const PopTrailPoint& p) { return now - p.at > kPopSelfTrail; }), g_popSelfTrail.end());
	if (lp && PopTracking()) {
		const vec3_t* eye = lp->getPosition();
		if (eye && std::isfinite(eye->x) && std::isfinite(eye->y) && std::isfinite(eye->z) && g_popSelfTrail.size() < 64)
			g_popSelfTrail.push_back({now, *eye});
	}
	// tus pops sin sonido ya no van a emparejarse con nada
	g_popSelfEvents.erase(std::remove_if(g_popSelfEvents.begin(), g_popSelfEvents.end(),
		[&](const PopTime& t) { return now - t > kPopSelfMatch + kPopSoundWait; }), g_popSelfEvents.end());
	if (g_popSounds.empty()) return;
	if (!PopTracking() || !lp) {
		g_popSounds.clear();
		return;
	}
	// 1) cada pop tuyo marca como tuyo el sonido mas cercano a ti de su ventana,
	// este ya listo o todavia esperando. Si solo se miraran los listos, el
	// sonido de un rival que popea justo antes se llevaba tu pop y el tuyo,
	// al llegar a su turno, caia en el rival. Se espera a que algun sonido de la
	// ventana este listo: asi el tuyo ya tuvo tiempo de llegar.
	// No se exige que el sonido este mas lejos del rival: el ActorEvent ya dice
	// que hubo un totem tuyo, y tu sonido puede caer junto al rival (tu posicion
	// en el servidor va atrasada). Gana el mas cercano a tu recorrido; a igual
	// distancia, el que llego mas pegado al ActorEvent (llegan en el mismo lote).
	for (auto event = g_popSelfEvents.begin(); event != g_popSelfEvents.end();) {
		PopSound* best = nullptr;
		bool anyReady = false;
		float bestScore = FLT_MAX;
		for (PopSound& sound : g_popSounds) {
			if (sound.self) continue;
			bool near = sound.selfDistance <= GatyoPop::kSelfSoundRadius;
			bool nearer = sound.selfDistance <= GatyoPop::kTotemSoundRadius && sound.selfDistance <= sound.otherDistance + 0.75f;
			if (!near && !nearer) continue;  // lejos de todo tu recorrido: de otro aunque hayas popeado
			auto gap = sound.at > *event ? sound.at - *event : *event - sound.at;
			if (gap > kPopSelfMatch) continue;
			if (now - sound.at >= kPopSoundWait) anyReady = true;
			float score = sound.selfDistance + 0.5f * std::chrono::duration<float>(gap).count();
			if (score < bestScore) {
				bestScore = score;
				best = &sound;
			}
		}
		if (best && anyReady) {
			best->self = true;
			event = g_popSelfEvents.erase(event);
		} else {
			++event;
		}
	}

	std::vector<PopSound> ready;
	for (auto it = g_popSounds.begin(); it != g_popSounds.end();) {
		if (now - it->at >= kPopSoundWait) {
			ready.push_back(*it);
			it = g_popSounds.erase(it);
		} else {
			++it;
		}
	}
	if (ready.empty()) return;
	for (const PopSound& sound : ready) {
		// El sonido no identifica al actor. No adivinar en melee ni entre
		// rivales superpuestos; tus pops solo los confirma tu ActorEvent.
		if (!PopSoundIsOpponent(sound)) continue;
		PopCounterOnNetPop(sound.other, false, true, sound.at, false);
	}
}

void (*old_HandleActorEvent)(void* handler, void* source, void* packet);
void HandleActorEvent(void* handler, void* source, void* packet) {
	NetCaptureContext(handler, source);
	LocalPlayer* popped = nullptr;
	LocalPlayer* died = nullptr;  // muerte propia: el Offhand arma el reporte del tfail
	uint8_t selfEvent = *(uint8_t*)((char*)packet + GatyoPop::kPacketEvent);
	if (!panic && offhand && (selfEvent == GatyoPop::kEventTotem || selfEvent == GatyoPop::kEventDeath) &&
	    localPlayer && PopHandlerReady((char*)handler)) {
		void* level = *(void**)((char*)handler + GatyoPop::kHandlerLevel);
		using GetEntity = Actor* (*)(void*, uint64_t, bool);
		auto getEntity = (*(GetEntity**)level)[GatyoPop::kLevelGetRuntimeEntity / 8];
		if (getEntity(level, *(uint64_t*)((char*)packet + GatyoPop::kPacketRuntimeId), false) == (Actor*)localPlayer) {
			if (selfEvent == GatyoPop::kEventTotem) popped = localPlayer;
			else died = localPlayer;
		}
	}
	// La muerte se cuenta antes de que el juego quite el actor.
	if (!panic && PopTracking()) PopCounterOnActorEvent((char*)handler, (char*)packet);
	old_HandleActorEvent(handler, source, packet);
	// El juego ya proceso el consumo: no puede borrar el refill local al
	// terminar su handler. La transaccion sigue esperando ACK del servidor.
	if (popped) OffhandOnSelfPop(popped);
	if (died) OffhandOnSelfDeath(died, "ActorEvent muerte");
}

void (*old_HandleLevelEvent)(void* handler, void* source, void* packet);
void HandleLevelEvent(void* handler, void* source, void* packet) {
	if (!panic && PopTracking()) PopCounterOnLevelEvent((char*)handler, (char*)packet);
	old_HandleLevelEvent(handler, source, packet);
}
#else
void PopCounterOnTick(LocalPlayer*) {}
#endif

// Ajustes (pestaña PopCounter de Combate y fila del ClickGUI). `narrow` pone
// cada control en su linea, para las ventanas del ClickGUI.
void DrawPopCounterSettings(float width, bool narrow) {
	ModToggle(MOD_popCountSelf);
	if (!narrow) ImGui::SameLine();
	ModToggle(MOD_popCountFriends);
	ModToggle(MOD_popSendPop);
	if (!narrow) ImGui::SameLine();
	ModToggle(MOD_popSendDeath);
	if (!popSendPop && !popSendDeath) return;
	ModToggle(MOD_popRandomMessage);
	MutedText(T(S_TipPopMessages));
	if (popSendPop) {
		if (narrow) MutedText(T(S_PopMessages));
		else SectionTitle(S_PopMessages);
		DrawTextList(popMessages, S_PopMessageTitle, width);
	}
	if (popSendDeath) {
		if (narrow) MutedText(T(S_PopDeathMessages));
		else SectionTitle(S_PopDeathMessages);
		DrawTextList(popDeathMessages, S_PopMessageTitle, width);
	}
}
