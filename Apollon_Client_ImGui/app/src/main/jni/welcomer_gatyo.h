#pragma once
// Welcomer: saluda a los jugadores que entran al servidor y se despide de los
// que salen. Sale de la lista de jugadores del servidor (PlayerListPacket), no
// de los jugadores cargados cerca: avisa aunque esten lejos.
//
// Solo con tu chat muestra "[+] nombre entro" / "[-] nombre salio". Con "En el
// chat del servidor" manda uno de los mensajes de la lista (!player!,
// !clientname!, $ en lugar de §), como mucho uno cada "Espera entre mensajes"
// segundos para no caer en el anti-spam.
//
// Al entrar a un mundo el servidor manda la lista entera: lo que llega antes
// del primer tick y en los primeros segundos solo se anota, sin saludar.
//
// Direcciones de libminecraftpe.so 1.21.111 arm64 (IDA):
//   - _ZTV31PacketHandlerDispatcherInstanceI16PlayerListPacketLb0EE slot 2
//     salta al slot 0x308 del handler; en LegacyClientNetworkHandler es
//     0x6DD9AFC (en ClientNetworkHandler ese slot esta vacio).
//   - PlayerListPacket: vector<PlayerListEntry> en + 48 (begin, end), accion
//     en + 72 (0 agregar, 1 quitar). Cada entrada mide 144 bytes: UUID en + 8
//     y el nombre (std::string, solo al agregar) en + 24; el handler mete el
//     de + 48 (xuid) en la lista para los perfiles.

#include <deque>

#if defined(__aarch64__)
namespace GatyoWelcomer {
	enum : uintptr_t {
		HandlePlayerList = 0x6DD9AFC,  // LegacyClientNetworkHandler::handle(NetworkIdentifier const&, PlayerListPacket const&)
	};
	static const int kPacketEntries = 48;
	static const int kPacketAction = 72;
	static const int kEntrySize = 144;
	static const int kEntryUuid = 8;
	static const int kEntryName = 24;
}
#endif

struct WelcomerEvent {
	std::string name;
	bool join;
	double at;
};

static std::unordered_map<std::string, std::string> g_welcomeNames;  // UUID -> nombre
static std::deque<WelcomerEvent> g_welcomeQueue;
static double g_welcomeWorldAt = -1.0;   // primer tick en el mundo (-1 = todavia no)
static double g_welcomeLastSend = -100.0;
static size_t g_welcomeJoinNext = 0, g_welcomeLeaveNext = 0;
static const double kWelcomeGrace = 4.0;     // segundos tras entrar en que solo se anota
static const double kWelcomeMaxAge = 30.0;   // un saludo mas viejo ya no se manda
static const size_t kWelcomeMaxQueue = 6;

static double WelcomerNow() {
	return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Al salir del mundo.
void WelcomerReset() {
	g_welcomeNames.clear();
	g_welcomeQueue.clear();
	g_welcomeWorldAt = -1.0;
}

static bool WelcomerIsFriend(const std::string& name) {
	return std::find(friendList.begin(), friendList.end(), name) != friendList.end();
}

static void WelcomerPush(const std::string& name, bool join) {
	if (!welcomer || panic) return;
	if (!join && !welcomerLeave) return;
	double now = WelcomerNow();
	if (g_welcomeWorldAt < 0.0 || now - g_welcomeWorldAt < kWelcomeGrace) return;
	if (localPlayer && name == localPlayer->getName()) return;
	if (name == kFakePlayerName) return;
	if (welcomerFriendsOnly && !WelcomerIsFriend(name)) return;
	if (g_welcomeQueue.size() >= kWelcomeMaxQueue) g_welcomeQueue.pop_front();
	g_welcomeQueue.push_back({name, join, now});
}

#if defined(__aarch64__)
static void WelcomerOnPlayerList(char* packet) {
	uint8_t action = *(uint8_t*)(packet + GatyoWelcomer::kPacketAction);
	if (action > 1) return;
	char* begin = *(char**)(packet + GatyoWelcomer::kPacketEntries);
	char* end = *(char**)(packet + GatyoWelcomer::kPacketEntries + 8);
	if (!begin || end < begin) return;
	size_t bytes = (size_t)(end - begin);
	if (bytes % GatyoWelcomer::kEntrySize || bytes / GatyoWelcomer::kEntrySize > 2000) return;
	for (char* entry = begin; entry < end; entry += GatyoWelcomer::kEntrySize) {
		std::string uuid(entry + GatyoWelcomer::kEntryUuid, 16);
		if (action == 0) {
			const std::string& name = *(const std::string*)(entry + GatyoWelcomer::kEntryName);
			if (name.empty() || name.size() > 64) continue;
			bool known = g_welcomeNames.count(uuid) > 0;
			g_welcomeNames[uuid] = name;
			if (!known) WelcomerPush(name, true);
		} else {
			auto it = g_welcomeNames.find(uuid);
			if (it == g_welcomeNames.end()) continue;
			std::string name = it->second;
			g_welcomeNames.erase(it);
			WelcomerPush(name, false);
		}
	}
	// GATYO_PROBE: solo los paquetes chicos (altas y bajas sueltas, no la lista inicial)
	if (bytes / GatyoWelcomer::kEntrySize <= 2) {
		__android_log_print(ANDROID_LOG_WARN, "Savage", "welcomer: lista %s %d (%d conocidos)", action ? "quita" : "agrega",
			(int)(bytes / GatyoWelcomer::kEntrySize), (int)g_welcomeNames.size());
	}
}

void (*old_HandlePlayerList)(void* handler, void* source, void* packet);
void HandlePlayerList(void* handler, void* source, void* packet) {
	// el registro se lleva aunque el modulo este apagado: al prenderlo ya sabe
	// quienes estaban
	if (!panic && packet) WelcomerOnPlayerList((char*)packet);
	old_HandlePlayerList(handler, source, packet);
}

void WelcomerInstallHooks() {
	A64HookFunction((void*)getAbsoluteAddress(MineLib, GatyoWelcomer::HandlePlayerList), (void*)HandlePlayerList, (void**)&old_HandlePlayerList);
}
#else
void WelcomerInstallHooks() {}
#endif

// Uno de la lista (al azar o en orden), sin los vacios.
static std::string WelcomerPick(const std::vector<std::string>& list, size_t& next) {
	std::lock_guard<std::mutex> lock(g_textMutex);
	std::vector<const std::string*> usable;
	for (const std::string& message : list) {
		if (!message.empty()) usable.push_back(&message);
	}
	if (usable.empty()) return "";
	size_t pick;
	if (welcomerRandom) {
		static std::mt19937 rng{std::random_device{}()};
		pick = std::uniform_int_distribution<size_t>(0, usable.size() - 1)(rng);
	} else {
		pick = next++ % usable.size();
	}
	return *usable[pick];
}

static std::string WelcomerFormat(std::string text, const std::string& name) {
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
	return text;
}

// Desde NormalTick.
void WelcomerOnNormalTick(LocalPlayer* lp) {
	double now = WelcomerNow();
	if (g_welcomeWorldAt < 0.0) g_welcomeWorldAt = now;
	if (!welcomer || panic) {
		g_welcomeQueue.clear();
		return;
	}
	while (!g_welcomeQueue.empty() && now - g_welcomeQueue.front().at > kWelcomeMaxAge) g_welcomeQueue.pop_front();
	if (g_welcomeQueue.empty()) return;
	if (!welcomerPublic) {
		// en tu chat: todos de una
		for (const WelcomerEvent& e : g_welcomeQueue) {
			lp->displayClientMessage(TF(e.join ? S_WelcomerLocalJoin : S_WelcomerLocalLeave, e.name.c_str()), "");
		}
		g_welcomeQueue.clear();
		return;
	}
	if (now - g_welcomeLastSend < ImClamp(welcomerCooldown, 1, 60)) return;
	WelcomerEvent e = g_welcomeQueue.front();
	g_welcomeQueue.pop_front();
	std::string message = e.join ? WelcomerPick(welcomerJoinMessages, g_welcomeJoinNext) : WelcomerPick(welcomerLeaveMessages, g_welcomeLeaveNext);
	if (message.empty()) return;
	QueueSend(WelcomerFormat(message, e.name));
	g_welcomeLastSend = now;
}

// Ajustes (pestaña Welcomer de Otros y fila del ClickGUI). `narrow`: cada
// control en su linea, para las ventanas del ClickGUI.
void DrawWelcomerSettings(float width, bool narrow) {
	ImGui::PushID("welcomer");
	ModToggle(MOD_welcomerPublic);
	if (!narrow) ImGui::SameLine();
	ModToggle(MOD_welcomerLeave);
	ModToggle(MOD_welcomerFriendsOnly);
	if (welcomerPublic) {
		if (!narrow) ImGui::SameLine();
		ModToggle(MOD_welcomerRandom);
		ImGui::PushItemWidth(width);
		if (narrow) MutedText(T(S_WelcomerCooldown));
		ImGui::SliderInt(narrow ? "##cooldown" : TL(S_WelcomerCooldown), &welcomerCooldown, 1, 60, "%d s");
		Tip(S_TipWelcomerCooldown);
		ImGui::PopItemWidth();
		MutedText(T(S_TipWelcomerMessages));
		if (narrow) MutedText(T(S_WelcomerJoin));
		else SectionTitle(S_WelcomerJoin);
		DrawTextList(welcomerJoinMessages, S_PopMessageTitle, width);
		if (welcomerLeave) {
			if (narrow) MutedText(T(S_WelcomerLeaveList));
			else SectionTitle(S_WelcomerLeaveList);
			DrawTextList(welcomerLeaveMessages, S_PopMessageTitle, width);
		}
	}
	ImGui::PopID();
}
