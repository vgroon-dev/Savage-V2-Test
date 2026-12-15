#pragma once
#include <cstdarg>
// Textos de Gatyo en español e inglés. Cada entrada lleva sus dos idiomas en
// la misma linea para que no se desincronicen. Ningun control del menu usa
// texto fijo: todo pasa por T(), TL() o los nombres del registro de modulos.
//
// Terminos que se dejan igual en ambos idiomas: ESP, FPS, TPS, HUD, Ping, FOV,
// RGB, Keybind y los nombres propios de modulos (KillAura, MobAura, HitBox,
// Xray, Noclip, Strafe, Derp).

#define GATYO_STRINGS(X) \
	/* paginas */ \
	X(PageMovement,        "Movimiento", "Movement") \
	X(PageCombat,          "Combate", "Combat") \
	X(PageBuilding,        "Construcción", "Building") \
	X(PagePlayers,         "Jugadores", "Players") \
	X(PageVisuals,         "Visuales", "Visuals") \
	X(PageHud,             "HUD", "HUD") \
	X(PageAppearance,      "Apariencia", "Appearance") \
	X(PageKeybinds,        "Keybinds", "Keybinds") \
	X(PageOther,           "Otros", "Other") \
	X(PageConfig,          "Configuración", "Config") \
	X(PageInfo,            "Información", "Info") \
	/* comunes */ \
	X(Search,              "Buscar módulos", "Search modules") \
	X(SearchTitle,         "Buscar módulos", "Search modules") \
	X(SearchResults,       "Resultados para \"%s\"", "Results for \"%s\"") \
	X(NoResults,           "No hay módulos que coincidan.", "No modules match.") \
	X(ClearSearch,         "Limpiar", "Clear") \
	X(Favorites,           "Favoritos", "Favorites") \
	X(FavoritesEdit,       "Editar", "Edit") \
	X(FavoriteAdd,         "Fijar en favoritos", "Pin to favorites") \
	X(FavoriteRemove,      "Quitar de favoritos", "Unpin from favorites") \
	X(GoToPage,            "Ir a %s", "Go to %s") \
	X(Reset,               "Restablecer", "Reset") \
	X(ResetSection,        "Restablecer sección", "Reset section") \
	X(ResetAll,            "Restablecer todo", "Reset everything") \
	X(ResetConfirmSection, "¿Restablecer \"%s\" a sus valores por defecto?", "Reset \"%s\" to its default values?") \
	X(ResetConfirmAll,     "¿Restablecer todos los ajustes?\nSe conservan los amigos, los bots, el idioma y los favoritos.", "Reset every setting?\nFriends, bots, language and favorites are kept.") \
	X(Confirm,             "Confirmar", "Confirm") \
	X(Cancel,              "Cancelar", "Cancel") \
	X(Accept,              "Aceptar", "OK") \
	X(Done,                "Listo", "Done") \
	X(NotifySectionReset,  "Sección restablecida: %s", "Section reset: %s") \
	X(NotifyAllReset,      "Todos los ajustes fueron restablecidos", "All settings were reset") \
	X(BlockedByAntiCheat,  "No disponible: hay un anti-cheat de Bedrock activo.", "Unavailable: a Bedrock anti-cheat is active.") \
	X(NotifyAntiCheat,     "Anti-cheat de Bedrock detectado", "Bedrock anti-cheat detected") \
	X(NotifyModuleOn,      "%s: activado", "%s: on") \
	X(NotifyModuleOff,     "%s: desactivado", "%s: off") \
	X(WelcomeChat,         "§l§d[Savage]§r ¡Buena suerte y diviértete!", "§l§d[Savage]§r Client By libhope.so, Have fun!") \
	X(Off,                 "Desactivado", "Off") \
	X(Panic,               "Pánico", "Panic") \
	/* movimiento */ \
	X(TabSpeed,            "Velocidad", "Speed") \
	X(TabOther,            "Otros", "Other") \
	X(TabFly,              "Vuelo", "Flight") \
	X(TabGatoAuraX,        "SavageAura", "SavageAura") \
	X(TabChat,             "Chat", "Chat") \
	X(ChatEmpty,           "(vacío)", "(empty)") \
	X(ChatClientName,      "Nombre del cliente", "Client name") \
	X(ChatFakeNameValue,   "Nombre falso", "Fake name") \
	X(ChatTagLength,       "Largo de la etiqueta", "Tag length") \
	X(TabPopCounter,       "PopCounter", "PopCounter") \
	X(PopMessages,         "Mensajes al popear", "Pop messages") \
	X(PopDeathMessages,    "Mensajes al morir", "Death messages") \
	X(PopMessageTitle,     "Mensaje", "Message") \
	X(TipPopMessages,      "Se manda uno de la lista. Palabras clave: !player! (el jugador), !pops! (tótems que usó), !totem! (totem o totems), !clientname! (el nombre del cliente). Usa $ en lugar de § para los colores.", "One message from the list is sent. Keywords: !player! (the player), !pops! (totems used), !totem! (totem or totems), !clientname! (the client name). Use $ instead of § for colors.") \
	X(PopTotem,            "tótem", "totem") \
	X(PopTotems,           "tótems", "totems") \
	X(PopChatPop,          "§6[!] %s%s§f popeó §b%d§f %s.", "§6[!] %s%s§f popped §b%d§f %s.") \
	X(PopChatSelf,         "§6[!] §9Tú§f popeaste §b%d§f %s.", "§6[!] §9You§f popped §b%d§f %s.") \
	X(PopChatDeath,        "%s %s%s§f murió después de popear §b%d§f %s.", "%s %s%s§f died after popping §b%d§f %s.") \
	X(PopChatSelfDeath,    "§c[-] §9Moriste§f después de popear §b%d§f %s.", "§c[-] §9You§f died after popping §b%d§f %s.") \
	X(ListAdd,             "Agregar", "Add") \
	X(ListRemove,          "Quitar", "Remove") \
	X(TabQuickCommands,    "Comandos rápidos", "Quick commands") \
	X(TipQuickCommands,    "Toca Enviar para mandarlo al instante. Si empieza con / se ejecuta como comando; si no, se manda como mensaje al chat. En Keybinds puedes ponerlos como botones en pantalla.", "Tap Send to send it right away. If it starts with / it runs as a command; otherwise it's sent as a chat message. In Keybinds you can add them as on-screen buttons.") \
	X(QuickCommandTitle,   "Comando rápido", "Quick command") \
	X(QuickSend,           "Enviar", "Send") \
	X(ScreenButtonCommands, "Comandos rápidos (un toque)", "Quick commands (one tap)") \
	X(NotifyQuickSent,     "Enviado: %s", "Sent: %s") \
	X(NotifyQuickNoWorld,  "Entra a un mundo para mandarlo", "Join a world to send it") \
	X(SectionScreenButtons, "Botones en pantalla", "On-screen buttons") \
	X(TipScreenButtons,    "Elige un módulo o un comando rápido y agrégalo: aparece un botón en la pantalla del juego. Tócalo para activar o desactivar el módulo (o mandar el comando) y arrástralo para moverlo.", "Pick a module or a quick command and add it: a button appears on the game screen. Tap it to turn the module on or off (or send the command) and drag it to move it.") \
	X(ScreenButtonModule,  "Módulo", "Module") \
	X(ScreenButtonPick,    "Elige un módulo", "Pick a module") \
	X(ScreenButtonAdd,     "Agregar botón", "Add button") \
	X(ScreenButtonActions, "Acciones (mientras se mantienen)", "Actions (while held)") \
	X(ActionFlyUp,         "Subir (vuelo)", "Fly up") \
	X(ActionFlyDown,       "Bajar (vuelo)", "Fly down") \
	X(ScreenButtonRemove,  "Quitar", "Remove") \
	X(ScreenButtonNone,    "Todavía no hay botones.", "No buttons yet.") \
	X(ScreenButtonScale,   "Tamaño de los botones", "Button size") \
	X(ScreenButtonOpacity, "Opacidad de los botones", "Button opacity") \
	X(ScreenButtonEdit,    "Editar", "Edit") \
	X(ScreenButtonDone,    "Listo", "Done") \
	X(ScreenButtonLabel,   "Texto del botón", "Button text") \
	X(ScreenButtonDefaultTag, "(por defecto)", "(default)") \
	X(ScreenButtonOwnScale, "Tamaño de este botón", "This button's size") \
	X(ScreenButtonOwnOpacity, "Opacidad de este botón", "This button's opacity") \
	X(ScreenButtonShape,   "Forma", "Shape") \
	X(SbShapeAuto,         "Automática (tema)", "Automatic (theme)") \
	X(SbShapePill,         "Píldora", "Pill") \
	X(SbShapeRounded,      "Redondeada", "Rounded") \
	X(SbShapeSquare,       "Cuadrada", "Square") \
	X(SbShapeCircle,       "Círculo", "Circle") \
	X(ScreenButtonColor,   "Color propio", "Custom color") \
	X(ScreenButtonResetStyle, "Restablecer estilo", "Reset style") \
	X(TipScreenButtonEdit, "Toca Editar para cambiar el texto, el tamaño, la forma o el color de cada botón.", "Tap Edit to change each button's text, size, shape or color.") \
	X(GaxTargetMode,       "Objetivos", "Targets") \
	X(GaxSingle,           "Uno", "Single") \
	X(GaxMulti,            "Varios", "Multi") \
	X(GaxRange,            "Alcance", "Range") \
	X(GaxInterval,         "Intervalo (ticks)", "Interval (ticks)") \
	X(GaxMultiplier,       "Hit Attempts", "Hit Attempts") \
	X(GaxRotation,         "Rotación", "Rotation") \
	X(GaxRotNone,          "Ninguna", "None") \
	X(GaxHitChance,        "Probabilidad de golpe (%)", "Hit chance (%)") \
	X(GaxVertOffset,       "Desfase vertical", "Vertical offset") \
	X(GaxEclipseLead,      "Adelanto de Eclipse (ticks)", "Eclipse lead (ticks)") \
	X(GaxTvColor,          "Color de la marca", "Marker color") \
	X(TipGaxRotation,      "Los modos de GatoClient y, de Snap a HvH God, las rots rápidas de Abysm. HvH God elige el modo según cómo gira el enemigo; Mente además aprende qué le funciona contra cada rival (lo recuerda entre sesiones), cuándo y a quién pegar y cómo moverse. Ninguna y Strafe no giran la cabeza ni lo que recibe el servidor.", "GatoClient's modes plus, from Snap to HvH God, Abysm's fast rots. HvH God picks the mode by how the enemy turns; Mind also learns what works against each rival (remembered across sessions), when and who to hit and how to move. None and Strafe don't turn your head or what the server receives.") \
	X(TipGaxKeys,          "En el teléfono, las teclas WASD que usan algunos modos salen del joystick y el espacio del salto.", "On the phone, the WASD keys some modes read come from the joystick, and space from jumping.") \
	X(TipGaxEclipse,       "Savage no lee el ping: Eclipse predice solo con este adelanto.", "Savage doesn't read your ping: Eclipse predicts with this lead only.") \
	X(GaxFastTurbo,        "Turbo de giro", "Turn turbo") \
	X(GaxFastLock,         "Clavar por debajo de (grados)", "Lock below (degrees)") \
	X(GaxAbysmSpeed,       "Giro máximo de Abysm (°/tick)", "Abysm max turn (°/tick)") \
	X(GaxAbysmHumanize,    "Ruido de Abysm (grados)", "Abysm noise (degrees)") \
	X(GaxAstralWobble,     "Vaivén de Astral", "Astral wobble") \
	X(TipGaxFastTurbo,     "Cuánto del error gira por tick en Lynx Smooth, FrontsX y Astral (también en HvH God cuando usa uno de ellos). 1 = original; menos = más suave, más = más rápido.", "How much of the error Lynx Smooth, FrontsX and Astral turn per tick (also in HvH God when it uses one of them). 1 = original; lower = smoother, higher = faster.") \
	X(TipGaxFastLock,      "Si la mira queda a menos de estos grados del objetivo, se clava exacta. 0 = siempre suaviza.", "If the aim is within this many degrees of the target, it locks exactly. 0 = always smooth.") \
	X(TipGaxAbysmSpeed,    "Tope de giro por tick, antes del multiplicador por el estilo del enemigo (x0.6 a x1.8).", "Turn cap per tick, before the enemy-style multiplier (x0.6 to x1.8).") \
	X(TipGaxAbysmHumanize, "Ruido leve para que la mira no sea perfecta. 0 = apagado.", "Slight noise so the aim isn't perfect. 0 = off.") \
	X(GaxStatus,           "Objetivo: %s", "Target: %s") \
	X(OffhandHealth,       "Vida: %d", "Health: %d") \
	X(GaxStatusStyle,      "Objetivo: %s · estilo: %s", "Target: %s · style: %s") \
	X(GaxStatusNone,       "Sin objetivo en el alcance", "No target in range") \
	X(GaxStyleSpinner,     "gira", "spinner") \
	X(GaxStyleJitter,      "vaivén", "jitter") \
	X(GaxStyleSnap,        "saltos de mira", "snap") \
	X(GaxStyleAir,         "en el aire", "air") \
	X(GaxStyleStrafer,     "de lado", "strafer") \
	X(GaxStyleLocked,      "te sigue", "locked") \
	X(GaxStyleIdle,        "quieto", "idle") \
	X(GaxStyleUnknown,     "midiendo…", "measuring…") \
	X(GaxMindExplore,      "Exploración de la Mente (%)", "Mind exploration (%)") \
	X(TipGaxMindExplore,   "Cuántas decisiones toma al azar para seguir probando opciones. Más = aprende más rápido pero pelea peor mientras prueba.", "How many decisions it makes at random to keep trying options. Higher = learns faster but fights worse while testing.") \
	X(GaxMindLearn,        "Aprender", "Learn") \
	X(TipGaxMindLearn,     "Apagado, usa lo que ya sabe (lo mejor de cada rival) sin cambiar la memoria.", "Off, it uses what it already knows (the best per rival) without changing memory.") \
	X(GaxMindTiming,       "Elegir cuándo pegar", "Pick when to hit") \
	X(TipGaxMindTiming,    "Ya, sincronizado con el hurtTime del rival (no tira golpes que no entran) o esperando a caer para el crítico. Aprende el hurtTime al que todavía entran tus golpes (ping).", "Right away, synced to the rival's hurtTime (no wasted hits) or waiting to fall for a crit. Learns the hurtTime your hits still land at (ping).") \
	X(GaxMindTargeting,    "Elegir a quién pegar", "Pick who to hit") \
	X(TipGaxMindTargeting, "Con varios rivales: prioriza al que te está pegando, al de poca vida y al que más le entran los golpes, sin saltar entre dos.", "With several rivals: prioritizes whoever is hitting you, low health and whoever your hits land on most, without flicking between two.") \
	X(GaxMindMove,         "Movimiento de la Mente", "Mind movement") \
	X(TipGaxMindMove,      "Asistido: solo mientras mueves el joystick; tú pones la intención (tirar para atrás = salir) y la Mente elige la dirección, los cambios de dirección y los saltos, a tu misma velocidad. Total: se mueve sola mientras haya objetivo.", "Assisted: only while you move the joystick; you set the intent (pull back = get out) and the Mind picks the direction, direction changes and jumps, at your own speed. Full: it moves on its own while there's a target.") \
	X(GaxMindMoveAssist,   "Asistido", "Assisted") \
	X(GaxMindMoveFull,     "Total", "Full") \
	X(GaxMindEdgeSafe,     "No caer", "Don't fall") \
	X(TipGaxMindEdgeSafe,  "No camina hacia caídas de 3 bloques o más ni a la lava.", "Won't walk into drops of 3+ blocks or into lava.") \
	X(GaxMindForget,       "Olvidar al rival actual", "Forget current rival") \
	X(GaxMindForgetAll,    "Borrar toda la memoria", "Wipe all memory") \
	X(GaxMindConfirm,      "Toca otra vez para confirmar", "Tap again to confirm") \
	X(GaxMindMemory,       "Memoria: %d perfiles", "Memory: %d profiles") \
	X(GaxMindLine1,        "%s · estilo %s · %s", "%s · style %s · %s") \
	X(GaxMindLine2,        "Rotación %s (%d%%, %d muestras) · golpe %s ≤%d", "Rotation %s (%d%%, %d samples) · hit %s ≤%d") \
	X(GaxMindLine3,        "Maniobra %s%s · reacción del rival %.0f ticks", "Maneuver %s%s · rival reaction %.0f ticks") \
	X(GaxMindLine4,        "Pelea: %d golpes, %d fallos · encuentros: %d", "Fight: %d hits, %d misses · encounters: %d") \
	X(GaxMindDeciding,     "decidiendo…", "deciding…") \
	X(GaxMindIdle,         " (quieta)", " (idle)") \
	X(GaxMindTacPressure,  "presión", "pressure") \
	X(GaxMindTacTrade,     "intercambio", "trade") \
	X(GaxMindTacDefensive, "defensiva", "defensive") \
	X(GaxMindTimAsap,      "ya", "asap") \
	X(GaxMindTimSync,      "sincronizado", "synced") \
	X(GaxMindTimCrit,      "crítico", "crit") \
	X(GaxMindManOrbit,     "orbitar", "orbit") \
	X(GaxMindManFlip,      "cambiar de dirección", "flip") \
	X(GaxMindManSpace,     "espaciar", "space") \
	X(GaxMindManEngage,    "entrar", "engage") \
	X(GaxMindManRetreat,   "salir", "retreat") \
	X(TipGaxAstralWobble,  "Da vueltas alrededor del hitbox, como el Astral original. Apagado apunta al pecho.", "Circles around the hitbox like the original Astral. Off aims at the chest.") \
	X(CustomFovValue,      "Campo de visión", "Field of view") \
	X(WalkSpeed,           "Velocidad al caminar", "Walk speed") \
	X(WaterSpeed,          "Velocidad en agua", "Water speed") \
	X(LavaSpeed,           "Velocidad en lava", "Lava speed") \
	X(TipSpeed,            "Multiplicador de velocidad. 1 es la velocidad normal.", "Speed multiplier. 1 is normal speed.") \
	X(JumpBoost,           "Altura de salto", "Jump height") \
	X(Gravity,             "Gravedad", "Gravity") \
	X(TipGravity,          "-0.08 es la gravedad normal. Valores más altos te hacen flotar.", "-0.08 is normal gravity. Higher values make you float.") \
	X(SectionFly,          "Vuelo de GatoClient", "GatoClient flight") \
	X(SectionGatoFly,      "Ajustes de Fly", "Fly settings") \
	X(SectionBypassFly,    "Ajustes de BypassFly", "BypassFly settings") \
	X(TipFlyControls,      "Joystick: dirección. Botón de saltar (o de nadar hacia arriba) para subir. Toca agacharse para bajar y vuelve a tocarlo para parar (o nada hacia abajo). Si activas los dos, manda BypassFly.", "Joystick: direction. Jump (or swim up) to rise. Tap sneak to descend and tap it again to stop (or swim down). If both are on, BypassFly wins.") \
	X(OffhandItem,         "Objeto", "Item") \
	X(OffhandTotem,        "Tótem", "Totem") \
	X(OffhandShield,       "Escudo", "Shield") \
	X(OffhandDelay,        "Espera entre cambios (ticks)", "Delay between swaps (ticks)") \
	X(OffhandSwapTotem,    "Tótem con vida de", "Totem at health") \
	X(OffhandSwapShield,   "Escudo con vida de", "Shield at health") \
	X(TipOffhandSwapTotem, "Con esta vida o menos vuelve a poner el tótem.", "At or below this health it goes back to the totem.") \
	X(TipOffhandSwapShield, "Con esta vida o más pone el escudo, si tienes uno.", "At or above this health it puts on the shield, if you have one.") \
	X(FlyHSpeed,           "Velocidad horizontal", "Horizontal speed") \
	X(FlyVSpeed,           "Velocidad vertical", "Vertical speed") \
	X(FlyGlide,            "Planeo", "Glide") \
	X(FlyHDynamic,         "Horizontal dinámica", "Dynamic horizontal") \
	X(FlyVDynamic,         "Vertical dinámica", "Dynamic vertical") \
	X(FlyKickInterval,     "Ciclo anti-expulsión (s)", "Anti-kick cycle (s)") \
	X(FlyKickAmount,       "Amplitud anti-expulsión", "Anti-kick amplitude") \
	X(BfInitialH,          "Horizontal inicial", "Initial horizontal") \
	X(BfInitialV,          "Vertical inicial", "Initial vertical") \
	X(BfInitBypH,          "Bypass horizontal inicial", "Initial bypass horizontal") \
	X(BfInitBypV,          "Bypass vertical inicial", "Initial bypass vertical") \
	X(BfFinalH,            "Horizontal final", "Final horizontal") \
	X(BfFinalV,            "Vertical final", "Final vertical") \
	X(BfFinalBypH,         "Bypass horizontal final", "Final bypass horizontal") \
	X(BfFinalBypV,         "Bypass vertical final", "Final bypass vertical") \
	X(BfReleaseDelay,      "Duración del bypass (s)", "Bypass hold time (s)") \
	X(BfDescentSpeed,      "Velocidad de bajada", "Descent speed") \
	X(BfDescentHorizontal, "Horizontal al bajar", "Horizontal while descending") \
	X(BfOnlyShift,         "Bajada sin moverte", "Descent while still") \
	X(TipBfBlend,          "Los valores iniciales se usan cerca del origen del mundo y se mezclan con los finales hasta los 5.5 millones de bloques.", "Initial values apply near the world origin and blend into the final ones by 5.5 million blocks.") \
	X(AntiCheatSafe,       "Compatibles con el anti-cheat de predicción de Bedrock", "Compatible with Bedrock's prediction anti-cheat") \
	/* combate */ \
	X(TabTargets,          "Jugadores", "Players") \
	X(TabMobs,             "Criaturas", "Mobs") \
	X(TabMain,             "Principal", "Main") \
	X(TabMobList,          "Lista de criaturas", "Mob list") \
	X(AttackRange,         "Alcance de ataque", "Attack range") \
	X(LockRange,           "Alcance de rotación y fijado", "Rotation and lock range") \
	X(HitDelay,            "Retraso entre golpes", "Hit delay") \
	X(TipDelayTicks,       "En ticks: 20 ticks equivalen a un segundo.", "In ticks: 20 ticks equal one second.") \
	X(HitBoxSize,          "Tamaño de la HitBox", "HitBox size") \
	X(AuraSettings,        "Ajustes del aura", "Aura settings") \
	X(AuraType,            "Tipo de aura", "Aura type") \
	X(TipAuraType,         "Define cómo el aura elige a quién atacar.", "Sets how the aura picks its targets.") \
	X(AuraSingle,          "Un objetivo", "Single") \
	X(AuraNearest,         "El más cercano", "Nearest") \
	X(AuraMulti,           "Varios objetivos", "Multi") \
	X(MobRange,            "Alcance contra criaturas", "Mob attack range") \
	X(MobDelay,            "Retraso contra criaturas", "Mob hit delay") \
	X(MobListHint,         "Criaturas que MobAura no ataca", "Mobs that MobAura will not attack") \
	X(ClickDelay,          "Retraso de clic", "Click delay") \
	/* jugadores */ \
	X(TabAll,              "Todos", "All") \
	X(TabFriends,          "Amigos", "Friends") \
	X(TabBots,             "Bots", "Bots") \
	X(AddFriend,           "Agregar amigo", "Add friend") \
	X(AddBot,              "Marcar como bot", "Mark as bot") \
	X(RemoveFriend,        "Quitar amigo", "Remove friend") \
	X(RemoveBot,           "Quitar bot", "Remove bot") \
	X(EmptyList,           "La lista está vacía.", "The list is empty.") \
	/* visuales */ \
	X(TabXray,             "Xray", "Xray") \
	X(TabRender,           "Renderizado", "Render") \
	X(TabEsp,              "ESP", "ESP") \
	X(TabInterface,        "Interfaz", "Interface") \
	X(TabPalette,          "Paleta", "Palette") \
	X(FogMode,             "Niebla", "Fog") \
	X(FogOff,              "Desactivada", "Off") \
	X(FogClear,            "Despejada", "Clear") \
	X(FogWeather,          "Clima", "Weather") \
	X(FogWater,            "Agua", "Water") \
	X(FogLava,             "Lava", "Lava") \
	X(FogLavaFireRes,      "Lava con resistencia al fuego", "Lava (fire resistance)") \
	X(FogPowderSnow,       "Nieve en polvo", "Powder snow") \
	X(Chams,               "Resaltado de modelos", "Chams") \
	X(ChamsOff,            "Desactivado", "Off") \
	X(ChamsDefault,        "Por defecto", "Default") \
	X(ChamsShading,        "Sombreado", "Shading") \
	X(ChamsWireframe,      "Malla", "Wireframe") \
	X(ChamsOutline,        "Contorno", "Outline") \
	X(ChamsVisOutline,     "Contorno con visibilidad", "Visibility check outline") \
	X(ChamsVisShading,     "Sombreado con visibilidad", "Visibility check shading") \
	X(ChamsVisBoth,        "Sombreado y contorno con visibilidad", "Visibility check shading + outline") \
	X(VisibleColor,        "Color visible", "Visible color") \
	X(WallColor,           "Color detrás de paredes", "Behind walls color") \
	X(Rgb,                 "RGB", "RGB") \
	X(TipChamsRgb,         "Anima el color con la paleta compartida.", "Animates the color with the shared palette.") \
	X(Fov,                 "FOV", "FOV") \
	X(GameFontSize,        "Tamaño del texto del juego", "Game text size") \
	X(SectionElements,     "Elementos", "Elements") \
	X(SectionBox,          "Caja", "Box") \
	X(SectionTracers,      "Líneas", "Tracers") \
	X(SectionDamage,       "Números de daño", "Damage numbers") \
	X(EspBoxStyle,         "Estilo de caja", "Box style") \
	X(BoxFull,             "Completa (3D)", "Full (3D)") \
	X(BoxCorners,          "Esquinas", "Corners") \
	X(BoxSoft,             "Contorno suave", "Soft outline") \
	X(Thickness,           "Grosor", "Thickness") \
	X(Opacity,             "Opacidad", "Opacity") \
	X(TracerOrigin,        "Origen", "Origin") \
	X(OriginCrosshair,     "Mira", "Crosshair") \
	X(OriginBottom,        "Borde inferior", "Screen bottom") \
	X(OriginTop,           "Borde superior", "Screen top") \
	X(DmgSize,             "Tamaño", "Size") \
	X(DmgDuration,         "Duración (s)", "Duration (s)") \
	X(DmgColorMode,        "Color", "Color") \
	X(DmgClassic,          "Clásico (rojo y verde)", "Classic (red and green)") \
	X(DmgPalette,          "Paleta compartida", "Shared palette") \
	X(DmgCustom,           "Personalizado", "Custom") \
	X(PaletteMode,         "Modo", "Mode") \
	X(PaletteStatic,       "Acento fijo", "Fixed accent") \
	X(PaletteFlow,         "Degradado animado", "Animated gradient") \
	X(PaletteRgb,          "RGB", "RGB") \
	X(FlowColorA,          "Color inicial", "Start color") \
	X(FlowColorB,          "Color final", "End color") \
	X(FlowSpeed,           "Velocidad", "Speed") \
	X(TipPalette,          "La usan el ESP, las líneas, los números de daño, la lista de módulos y el RGB de los resaltados.", "Used by the ESP, tracers, damage numbers, the module list and the chams RGB.") \
	X(PalettePreview,      "Vista previa", "Preview") \
	/* HUD */ \
	X(SectionWatermark,    "Marca de agua", "Watermark") \
	X(WatermarkStyle,      "Estilo", "Style") \
	X(StyleCompact,        "Compacto", "Compact") \
	X(StyleExtended,       "Extendido", "Extended") \
	X(StyleText,           "Solo texto", "Text only") \
	X(SectionCoords,       "Coordenadas", "Coordinates") \
	X(OffsetX,             "Posición X", "Position X") \
	X(OffsetY,             "Posición Y", "Position Y") \
	X(SectionNear,         "Jugadores cerca", "Nearby players") \
	X(SectionFps,          "Gráfico de FPS", "FPS graph") \
	X(FpsWindow,           "Segundos visibles", "Visible seconds") \
	X(SectionArrayList,    "Lista de módulos", "Module list") \
	X(SectionEditor,       "Editor de HUD", "HUD editor") \
	X(OpenHudEditor,       "Abrir editor de HUD", "Open HUD editor") \
	X(TipHudEditor,        "Arrastra cada elemento del HUD con el dedo o el mouse.", "Drag each HUD element with your finger or mouse.") \
	X(ResetPositions,      "Restablecer posiciones", "Reset positions") \
	X(NotifyPositionsReset,"Posiciones del HUD restablecidas", "HUD positions reset") \
	X(HudEditorHint,       "Arrastra los elementos. Toca Listo para guardar.", "Drag the elements. Tap Done to save.") \
	X(HudPosition,         "Posición actual: %s", "Current position: %s") \
	X(HudNoPlayers,        "No hay jugadores cerca", "No players around you") \
	X(HudPlayersNear,      "Jugadores cerca: %d", "Players around you: %d") \
	X(HudFriendsNear,      "Amigos cerca: %d", "Friends around you: %d") \
	X(HudFpsStats,         "mín %d · máx %d", "min %d · max %d") \
	X(HudEmptyList,        "Sin módulos activos", "No active modules") \
	/* visuales portados de GatoClient */ \
	X(TabWorld,            "Mundo", "World") \
	X(SectionTarget,       "TargetHUD", "TargetHUD") \
	X(SectionItems,        "Contador de items", "Item counter") \
	X(SectionInfo,         "Información", "Info") \
	X(SectionSession,      "Sesión", "Session") \
	X(SectionTextImage,    "Texto e imagen", "Text and image") \
	X(SectionPearls,       "Perlas", "Pearls") \
	X(SectionLogSpot,      "LogSpot", "LogSpot") \
	X(SectionWaypoints,    "Waypoints", "Waypoints") \
	X(SectionWorldMisc,    "Otros", "Other") \
	X(TargetRange,         "Alcance", "Range") \
	X(TipTargetRange,      "Sin un objetivo atacado, muestra al jugador más cercano dentro de este alcance.", "Without an attacked target, shows the nearest player within this range.") \
	X(TargetWinning,       "Ganando", "Winning") \
	X(TargetLosing,        "Perdiendo", "Losing") \
	X(TargetEven,          "Parejo", "Even") \
	X(TargetPops,          "%d pops", "%d pops") \
	X(TargetNone,          "Sin objetivo", "No target") \
	X(TargetDistance,      "%.1f m", "%.1f m") \
	X(Color,               "Color", "Color") \
	X(LogSpotMinutes,      "Minutos visibles", "Visible minutes") \
	X(LogSpotChat,         "§e%s §7se desconectó en §a%.0f, %.0f, %.0f", "§e%s §7logged out at §a%.0f, %.0f, %.0f") \
	X(LogSpotAgo,          "%s · hace %d:%02d", "%s · %d:%02d ago") \
	X(WaypointName,        "Nombre del punto", "Waypoint name") \
	X(WaypointAdd,         "Guardar aquí", "Save here") \
	X(WaypointEmpty,       "No hay puntos guardados. Toca Guardar aquí para marcar tu posición.", "No saved waypoints. Tap Save here to mark your position.") \
	X(WaypointDefault,     "Punto %d", "Waypoint %d") \
	X(TintColor,           "Color del tinte", "Tint color") \
	X(CustomTextValue,     "Texto", "Text") \
	X(TextSize,            "Tamaño", "Size") \
	X(ImageScale,          "Escala", "Scale") \
	X(TipHudImage,         "Pon hud.png (o hud.jpg) en la carpeta de Savage y toca Recargar imagen.", "Put hud.png (or hud.jpg) in the Savage folder and tap Reload image.") \
	X(InfoFacing,          "Mirando: %s (%.0f°)", "Facing: %s (%.0f°)") \
	X(InfoBps,             "Velocidad: %.2f b/s", "Speed: %.2f b/s") \
	X(DirSouth,            "Sur (+Z)", "South (+Z)") \
	X(DirWest,             "Oeste (-X)", "West (-X)") \
	X(DirNorth,            "Norte (-Z)", "North (-Z)") \
	X(DirEast,             "Este (+X)", "East (+X)") \
	X(SessionTime,         "Tiempo", "Time") \
	X(SessionKills,        "Kills", "Kills") \
	X(SessionDeaths,       "Muertes", "Deaths") \
	X(SessionKd,           "K/D", "K/D") \
	X(SessionPops,         "Pops", "Pops") \
	X(SessionStreak,       "Racha", "Streak") \
	X(SessionBest,         "Mejor racha", "Best streak") \
	X(SessionDistance,     "Distancia", "Distance") \
	X(SessionReset,        "Reiniciar sesión", "Reset session") \
	X(TabFakePlayer,       "Jugador falso", "Fake player") \
	X(TipFakePlayer,       "El juego lo trata como a un jugador de verdad: lo dibuja, lo ves con el ESP y le pegan el toque y las auras. El daño depende de tu arma y de su armadura. Solo existe en tu cliente: el servidor y los demás no lo ven.", "The game treats it like a real player: it draws it, the ESP sees it and taps and auras hit it. Damage depends on your weapon and its armor. It only exists on your client: the server and other players don't see it.") \
	X(FakeVirtualMode,     "Modo virtual: el juego no aceptó al jugador falso, así que se dibuja aparte y solo SavageAura y el toque le pegan.", "Virtual mode: the game didn't accept the fake player, so it's drawn separately and only SavageAura and taps can hit it.") \
	X(FakeArmor,           "Armadura", "Armor") \
	X(FakeProtection,      "Protección", "Protection") \
	X(ArmorNone,           "Ninguna", "None") \
	X(ArmorIron,           "Hierro", "Iron") \
	X(ArmorDiamond,        "Diamante", "Diamond") \
	X(ArmorNetherite,      "Netherite", "Netherite") \
	X(FakeBringHere,       "Traer aquí", "Bring here") \
	X(FakeHit,             "Golpear", "Hit") \
	X(FakePearl,           "Tirar perla", "Throw pearl") \
	X(FakeLogout,          "Desconectar", "Log out") \
	X(FakeReconnect,       "Reconectar", "Reconnect") \
	X(FakeTotems,          "Tótems", "Totems") \
	/* apariencia */ \
	X(SectionLanguage,     "Idioma", "Language") \
	X(SectionTheme,        "Tema", "Theme") \
	X(ThemeGatyo,          "Savage", "Savage") \
	X(ThemeDark,           "Oscuro", "Dark") \
	X(ThemeLight,          "Claro", "Light") \
	X(ThemeManual,         "Manual", "Manual") \
	X(ManualBg,            "Fondo", "Background") \
	X(ManualPanel,         "Panel", "Panel") \
	X(ManualBorder,        "Borde", "Border") \
	X(ManualText,          "Texto", "Text") \
	X(ManualMuted,         "Texto secundario", "Muted text") \
	X(ManualSecondary,     "Color secundario", "Secondary color") \
	X(ManualOff,           "Estado apagado", "Off state") \
	X(SectionAccent,       "Color de acento", "Accent color") \
	X(AccentViolet,        "Violeta", "Violet") \
	X(AccentPink,          "Rosa", "Pink") \
	X(AccentLavender,      "Lavanda", "Lavender") \
	X(AccentCyan,          "Cian", "Cyan") \
	X(AccentMint,          "Menta", "Mint") \
	X(AccentAmber,         "Ámbar", "Amber") \
	X(AccentCoral,         "Coral", "Coral") \
	X(LiquidCurvature, "Curvatura de la superficie", "Surface curvature") \
	X(LiquidControls, "Controles y ventanas", "Controls and windows") \
	X(LiquidBackground, "Cristal en el fondo de la GUI", "Glass on GUI background") \
	X(LiquidBackgroundHint, "La imagen y los efectos animados pasan por la lente antes de dibujar los textos.", "The image and animated effects pass through the lens before drawing text.") \
	X(LiquidBackgroundLinked, "Usar los ajustes generales", "Use general settings") \
	X(LiquidBackgroundLinkedHint, "El fondo comparte el material general. Su opacidad se controla por separado.", "The background shares the general material. Its opacity is controlled separately.") \
	X(LiquidBackgroundCopy, "Copiar y personalizar", "Copy and customize") \
	X(LiquidBackgroundTab, "Fondo de la GUI", "GUI background") \
	X(LiquidBackgroundOff, "El fondo de la GUI no usa cristal. Actívalo para ajustarlo.", "The GUI background doesn't use glass. Enable it to adjust it.") \
	X(LiquidBackgroundOpacityHint, "Solo cambia el tinte, el contraste y los reflejos; la refracción y el desenfoque no cambian.", "Only changes tint, contrast and highlights; refraction and blur stay the same.") \
	X(LiquidPreset, "Preajuste del material", "Material preset") \
	X(LiquidPresetPick, "Elegir preajuste…", "Choose a preset…") \
	X(LiquidPresetDiscreet, "Discreto", "Discreet") \
	X(LiquidPresetClear, "Transparente", "Clear") \
	X(LiquidPresetFrosted, "Escarchado", "Frosted") \
	X(LiquidPresetPrism, "Prismático", "Prismatic") \
	X(LiquidPresetQuality, "La dispersión RGB del preajuste prismático requiere calidad Alta.", "The prismatic preset needs High quality for RGB dispersion.") \
	X(LiquidOpacity, "Opacidad del cristal", "Glass opacity") \
	X(LiquidBrightness, "Brillo", "Brightness") \
	X(LiquidBlurScale, "Intensidad del desenfoque", "Blur intensity") \
	X(LiquidCustomTint, "Color de tinte propio", "Custom tint color") \
	X(LiquidTintColor, "Color del cristal", "Glass color") \
	X(LiquidControlRadius, "Redondeo de controles", "Control rounding") \
	X(LiquidSurfaceRadius, "Redondeo de ventanas", "Window rounding") \
	X(LiquidBackgroundRadius, "Redondeo del fondo", "Background rounding") \
	X(LiquidBackgroundMagnify, "Lupa del fondo", "Background magnification") \
	X(LiquidOptics, "Óptica y desenfoque", "Optics and blur") \
	X(LiquidLighting, "Luz y movimiento", "Light and motion") \
	X(LiquidBackgroundOpen, "Personalizar el fondo", "Customize background") \
	X(LiquidStyle, "Material", "Material") \
	X(LiquidRegular, "Cristal", "Regular") \
	X(LiquidClear, "Transparente", "Clear") \
	X(LiquidFrosted, "Escarchado", "Frosted") \
	X(LiquidElasticity, "Elasticidad", "Elasticity") \
	X(LiquidShadow, "Sombra del cristal", "Glass shadow") \
	X(LiquidLightAngle, "Dirección de la luz", "Light direction") \
	X(LiquidRefractText, "Refractar texto en las lentes", "Refract text through lenses") \
	X(LiquidSection, "Liquid Glass", "Liquid Glass") \
	X(LiquidEnable, "Apariencia Apple", "Apple appearance") \
	X(LiquidHint, "Cristal con profundidad, reflejos y controles flotantes. Tu tema se conserva al desactivarlo.", "Glass with depth, reflections and floating controls. Your theme is restored when disabled.") \
	X(LiquidQuality, "Calidad del cristal", "Glass quality") \
	X(LiquidLow, "Ligera", "Lightweight") \
	X(LiquidBalanced, "Equilibrada", "Balanced") \
	X(LiquidHigh, "Alta", "High") \
	X(LiquidRefraction, "Refracción", "Refraction") \
	X(LiquidBevel, "Bisel", "Bevel") \
	X(LiquidDispersion, "Dispersión RGB", "RGB dispersion") \
	X(LiquidRim, "Reflejos del borde", "Edge highlights") \
	X(LiquidTint, "Tinte del cristal", "Glass tint") \
	X(LiquidVibrancy, "Viveza", "Vibrancy") \
	X(LiquidContrast, "Contraste adaptativo", "Adaptive contrast") \
	X(LiquidMagnify, "Lupa en los controles", "Control magnification") \
	X(LiquidFusion, "Fusión del cristal", "Glass fusion") \
	X(LiquidMouseLight, "La luz sigue el toque", "Light follows touch") \
	X(LiquidHud, "Cristal en el HUD", "Glass in HUD") \
	X(LiquidAdvanced, "Ajustes del material", "Material settings") \
	X(LiquidFallback, "Material compatible activo. La refracción del juego estará disponible cuando se pueda leer su imagen.", "Compatible material active. Game refraction becomes available when its image can be captured.") \
	X(LiquidMotion, "Las animaciones del cristal respetan el ajuste de animaciones del menú.", "Glass motion follows the menu animation setting.") \
	X(SectionGlass,        "Vidrio", "Glass") \
	X(GlassOpacity,        "Opacidad", "Opacity") \
	X(GlassBlur,           "Desenfoque", "Blur") \
	X(TipGlassBlur,        "Desenfoca el juego detrás del menú. Requiere Android 12 o superior.", "Blurs the game behind the menu. Requires Android 12 or newer.") \
	X(BlurUnsupported,     "Este dispositivo no permite desenfoque entre ventanas: solo se aplica la opacidad.", "This device doesn't support cross-window blur: only opacity applies.") \
	X(SectionMenu,         "Menú", "Menu") \
	X(MenuScale,           "Escala", "Scale") \
	X(TipMenuScale,        "Se aplica al soltar el control.", "Applied when you release the slider.") \
	X(AnimSpeed,           "Velocidad de animación", "Animation speed") \
	X(SectionBackground,   "Fondo", "Background") \
	X(DotsDensity,         "Densidad", "Density") \
	X(ImageOpacity,        "Opacidad de la imagen", "Image opacity") \
	X(ImagePath,           "Coloca un PNG o JPG en:", "Put a PNG or JPG at:") \
	X(ReloadImage,         "Recargar imagen", "Reload image") \
	X(ImageMissing,        "No se encontró la imagen.", "Image not found.") \
	X(ImageLoaded,         "Imagen cargada (%dx%d)", "Image loaded (%dx%d)") \
	X(VideoOpacity,        "Opacidad del video", "Video opacity") \
	X(VideoVolume,         "Volumen del video", "Video volume") \
	X(VideoMuted,          "Sin sonido", "Muted") \
	X(ReloadVideo,         "Reiniciar video", "Restart video") \
	X(VideoPlaying,        "Video (%dx%d)", "Video (%dx%d)") \
	X(VideoLoading,        "Cargando video…", "Loading video…") \
	X(VideoMissing,        "No hay video. Elige uno.", "No video yet. Choose one.") \
	X(VideoError,          "No se pudo reproducir el video.", "The video could not be played.") \
	X(TipBgVideo,          "Se pausa cuando cierras el menú. Sirven MP4, WebM y MKV (hasta 512 MB); mientras se ve, reemplaza a la imagen de fondo.", "It pauses when you close the menu. MP4, WebM and MKV work (up to 512 MB); while it shows, it replaces the background image.") \
	X(SectionNotifications,"Notificaciones", "Notifications") \
	X(NotifDuration,       "Duración (s)", "Duration (s)") \
	X(NotifPosition,       "Posición", "Position") \
	X(PosBottomRight,      "Abajo a la derecha", "Bottom right") \
	X(PosTopRight,         "Arriba a la derecha", "Top right") \
	/* keybinds */ \
	X(AndroidButtons,      "Botones de Android", "Android buttons") \
	X(KeyboardButtons,     "Teclado físico", "Physical keyboard") \
	X(KeyVolumeUp,         "Subir volumen", "Volume up") \
	X(KeyVolumeDown,       "Bajar volumen", "Volume down") \
	X(KeyBack,             "Atrás", "Back") \
	X(KeyLetter,           "Tecla %c", "Key %c") \
	X(KeyNumpad,           "Teclado numérico %d", "Numpad %d") \
	X(TipKeybinds,         "Asigna un módulo a cada botón. Pánico apaga todo el cliente al instante.", "Assign a module to each button. Panic turns the whole client off instantly.") \
	/* otros */ \
	X(TabTweaks,           "Ajustes del juego", "Game tweaks") \
	X(TabLan,              "LAN", "LAN") \
	X(HostMaxPlayers,      "Máximo de jugadores como anfitrión", "Host max players") \
	X(TipHostMax,          "Requiere volver a entrar al mundo.", "Requires re-entering the world.") \
	/* configuracion */ \
	X(SectionProfiles,     "Perfiles", "Profiles") \
	X(ProfileName,         "Nombre del perfil", "Profile name") \
	X(ProfileNameHint,     "Toca para escribir un nombre", "Tap to type a name") \
	X(Save,                "Guardar", "Save") \
	X(Load,                "Cargar", "Load") \
	X(Delete,              "Borrar", "Delete") \
	X(NoProfiles,          "Todavía no hay perfiles guardados.", "No profiles saved yet.") \
	X(ConfirmDelete,       "¿Borrar el perfil \"%s\"?", "Delete profile \"%s\"?") \
	X(NotifyProfileSaved,  "Perfil guardado: %s", "Profile saved: %s") \
	X(NotifyProfileLoaded, "Perfil cargado: %s", "Profile loaded: %s") \
	X(NotifyProfileDeleted,"Perfil borrado: %s", "Profile deleted: %s") \
	X(NotifyProfileError,  "No se pudo acceder al perfil", "Couldn't access the profile") \
	X(NotifyNameRequired,  "Escribe un nombre para el perfil", "Type a name for the profile") \
	X(SectionFile,         "Archivo de configuración", "Config file") \
	X(Export,              "Exportar", "Export") \
	X(Import,              "Importar", "Import") \
	X(NotifyConfigSaved,   "Configuración guardada", "Config saved") \
	X(NotifyConfigLoaded,  "Configuración cargada", "Config loaded") \
	X(NotifyConfigMissing, "No se encontró el archivo", "File not found") \
	X(SectionReset,        "Restablecer", "Reset") \
	X(ResetWhich,          "Sección", "Section") \
	X(FolderPath,          "Carpeta: %s", "Folder: %s") \
	/* informacion */ \
	X(InfoVersion,         "Versión", "Version") \
	X(InfoBuild,           "Build", "Build") \
	X(InfoGame,            "Juego", "Game") \
	X(InfoArch,            "Arquitectura", "Architecture") \
	X(InfoShowIntro,       "Ver presentación", "Show introduction") \
	X(Credits,             "", "") \
	/* presentacion */ \
	X(IntroTitle,          "Bienvenido a Savage", "Welcome to Savage") \
	X(IntroBody,           "", "") \
	X(IntroNewTitle,       "", "") \
	X(IntroNew1,           "", "") \
	X(IntroNew2,           "", "") \
	X(IntroNew3,           "", "") \
	X(IntroNew4,           "", "") \
	X(IntroNew5,           "", "") \
	X(DontShowAgain,       "No volver a mostrar", "Don't show again") \
	X(GotIt,               "MOD", " MENU") \
	X(DiscordTitle,        "", "") \
	X(DiscordJoin,         "", "") \
	X(DiscordOpenFailed,   "No se pudo abrir el enlace: entra a %s", "Couldn't open the link: go to %s") \
	/* fondos */ \
	X(BgStyle,             "Fondo animado", "Animated background") \
	X(BgNone,              "Ninguno", "None") \
	X(BgDots,              "Puntos", "Dots") \
	X(BgAurora,            "Aurora", "Aurora") \
	X(BgParticles,         "Partículas", "Particles") \
	X(BgGrid,              "Rejilla", "Grid") \
	X(BgWaves,             "Ondas", "Waves") \
	X(BgStars,             "Estrellas", "Stars") \
	X(BgGradient,          "Degradado", "Gradient") \
	X(BgIntensity,         "Intensidad", "Intensity") \
	X(TipBgStyle,          "Se dibuja detrás del menú y del ClickGUI. Puedes combinarlo con tu imagen de fondo.", "Drawn behind the menu and the ClickGUI. You can combine it with your background image.") \
	/* ClickGUI */ \
	X(SectionLayout,       "Diseño del menú", "Menu layout") \
	X(LayoutPanel,         "Panel", "Panel") \
	X(LayoutClickGui,      "ClickGUI", "ClickGUI") \
	X(TipLayout,           "ClickGUI muestra una ventana flotante por categoría que puedes mover y plegar.", "ClickGUI shows one floating window per category that you can move and fold.") \
	X(ClickGuiMode,        "Modo ClickGUI", "ClickGUI mode") \
	X(OpenInPanel,         "Abrir en el panel", "Open in panel") \
	X(Close,               "Cerrar", "Close") \
	X(ArrangeWindows,      "Ordenar ventanas", "Arrange windows") \
	X(NotifyArranged,      "Ventanas ordenadas", "Windows arranged") \
	X(CgWindowWidth,       "Ancho de ventanas", "Window width") \
	X(CgSettings,          "Ajustes", "Settings") \
	X(TipCgHeader,         "Arrastra para mover. Toca para plegar.", "Drag to move. Tap to fold.") \
	X(CgOpenGatyo,         "Abrir Savage", "Open Savage") \
	X(CgSectionSize,       "Tamaño", "Size") \
	X(CgSectionColors,     "Colores", "Colors") \
	X(CgSectionWindows,    "Ventanas", "Windows") \
	X(CgTextSize,          "Tamaño del texto", "Text size") \
	X(CgRowHeight,         "Alto de filas", "Row height") \
	X(CgHeaderStyle,       "Estilo del encabezado", "Header style") \
	X(CgHeaderGlass,       "Vidrio", "Glass") \
	X(CgHeaderAccent,      "Acento", "Accent") \
	X(CgHeaderGradient,    "Degradado", "Gradient") \
	X(CgBackdropDim,       "Oscurecer el juego", "Dim the game") \
	X(TipCgBackdrop,       "Qué tanto se oscurece el juego detrás de las ventanas.", "How much the game darkens behind the windows.") \
	X(CgResetLook,         "Restablecer tamaño y colores", "Reset size and colors") \
	X(NotifyCgReset,       "Tamaño y colores del ClickGUI restablecidos", "ClickGUI size and colors reset")

// Etiquetas de la suite de cristales. Español primero, inglés después.
#define GATYO_CRYSTAL_STRINGS(X) \
	X(TabAutoCrystal,      "AutoCrystal", "AutoCrystal") \
	X(TabAutoCrystalX,     "AutoCrystalX", "AutoCrystalX") \
	X(acSectBreak,         "Rotura", "Break") \
	X(acSectPlace,         "Colocación", "Place") \
	X(acSectRender,        "Render", "Render") \
	X(acSectOther,         "Otros", "Other") \
	X(AcPriority,          "Prioridad", "Priority") \
	X(AcPrioDamage,        "Daño", "Damage") \
	X(AcPrioDistance,      "Distancia", "Distance") \
	X(AcWhileEating,       "Activo mientras como", "Active while eating") \
	X(AcBreak,             "Romper", "Break") \
	X(AcInhibit,           "Inhibir repetidos", "Inhibit repeats") \
	X(AcBreakDelay,        "Retardo de rotura (ticks)", "Break delay (ticks)") \
	X(AcBreakRange,        "Alcance de rotura", "Break range") \
	X(AcMultitask,         "Multitarea", "Multitask") \
	X(AcBuildSpeed,        "Bloques por tick", "Blocks per tick") \
	X(AcPlace,             "Colocar", "Place") \
	X(AcPlaceDelay,        "Retardo de colocación (ticks)", "Place delay (ticks)") \
	X(AcPlaceRange,        "Alcance de colocación", "Place range") \
	X(AcPacketPlace,       "Paquete Place", "Packet place") \
	X(AcPacketAttack,      "Paquete Attack", "Packet attack") \
	X(AcProximity,         "Proximidad", "Proximity") \
	X(AcEnemyDamage,       "Daño al objetivo", "Enemy damage") \
	X(AcSelfDamage,        "Tope de daño propio", "Self damage cap") \
	X(AcSwitch,            "Cambio de slot", "Slot switching") \
	X(AcSwNone,            "Ninguno", "None") \
	X(AcSwNormal,          "Normal", "Normal") \
	X(AcSwSilent,          "Silencioso", "Silent") \
	X(AcSwPacket,          "Paquete", "Packet") \
	X(AcAlternate,         "Alternado", "Alternate") \
	X(AcMultiPlace,        "Colocaciones por tick", "Places per tick") \
	X(AcIDPredict,         "ID Predict", "ID predict") \
	X(AcIDDelay,           "Retardo del ID Predict (ticks)", "ID predict delay (ticks)") \
	X(AcKASync,            "Sync con KillAura", "KillAura sync") \
	X(AcPostDelay,         "Ventana del postgolpe (ticks)", "Post-hit window (ticks)") \
	X(AcRotate,            "Rotación", "Rotate") \
	X(SelfTrapHeight,      "Altura de la capa", "Layer height") \
	X(SelfTrapThickness,   "Grosor", "Thickness") \
	X(SelfTrapNetherite,   "Netherite", "Netherite") \
	X(SelfTrapRoof,        "Techo", "Roof") \
	X(SelfTrapCorners,     "Esquinas", "Corners") \
	X(SelfTrapBpt,         "Bloques por tick", "Blocks per tick") \
	X(TipSelfTrapHeight,   "Cuántos bloques de alto son las paredes, contados desde tus pies.", "How many blocks tall the walls are, counted from your feet.") \
	X(TipSelfTrapThickness, "Cuántos anillos de bloques rodean tu huella. Cada anillo gasta más bloques.", "How many rings of blocks surround you. Each ring costs more blocks.") \
	X(TipSelfTrapNetherite, "Coloca netherite en vez de obsidiana. Si no tienes netherite en la hotbar, usa obsidiana.", "Places netherite instead of obsidian. With no netherite in the hotbar it uses obsidian.") \
	X(TipSelfTrapRoof,     "Pone también un bloque sobre tu cabeza.", "Also places a block over your head.") \
	X(TipSelfTrapCorners,  "Cierra las diagonales de cada anillo. Cuesta más bloques pero tapa mejor las explosiones.", "Closes the diagonals of each ring. Costs more blocks but covers explosions better.") \
	X(TipSelfTrapBpt,      "Máximo de bloques por tick. Más es más rápido, pero manda más paquetes de golpe.", "Most blocks per tick. Higher is faster but sends more packets at once.") \
	X(AcSelf,              "Objetivo propio", "Target self") \
	X(AcRender,            "Render", "Renders") \
	X(AcDamageText,        "Texto de daño", "Damage text") \
	X(AcFade,              "Fade", "Fade") \
	X(AcFadeDuration,      "Duración del fade (ticks)", "Fade duration (ticks)") \
	X(AcFlat,              "Plano", "Flat") \
	X(AcSlide,             "Deslizar", "Slide") \
	X(AcSlideSpeed,        "Velocidad del deslize", "Slide speed") \
	X(AcFillColor,         "Relleno", "Fill") \
	X(AcLineColor,         "Línea", "Line") \
	X(AcTextColor,         "Texto", "Text") \
	X(acxSectTargets,      "Objetivos", "Targets") \
	X(acxSectBreak,        "Rotura", "Break") \
	X(acxSectPlace,        "Colocación", "Place") \
	X(acxSectTerrain,      "Terreno", "Terrain") \
	X(acxSectDynamic,      "Dinámico", "Dynamic") \
	X(acxSectRender,       "Render", "Render") \
	X(AcxPlace,            "Colocar", "Place") \
	X(AcxPacketPlace,      "Paquete Place", "Packet place") \
	X(AcxBreak,            "Romper", "Break") \
	X(AcxPlaceDelay,       "Retardo de colocación (ticks)", "Place delay (ticks)") \
	X(AcxBreakDelay,       "Retardo de rotura (ticks)", "Break delay (ticks)") \
	X(AcxEatStop,          "Pausa al comer", "Pause while eating") \
	X(AcxSync,             "Sync con KillAura", "KillAura sync") \
	X(AcxSyncDelay,        "Ventana del postgolpe (ticks)", "Post-hit window (ticks)") \
	X(AcxTargetRange,      "Alcance de objetivos", "Target range") \
	X(AcxPlaceRange,       "Alcance de colocación", "Place range") \
	X(AcxBreakRange,       "Alcance de rotura", "Break range") \
	X(AcxProximity,        "Proximidad", "Proximity") \
	X(AcxEnemyDamage,      "Daño al objetivo", "Enemy damage") \
	X(AcxSelfDamage,       "Tope de daño propio", "Self damage cap") \
	X(AcxMinDamage,        "Daño mínimo", "Minimum damage") \
	X(AcxPriority,         "Prioridad", "Priority") \
	X(AcxPrioDamage,       "Daño", "Damage") \
	X(AcxPrioDistance,     "Distancia", "Distance") \
	X(AcxPhase,            "Fase", "Phase") \
	X(AcxMultitask,        "Multitarea", "Multitask") \
	X(AcxJava,             "Modo Java", "Java mode") \
	X(AcxRotate,           "Rotación", "Rotate") \
	X(AcxTerrain,          "Terreno", "Terrain") \
	X(AcxPacketTerrain,    "Paquete Terreno", "Packet terrain") \
	X(AcxAirPlace,         "Colocación en aire", "Air place") \
	X(AcxBlocksPerTick,    "Soportes por tick", "Supports per tick") \
	X(AcxTerrainProx,      "Proximidad del terreno", "Terrain proximity") \
	X(AcxTerrainDelay,     "Retardo del terreno (ticks)", "Terrain delay (ticks)") \
	X(AcxSwitch,           "Cambio de slot", "Slot switching") \
	X(AcxAlternate,        "Alternado", "Alternate") \
	X(TipAcxAlternate,     "Una sola acción por tick: el tick que rompe no coloca. Apagado rompe y coloca a la vez, como el original.", "One action per tick: a tick that breaks doesn't place. Off breaks and places together, like the original.") \
	X(AcxPlaceCount,       "Cristales a la vez", "Crystals at once") \
	X(TipAcxPlaceCount,    "Cuántos cristales pone en cada gesto, cada uno en una base distinta (los mejores primero).", "How many crystals it places per action, each on a different base (best first).") \
	X(AcxSpread,           "Repartir", "Spread") \
	X(TipAcxSpread,        "Ninguno pegado a otro del mismo gesto: quedan repartidos alrededor del objetivo.", "None right next to another from the same action: they end up spread around the target.") \
	X(TipAcxMultitask,     "Sigue rompiendo y colocando mientras comes.", "Keeps breaking and placing while you eat.") \
	X(AcxStatus,           "Estado: %s", "Status: %s") \
	X(AcxStOff,            "colocar apagado", "placing is off") \
	X(AcxStPlacing,        "colocando", "placing") \
	X(AcxStPaused,         "en pausa mientras comes", "paused while eating") \
	X(AcxStNoCrystal,      "no hay cristales en la hotbar", "no crystals in the hotbar") \
	X(AcxStNoTarget,       "sin objetivo en alcance", "no target in range") \
	X(AcxStNoBase,         "sin obsidiana ni bedrock libre cerca del objetivo", "no free obsidian or bedrock near the target") \
	X(AcxStLowDamage,      "%d lugares bajo el daño mínimo (%.1f)", "%d spots under the minimum damage (%.1f)") \
	X(AcxStSelfDamage,     "%d lugares te harían %.1f o más (tope %.1f): ponte armadura o sube el tope", "%d spots would deal you %.1f or more (cap %.1f): wear armor or raise the cap") \
	X(AcxStNoSwitch,       "con Cambio de slot en Ninguno hay que tener el cristal en la mano", "with Slot switching on None the crystal has to be in your hand") \
	X(AcxWasteAmount,      "Waste", "Waste") \
	X(AcxSelf,             "Objetivo propio", "Target self") \
	X(AcxIDPredict,        "ID Predict", "ID predict") \
	X(AcxIDDelay,          "Retardo del ID Predict (ticks)", "ID predict delay (ticks)") \
	X(AcxIDPackets,        "Paquetes", "Packets") \
	X(AcxIDDamage,         "Daño del ID Predict", "ID predict damage") \
	X(TipAcxIDPredict,     "Al colocar, golpea por paquete los IDs que el servidor le va a dar al cristal (el último visto + 1, + 2...): se rompe apenas existe, sin esperar a que llegue a tu cliente.", "When placing, attacks by packet the IDs the server is about to give the crystal (last seen + 1, + 2...): it breaks as soon as it exists, without waiting for it to reach your client.") \
	X(NoteAcxIDPredict,    "Si aparece otra entidad antes, el ID no es el del cristal: más paquetes cubren más IDs. Algunos anticheats marcan golpes a IDs que no existen.", "If another entity spawns first the ID isn't the crystal's: more packets cover more IDs. Some anticheats flag attacks on IDs that don't exist.") \
	X(AcxDynamic,          "Dinámico", "Dynamic") \
	X(AcxPredictTicks,     "Ticks de predicción", "Predict ticks") \
	X(AcxVelWeight,        "Peso de velocidad", "Velocity weight") \
	X(AcxIntercept,        "Intercepto", "Intercept") \
	X(AcxRender,           "Render", "Renders") \
	X(AcxDamageText,       "Texto de daño", "Damage text") \
	X(AcxFade,             "Fade", "Fade") \
	X(AcxFadeDuration,     "Duración del fade (ticks)", "Fade duration (ticks)") \
	X(AcxFlat,             "Plano", "Flat") \
	X(AcxLerp,             "Lerp", "Lerp") \
	X(AcxSpeed,            "Velocidad del lerp", "Lerp speed") \
	X(AcxFillColor,        "Relleno", "Fill") \
	X(AcxLineColor,        "Línea", "Line") \
	X(AcxTextColor,        "Texto", "Text") \
	X(AntiReduceY,         "Bajar el Y", "Lower Y") \
	X(AntiReduceXZ,        "Desplazar el XZ", "Shift XZ") \
	X(AntiHorizontal,      "Horizontal", "Horizontal") \
	X(AntiHorVelocity,     "Contra la velocidad", "Against velocity") \
	X(AntiHorLook,         "Contra la mirada", "Against look yaw") \
	X(AntiMotionSpoof,     "Parada de movida", "Motion spoof") \
	X(AntiFeetOnly,        "Solo en el suelo", "Feet only") \
	X(ChamsRotateSpeed,    "Velocidad de giro", "Rotate speed") \
	X(ChamsBobSpeed,       "Velocidad del balanceo", "Bob speed") \
	X(ChamsBobAmount,      "Alcance del balanceo", "Bob amount") \
	X(ChamsScale,          "Escala", "Scale") \
	X(ChamsFancy,          "Brillo extra", "Extra glow") \
	X(ChamsFade,           "Fade al romperse", "Fade on break") \
	X(ChamsFadeDuration,   "Duración del fade (ticks)", "Fade duration (ticks)") \
	X(ChamsFillColor,      "Relleno", "Fill") \
	X(ChamsLineColor,      "Línea", "Line") \
	X(NotePacketFallback,  "Los paquetes de transacción siguen sin estar verificados en 1.21.111: la acción sale por las llamadas del juego (buildBlock o attack).", "Transaction packets are still unverified on 1.21.111: the action goes through the game's own calls (buildBlock or attack).") \
	X(NoteIDPredict,       "ID Predict depende de paquetes de transacción que todavía no están verificados; por ahora queda inerte.", "ID predict relies on transaction packets that are still unverified; it stays inert for now.") \
	X(NoteAirPlace,        "El soporte de obsidiana se puede poner sin un bloque al lado donde apoyarlo: solo funciona si el servidor lo permite.", "The obsidian support can go where no block is next to it: only works if the server allows it.") \
	X(NoteTerrain,         "Sin base material cerca, coloca soporte de obsidiana anclado y deja madurar la celda un tick.", "With no base material nearby it places an anchored obsidian support and lets the cell settle for a tick.")

// HoleESP y AllESP (worldesp_gatyo.h).
#define GATYO_WORLDESP_STRINGS(X) \
	X(TabAllEsp,           "AllESP", "AllESP") \
	X(SectionHoles,        "Hoyos seguros", "Safe holes") \
	X(HoleRadiusH,         "Radio horizontal", "Horizontal radius") \
	X(HoleRadiusV,         "Radio vertical", "Vertical radius") \
	X(HoleDistance,        "Distancia de dibujo", "Render distance") \
	X(HoleHeight,          "Altura", "Height") \
	X(HoleBedrock,         "Bedrock", "Bedrock") \
	X(HoleObsidian,        "Obsidiana", "Obsidian") \
	X(HoleMixed,           "Mixto", "Mixed") \
	X(TipHoleColors,       "Bedrock: todo el hoyo es de bedrock. Obsidiana: todo de obsidiana. Mixto: de los dos.", "Bedrock: the whole hole is bedrock. Obsidian: all obsidian. Mixed: both.") \
	X(AllEspRender,        "Dibujo", "Render") \
	X(AllEspBox,           "Caja", "Box") \
	X(AllEspTracer,        "Línea", "Tracer") \
	X(AllEspBoth,          "Caja y línea", "Box and tracer") \
	X(AllEspRadius,        "Radio de búsqueda", "Search radius") \
	X(AllEspYRange,        "Altura de búsqueda", "Search height") \
	X(AllEspBudget,        "Bloques por tick", "Blocks per tick") \
	X(TipAllEspBudget,     "Cuántos bloques revisa por tick. Más es más rápido para encontrar todo, pero cuesta más al teléfono.", "How many blocks it checks per tick. More finds everything faster but costs the phone more.") \
	X(AllEspMaxBoxes,      "Máximo de cajas", "Max boxes") \
	X(TipAllEspMaxBoxes,   "Solo se dibujan las más cercanas. Muchas cajas bajan los FPS.", "Only the closest ones are drawn. Many boxes lower FPS.") \
	X(AllEspFound,         "Encontrados: %d", "Found: %d") \
	X(SectionAllEspBlocks, "Bloques", "Blocks") \
	X(SectionAllEspEntities, "Entidades", "Entities") \
	X(AllEspFilter,        "Filtrar la lista", "Filter the list") \
	X(AllEspSelectedCount, "%d tipos elegidos", "%d types selected") \
	X(AllEspClear,         "Quitar todos", "Clear all") \
	X(AllEspCustom,        "Lista propia", "Custom list") \
	X(TipAllEspCustom,     "Nombres separados por coma, como dark_oak, sign. Marca todo bloque cuyo nombre contenga alguno.", "Comma-separated names, like dark_oak, sign. Marks every block whose name contains one of them.") \
	X(CatStorage,          "Almacenamiento", "Storage") \
	X(CatUtility,          "Utilidad", "Utility") \
	X(CatSpawner,          "Generadores", "Spawners") \
	X(CatPortal,           "Portales y obsidiana", "Portals and obsidian") \
	X(CatOre,              "Minerales", "Ores") \
	X(CatValuable,         "Bloques valiosos", "Valuable blocks") \
	X(CatNether,           "Nether", "Nether") \
	X(CatRedstone,         "Redstone", "Redstone") \
	X(CatLight,            "Luz", "Light") \
	X(CatNature,           "Naturaleza", "Nature") \
	X(CatWorld,            "Líquidos", "Fluids")

// Surround y Platform (surround_gatyo.h, platform_gatyo.h).
#define GATYO_SURROUND_STRINGS(X) \
	X(SurroundFloor,       "Piso", "Floor") \
	X(TipSurroundFloor,    "Pone también el bloque bajo tus pies.", "Also places the block under your feet.") \
	X(SurroundSupport,     "Soporte", "Support") \
	X(TipSurroundSupport,  "Si una pared no tiene dónde apoyarse, primero pone el bloque de abajo.", "If a wall has nothing to rest on, it places the block under it first.") \
	X(SurroundCorners,     "Diagonales", "Diagonals") \
	X(TipSurroundCorners,  "Tapa también las esquinas del anillo.", "Also covers the corners of the ring.") \
	X(SurroundNetherite,   "Netherite si no hay obsidiana", "Netherite if no obsidian") \
	X(SurroundEatStop,     "Pausa al comer", "Pause while eating") \
	X(TipSurroundEatStop,  "Cambiar de slot mientras comes corta la manzana.", "Switching slots while you eat cuts the apple.") \
	X(SurroundJump,        "Apagar al saltar", "Disable on jump") \
	X(SurroundCenter,      "Centrar", "Center") \
	X(TipSurroundCenter,   "Al encenderlo te empuja al centro del bloque, así basta un anillo de 4. Algunos servidores pueden devolverte.", "When turned on it nudges you to the center of the block so a ring of 4 is enough. Some servers may pull you back.") \
	X(SurroundCrystals,    "Romper cristales", "Break crystals") \
	X(TipSurroundCrystals, "Golpea los cristales que ocupan un hueco del surround para poder taparlo.", "Hits crystals that sit in a surround gap so it can be filled.") \
	X(SurroundDelay,       "Retardo (ticks)", "Delay (ticks)") \
	X(SurroundRender,      "Render", "Render") \
	X(SurroundFade,        "Fade", "Fade") \
	X(SurroundFill,        "Relleno", "Fill") \
	X(SurroundLine,        "Línea", "Line") \
	X(SurroundStatus,      "Estado: %s", "Status: %s") \
	X(SurroundStIdle,      "apagado", "off") \
	X(SurroundStDone,      "completo", "complete") \
	X(SurroundStPlacing,   "colocando", "placing") \
	X(SurroundStNoBlocks,  "no hay obsidiana en la hotbar", "no obsidian in the hotbar") \
	X(SurroundStBlocked,   "algo ocupa un hueco (entidad o cristal)", "something sits in a gap (entity or crystal)") \
	X(SurroundStPaused,    "en pausa mientras comes", "paused while eating") \
	X(PlatformRadius,      "Radio", "Radius") \
	X(TipPlatformRadius,   "Cuántos bloques hacia cada lado del que tienes bajo los pies.", "How many blocks to each side of the one under your feet.") \
	X(PlatformSupport,     "Soporte", "Support") \
	X(TipPlatformSupport,  "Si la plataforma no tiene dónde apoyarse, construye un camino desde el bloque sólido más cercano.", "If the platform has nothing to rest on, it builds a path from the closest solid block.") \
	X(PlatformProximity,   "Alcance del soporte", "Support reach") \
	X(PlatformStNoBlock,   "necesitas un bloque en la mano", "you need a block in your hand") \
	X(PlatformStPlacing,   "colocando", "placing") \
	X(PlatformStDone,      "completa", "complete") \
	X(PlatformStNoAnchor,  "nada donde apoyarla (prueba Soporte)", "nothing to rest it on (try Support)")

// PacketMine, AutoTrap, AutoAnchor, AutoBed y AutoCity (explosives_gatyo.h y
// los modulos que cuelgan de el).
#define GATYO_BLAST_STRINGS(X) \
	X(TabBlast,            "Explosivos", "Blasts") \
	X(TabCpvp,             "CPvP", "CPvP") \
	X(TabAmbience,         "Ambiente", "Ambience") \
	X(TabEffects,          "Efectos", "Effects") \
	X(PmType,              "Tipo", "Type") \
	X(PmTypeNormal,        "Normal", "Normal") \
	X(PmTypeContinue,      "Continuo", "Continue") \
	X(PmTypeInstant,       "Instantáneo", "Instant") \
	X(PmTypeRetry,         "Reintento", "Retry") \
	X(TipPmType,           "Normal rompe el bloque y termina. Continuo se queda en el bloque y lo vuelve a romper cuando reaparece. Instantáneo salta el minado. Reintento revisa si el bloque sigue ahí y repite.", "Normal breaks the block and stops. Continue stays on the block and breaks it again when it reappears. Instant skips the mining time. Retry checks whether the block is still there and repeats.") \
	X(PmSpeed,             "Velocidad", "Speed") \
	X(TipPmSpeed,          "Multiplica el progreso de cada tick. Más de 1 puede hacer que el servidor rechace el golpe.", "Multiplies each tick's progress. Above 1 the server may reject the break.") \
	X(PmRange,             "Alcance", "Range") \
	X(TipPmRange,          "Distancia máxima al bloque; más lejos se pausa.", "Farthest distance to the block; beyond it the mining pauses.") \
	X(PmDelay,             "Retardo del golpe (ticks)", "Break delay (ticks)") \
	X(TipPmDelay,          "Ticks de espera con el progreso completo antes del golpe final.", "Ticks to wait at full progress before the final break.") \
	X(PmContinueReset,     "Reinicio", "Reset") \
	X(TipPmContinueReset,  "Progreso con el que arranca cada vuelta de Continuo y Reintento. 1 rompe al instante.", "Progress each Continue and Retry round starts at. 1 breaks at once.") \
	X(PmContinueDelay,     "Espera (continuo)", "Wait (continue)") \
	X(PmRetryDelay,        "Revisar tras (ticks)", "Check after (ticks)") \
	X(TipPmRetryDelay,     "Ticks que se espera tras el golpe para ver si el bloque se fue.", "Ticks to wait after the break to see whether the block is gone.") \
	X(PmMultitask,         "Multitarea", "Multitask") \
	X(PmMtNormal,          "Normal (pausa al comer)", "Normal (pause while eating)") \
	X(PmMtStrict,          "Estricto (reinicia)", "Strict (resets)") \
	X(PmMtNone,            "Ninguna", "None") \
	X(TipPmMultitask,      "Qué hacer si comes o usas un item mientras se mina.", "What to do if you eat or use an item while mining.") \
	X(PmStIdle,            "sin bloque", "no block") \
	X(PmStMining,          "minando", "mining") \
	X(PmStWaiting,         "esperando", "waiting") \
	X(PmStPaused,          "en pausa mientras comes", "paused while eating") \
	X(PmStRange,           "fuera de alcance", "out of range") \
	X(PmStUnbreakable,     "no se puede romper (bedrock o sin herramienta)", "can't be broken (bedrock or no tool)") \
	X(PmStDone,            "listo", "done") \
	X(AutoTrapRange,       "Rango de objetivos", "Target range") \
	X(AutoTrapTargets,     "Objetivos a la vez", "Targets at once") \
	X(TipAutoTrapTargets,  "A cuántos jugadores encierra al mismo tiempo, los más cercanos primero.", "How many players it traps at once, closest first.") \
	X(TipAutoTrapHeight,   "Cuántas capas de pared ponen alrededor del jugador, desde sus pies.", "How many wall layers go around the player, counted from their feet.") \
	X(TipAutoTrapRoof,     "Cierra la tapa sobre su cabeza (con su anillo de apoyo).", "Closes the lid over their head (with its supporting ring).") \
	X(TipAutoTrapFloor,    "Pone también un bloque bajo sus pies si hay aire.", "Also places a block under their feet if there is air.") \
	X(TipAutoTrapCorners,  "Cierra las diagonales del anillo. Cuesta más bloques.", "Closes the ring's diagonals. Costs more blocks.") \
	X(TipAutoTrapSupport,  "Si una pared no tiene dónde apoyarse, primero pone el bloque de abajo.", "If a wall has nothing to rest on, it places the block below first.") \
	X(AtStNoTarget,        "sin jugadores en alcance", "no players in range") \
	X(BlastTargetRange,    "Rango de objetivos", "Target range") \
	X(BlastPlaceRange,     "Rango de colocación", "Place range") \
	X(BlastProximity,      "Cercanía", "Proximity") \
	X(TipBlastProximity,   "Cuántos bloques alrededor del rival se revisan.", "How many blocks around the target are checked.") \
	X(BlastEnemyDamage,    "Daño mínimo al rival", "Min enemy damage") \
	X(TipBlastEnemyDamage, "No coloca si la explosión le hace menos que esto.", "Won't place if the blast deals less than this.") \
	X(BlastSelfDamage,     "Daño máximo propio", "Max self damage") \
	X(TipBlastSelfDamage,  "No coloca si la explosión te hace más que esto, ni si te mataría.", "Won't place if the blast deals you more than this, or if it would kill you.") \
	X(BlastPriority,       "Prioridad", "Priority") \
	X(BlastPriDamage,      "Daño", "Damage") \
	X(BlastPriDistance,    "Distancia", "Distance") \
	X(BlastColors,         "Color de explosivos", "Blast color") \
	X(TipAutoAnchor,       "Solo explota fuera del Nether. Necesita anchors y glowstone en la hotbar.", "Only explodes outside the Nether. Needs anchors and glowstone in the hotbar.") \
	X(TipAutoBed,          "Solo explota en el Nether y el End. Necesita camas en la hotbar.", "Only explodes in the Nether and the End. Needs beds in the hotbar.") \
	X(TipAbRotate,         "Apunta el yaw un tick antes de colocar para que la cama salga hacia donde toca. Sin esto la cabeza queda donde caiga.", "Aims the yaw one tick before placing so the bed faces the right way. Without it the head lands wherever.") \
	X(AaStNether,          "los anchors no explotan en el Nether", "anchors don't explode in the Nether") \
	X(AaStNoAnchor,        "no hay anchors en la hotbar", "no anchors in the hotbar") \
	X(AaStNoGlowstone,     "no hay glowstone en la hotbar", "no glowstone in the hotbar") \
	X(AaStNoSpot,          "sin lugar válido junto al rival", "no valid spot next to the target") \
	X(AaStSelfDamage,      "%d lugares te harían más de %.1f: ponte armadura o sube el tope", "%d spots would deal you more than %.1f: wear armor or raise the cap") \
	X(AaStWorking,         "trabajando", "working") \
	X(AbStOverworld,       "las camas no explotan en el Overworld", "beds don't explode in the Overworld") \
	X(AbStNoBed,           "no hay camas en la hotbar", "no beds in the hotbar") \
	X(AbStNoSpot,          "sin lugar válido junto al rival", "no valid spot next to the target") \
	X(AbStAiming,          "apuntando el yaw de la cama", "aiming the bed's yaw") \
	X(PcStNoSetup,         "sin armado válido junto al rival", "no valid setup next to the target") \
	X(PcStPaused,          "en pausa (comiendo o tocando)", "paused (eating or manual action)") \
	X(PcStBase,            "poniendo la base del cristal", "placing the crystal base") \
	X(PcStSupport,         "poniendo apoyos para el pistón", "placing piston supports") \
	X(PcStNoCrystal,       "no hay cristales (revisa Buscar items en)", "no crystals (check SpoofMode)") \
	X(PcStNoPiston,        "no hay pistones (revisa Buscar items en)", "no pistons (check SpoofMode)") \
	X(PcStNoRedstone,      "no hay bloques de redstone (revisa Buscar items en)", "no redstone blocks (check SpoofMode)") \
	X(PcStDelay,           "esperando (Espera)", "waiting (Delay)") \
	X(PcStRot,             "esperando que el paquete lleve el yaw del pistón", "waiting for a packet with the piston yaw") \
	X(PcStRotReal,         "el paquete no confirmó el yaw: girando la cámara", "the packet didn't confirm the yaw: turning the camera") \
	X(PcStRotForced,       "el yaw no se confirmó: se pone el pistón igual", "the yaw wasn't confirmed: placing the piston anyway") \
	X(PcStFailPiston,      "no se pudo poner el pistón: %s", "couldn't place the piston: %s") \
	X(PcStFailCrystal,     "no se pudo poner el cristal: %s", "couldn't place the crystal: %s") \
	X(PcStFailRedstone,    "no se pudo poner la redstone: %s", "couldn't place the redstone: %s") \
	X(PcStPlaced,          "armado colocado", "setup placed") \
	X(PcStRetract,         "retrayendo el pistón (rompe la redstone)", "retracting the piston (breaking the redstone)") \
	X(PcStWaitBoom,        "esperando que explote el cristal", "waiting for the crystal to explode") \
	X(PcWhyCell,           "no es la celda del armado", "not the setup cell") \
	X(PcWhyReach,          "fuera de alcance", "out of reach") \
	X(PcWhyOccupied,       "la celda está ocupada", "the cell is occupied") \
	X(PcWhyEntity,         "hay una entidad en la celda", "an entity is in the cell") \
	X(PcWhyCrystal,        "ya hay un cristal", "a crystal is already there") \
	X(PcWhyBase,           "la base no es obsidiana", "the base isn't obsidian") \
	X(PcWhyCooldown,       "esperando la obsidiana recién puesta", "waiting for the obsidian just placed") \
	X(PcWhyNoClick,        "no hay bloque al que hacerle clic", "no block to click") \
	X(PcWhyNoItem,         "falta el item", "item missing") \
	X(PcWhySwap,           "trayendo el item a la hotbar", "moving the item to the hotbar") \
	X(PcWhyBuild,          "el juego rechazó la colocación", "the game rejected the placement") \
	X(CtRange,             "Rango del rival", "Target range") \
	X(CtReach,             "Alcance al bloque", "Block reach") \
	X(TipCtReach,          "Distancia máxima al bloque que se rompe.", "Farthest distance to the block it breaks.") \
	X(CtMode,              "Explosivo", "Explosive") \
	X(CtModeAuto,          "Auto", "Auto") \
	X(CtModeCrystal,       "Cristal", "Crystal") \
	X(CtModeAnchor,        "Anchor", "Anchor") \
	X(CtModeBed,           "Cama", "Bed") \
	X(TipCtMode,           "Auto prueba cristal, anchor y cama con lo que haya en la hotbar y lo que explote en la dimensión.", "Auto tries crystal, anchor and bed with what is in the hotbar and what explodes in the dimension.") \
	X(CtEnclosed,          "Solo si está encerrado", "Only when enclosed") \
	X(TipCtEnclosed,       "Actúa solo con rivales rodeados de bloques por los cuatro lados.", "Only acts on targets with a block on all four sides.") \
	X(CtBurrow,            "Romper su burrow", "Break their burrow") \
	X(TipCtBurrow,         "Si el rival está dentro de un bloque, rompe ese bloque primero.", "If the target is inside a block, it breaks that block first.") \
	X(CtPlaceAt,           "Poner el cristal al (%)", "Place crystal at (%)") \
	X(TipCtPlaceAt,        "Progreso del minado al que se pone el cristal sobre el bloque. 0 lo pone al empezar.", "Mining progress at which the crystal goes on top of the block. 0 places it at the start.") \
	X(CtHit,               "Golpear el cristal", "Hit the crystal") \
	X(TipCtHit,            "Golpea el cristal apenas cae el bloque, si el daño pasa el mínimo.", "Hits the crystal as soon as the block falls, if the damage passes the minimum.") \
	X(CtStNotEnclosed,     "el rival no está encerrado", "the target isn't enclosed") \
	X(CtStNoCandidate,     "ningún bloque cumple el daño o el alcance", "no block meets the damage or reach") \
	X(CtStMining,          "minando (%d%%)", "mining (%d%%)") \
	X(CtStExplosive,       "rematando", "finishing") \
	X(CtStDone,            "listo", "done") \
	X(CtStNoItems,         "faltan items en la hotbar (cristal, anchor y glowstone, o cama)", "items missing in the hotbar (crystal, anchor and glowstone, or bed)") \
	X(AaStNoDetonator,     "falta un item que no sea bloque para detonar (espada, herramienta o un slot vacío)", "needs a non-block item to detonate (sword, tool or an empty slot)") \
	X(AaStRejected,        "el servidor no acepta la carga; se prueba en otro lugar", "the server rejects the charge; trying another spot") \
	X(FxStyle,             "Estilo del render", "Render style") \
	X(FxSlide,             "Deslizar", "Slide") \
	X(TipFxSlide,          "La marca se desliza de un lugar al siguiente en vez de saltar.", "The mark glides from one spot to the next instead of jumping.") \
	X(FxSlideSpeed,        "Velocidad del deslizamiento", "Slide speed") \
	X(FxText,              "Texto", "Text") \
	X(TipFxText,           "Muestra el daño al rival, el tuyo, las cargas y el progreso.", "Shows the damage to the target, yours, the charges and the progress.") \
	X(FxTextColor,         "Color del texto", "Text color") \
	X(FxPulse,             "Pulso", "Pulse") \
	X(TipFxPulse,          "El relleno late suavemente; lo que se coloca en este tick late más fuerte.", "The fill pulses softly; whatever is placed this tick pulses harder.") \
	X(FxShaded,            "Sombreado", "Shading") \
	X(TipFxShaded,         "Sombrea las caras como un bloque: arriba claro, abajo oscuro.", "Shades the faces like a block: light on top, dark below.") \
	X(FxShockwave,         "Onda al explotar", "Shockwave") \
	X(TipFxShockwave,      "Un anillo que se abre, un destello y chispas cuando algo explota o se rompe.", "An expanding ring, a flash and sparks when something explodes or breaks.") \
	X(PmColorStart,        "Color al empezar", "Start color") \
	X(PmColorEnd,          "Color al terminar", "End color")

// Charms (charms_gatyo.h).
#define GATYO_CHARMS_STRINGS(X) \
	X(CharmsSelf,          "Incluirte", "Include yourself") \
	X(TipCharmsSelf,       "También tus pops y tu muerte (en primera persona el fantasma queda alrededor de la cámara).", "Your own pops and death too (in first person the ghost surrounds the camera).") \
	X(CharmsFriends,       "Incluir amigos", "Include friends") \
	X(CharmsRainbow,       "Arcoíris", "Rainbow") \
	X(CharmsPop,           "Pop (tótem)", "Pop (totem)") \
	X(TipCharmsPop,        "Cuando alguien usa un tótem queda un fantasma con su forma que sube y se desvanece, como el PopChams de GatoClient.", "When someone pops a totem, a ghost of them rises and fades, like GatoClient's PopChams.") \
	X(CharmsDeath,         "Muerte", "Death") \
	X(TipCharmsDeath,      "Un efecto donde muere un jugador, como el DeathEffect de GatoClient.", "An effect where a player dies, like GatoClient's DeathEffect.") \
	X(CharmsHit,           "Partículas de golpe", "Hit particles") \
	X(TipCharmsHit,        "Partículas que saltan del objetivo hacia ti cuando le pegas (a mano o con las auras).", "Particles that burst from the target toward you when you hit it (by hand or with the auras).") \
	X(CharmsDuration,      "Duración (s)", "Duration (s)") \
	X(CharmsRise,          "Subida (bloques)", "Rise (blocks)") \
	X(CharmsExpand,        "Expansión", "Expand") \
	X(CharmsStyle,         "Estilo", "Style") \
	X(CharmsSoul,          "Alma", "Soul") \
	X(CharmsLightning,     "Rayo", "Lightning") \
	X(CharmsBurst,         "Estallido", "Burst") \
	X(CharmsHelix,         "Hélice", "Helix") \
	X(CharmsNova,          "Nova", "Nova") \
	X(CharmsCubes,         "Cubos", "Cubes") \
	X(CharmsSparks,        "Chispas", "Sparks") \
	X(CharmsRing,          "Anillo", "Ring") \
	X(CharmsSize,          "Tamaño", "Size") \
	X(CharmsCount,         "Cantidad", "Count") \
	X(CharmsSpeed,         "Velocidad", "Speed") \
	X(CharmsDamageOnly,    "Solo golpes con daño", "Only damaging hits") \
	X(TipCharmsDamageOnly, "Ignora los golpes mientras el objetivo sigue invulnerable: las auras pegan más seguido de lo que hacen daño.", "Skips hits while the target is still invulnerable: the auras hit more often than they deal damage.") \
	X(CharmsMobs,          "También criaturas", "Mobs too") \
	X(CharmsTest,          "Probar", "Preview") \
	X(TipCharmsTest,       "Muestra los efectos encendidos delante de ti.", "Shows the enabled effects in front of you.")

// +999 Aura, Switch y tridente de las auras, AutoHotbar, Nametags y las frases
// propias del Chat.
#define GATYO_EXTRA_STRINGS(X) \
	X(TabPlus999,          "AuraV2", "AuraV2") \
	X(TipP9Rotation,       "Silent solo cambia lo que recibe el servidor; desde Strafe también giran tu cabeza y tu cuerpo. AirHvH Pro, Adaptive, Apex, Spectre y Aegis predicen el movimiento del rival.", "Silent only changes what the server receives; from Strafe on your head and body turn too. AirHvH Pro, Adaptive, Apex, Spectre and Aegis predict the target's movement.") \
	X(TipP9VertOffset,     "Solo lo usa AirHvH Pro: sube o baja el punto al que apunta.", "Only AirHvH Pro uses it: raises or lowers the aim point.") \
	X(AuraSwitch,          "Cambio de arma", "Weapon switch") \
	X(AuraSwitchFull,      "Normal", "Normal") \
	X(AuraSwitchSilent,    "Silencioso", "Silent") \
	X(TipAuraSwitch,       "Pone la mejor arma de la hotbar antes de pegar. Normal la deja en la mano; Silencioso vuelve al slot que tenías después del golpe.", "Puts the best hotbar weapon in your hand before hitting. Normal leaves it there; Silent goes back to your slot after the hit.") \
	X(AuraRainMode,        "Modo lluvia", "Rain mode") \
	X(TipAuraRainMode,     "Si está lloviendo y el rival tiene el cielo abierto encima, pega con el tridente (Empalamiento hace más daño bajo la lluvia). Lee el clima real del mundo.", "If it is raining and the target has open sky above, hits with the trident (Impaling does more damage in the rain). Reads the world's real weather.") \
	X(AuraAutoTrident,     "Tridente en el agua", "Auto trident") \
	X(TipAuraAutoTrident,  "Si el rival está en el agua, pega con el tridente.", "If the target is in water, hits with the trident.") \
	X(AuraMoveCamera,      "Girar la cámara", "Turn the camera") \
	X(AuraHurttime,        "Respetar invulnerabilidad", "Hurttime check") \
	X(AuraNoSwing,         "Sin animación de golpe", "No swing") \
	X(AuraTargetVisualize, "Marcar objetivo", "Target visualize") \
	X(TipP9TargetVisualize, "Un anillo que sube y baja alrededor del objetivo.", "A ring that moves up and down around the target.") \
	X(AhDelay,             "Espera entre cambios (ticks)", "Delay between swaps (ticks)") \
	X(AhSlot,              "Slot", "Slot") \
	X(TipAutoHotbar,       "Marca los items que quieres y en qué slot de la hotbar van. Si dos piden el mismo slot gana el de más arriba.", "Pick the items you want and which hotbar slot they go to. If two ask for the same slot, the higher one wins.") \
	X(AhSword,             "Espada", "Sword") \
	X(AhPickaxe,           "Pico", "Pickaxe") \
	X(AhObsidian,          "Obsidiana", "Obsidian") \
	X(AhCrystal,           "Cristales", "Crystals") \
	X(AhPotion,            "Pociones de fuerza", "Strength potions") \
	X(AhHarming,           "Pociones de daño", "Harming potions") \
	X(AhBed,               "Camas", "Beds") \
	X(AhAnvil,             "Yunques", "Anvils") \
	X(AhTnt,               "TNT", "TNT") \
	X(AhGapple,            "Manzanas doradas", "Golden apples") \
	X(AhNetherite,         "Bloques de netherite", "Netherite blocks") \
	X(AhPiston,            "Pistones", "Pistons") \
	X(AhRedstone,          "Bloques de redstone", "Redstone blocks") \
	X(AhGlowstone,         "Glowstone", "Glowstone") \
	X(AhAnchor,            "Respawn anchors", "Respawn anchors") \
	X(AhPearl,             "Perlas", "Pearls") \
	X(AhTotem,             "Tótems", "Totems") \
	X(AhXp,                "Botellas de experiencia", "XP bottles") \
	X(NtMode,              "Estilo", "Style") \
	X(NtModeNone,          "Solo fondo", "Background only") \
	X(NtModeUnderline,     "Subrayado", "Underline") \
	X(NtModeOutline,       "Contorno", "Outline") \
	X(NtOpacity,           "Opacidad del fondo", "Background opacity") \
	X(NtTextSize,          "Tamaño del texto", "Text size") \
	X(NtArmor,             "Armadura e items", "Armor and items") \
	X(TipNtArmor,          "Arriba del nombre: segunda mano, armadura y el item de la mano, con su cantidad.", "Above the name: offhand, armor and the held item, with its count.") \
	X(NtSelf,              "El tuyo", "Yours") \
	X(TipNtSelf,           "Tu propio nametag, solo en tercera persona.", "Your own nametag, only in third person.") \
	X(NtDynamic,           "Tamaño por distancia", "Dynamic size") \
	X(TipNtDynamic,        "Más grande de cerca y más chico de lejos.", "Bigger up close, smaller far away.") \
	X(NtHealth,            "Mostrar vida", "Show health") \
	X(NtColoredNames,      "Colores del servidor", "Server colors") \
	X(TipNtColoredNames,   "El nombre con los colores que le pone el servidor en lugar de blanco.", "The name with the server's colors instead of white.") \
	X(NtRectColor,         "Color del borde", "Border color") \
	X(ChatBeforeTitle,     "Frases antes del mensaje", "Phrases before the message") \
	X(ChatAfterTitle,      "Frases después del mensaje", "Phrases after the message") \
	X(ChatCustomRandom,    "Frase al azar", "Random phrase") \
	X(TipChatCustomRandom, "Elige una frase al azar de cada lista. Apagado, las usa en orden: una distinta en cada mensaje.", "Picks a random phrase from each list. When off they're used in order: a different one each message.") \
	X(ChatSymbols,         "Toca un símbolo para agregarlo a la lista:", "Tap a symbol to add it to the list:") \
	X(VmMainHand,          "Mano principal", "Main hand") \
	X(VmOffHand,           "Segunda mano", "Offhand") \
	X(VmPosition,          "Posición X/Y/Z", "Position X/Y/Z") \
	X(TipVmPosition,       "X: derecha e izquierda. Y: arriba y abajo. Z: hacia la cámara o lejos de ella.", "X: right and left. Y: up and down. Z: toward or away from the camera.") \
	X(VmRotation,          "Giro X/Y/Z (grados)", "Rotation X/Y/Z (degrees)") \
	X(VmScale,             "Tamaño X/Y/Z", "Scale X/Y/Z") \
	X(TipVmScale,          "1 es el tamaño normal; un valor negativo lo espeja.", "1 is the normal size; a negative value mirrors it.") \
	X(VmReset,             "Restablecer", "Reset") \
	X(VmCopyToOff,         "Copiar a la segunda mano", "Copy to offhand") \
	X(SwingTicks,          "Duración del golpe (ticks)", "Swing duration (ticks)") \
	X(TipSwingTicks,       "Cuántos ticks dura la animación al pegar o picar. 6 es la normal: más alto es más lento, más bajo más rápido.", "How many ticks the hit or mining animation lasts. 6 is normal: higher is slower, lower is faster.") \
	/* ShulkerPreview */ \
	X(SpTitle,             "Shulker Box", "Shulker Box") \
	X(SpPosition,          "Posición", "Position") \
	X(TipSpPosition,       "Dónde sale la vista previa mientras tienes la shulker seleccionada. Junto a la shulker la pone al lado de su slot.", "Where the preview shows while the shulker is selected. Next to the shulker puts it beside its slot.") \
	X(SpPosTop,            "Arriba", "Top") \
	X(SpPosBottom,         "Abajo", "Bottom") \
	X(SpPosLeft,           "Izquierda", "Left") \
	X(SpPosRight,          "Derecha", "Right") \
	X(SpPosNear,           "Junto a la shulker", "Next to the shulker") \
	X(SpScale,             "Tamaño", "Size") \
	X(SpOpacity,           "Opacidad", "Opacity") \
	X(SpTint,              "Color de la shulker", "Shulker color") \
	X(TipSpTint,           "El panel toma el color de la caja; apagado es gris como el inventario.", "The panel takes the box's color; off, it is gray like the inventory.") \
	/* KillAura: cambio de arma */ \
	X(TipKaSwitch,         "Antes de pegar pone el tridente si llueve sobre el rival (con cielo abierto) o si está en el agua, y si no la mejor espada o hacha. Normal la deja en la mano; Silencioso vuelve a tu slot después del golpe.", "Before hitting it switches to the trident if it is raining on the target (open sky) or the target is in water, otherwise to the best sword or axe. Normal leaves it in your hand; Silent goes back to your slot after the hit.") \
	/* Timer */ \
	X(TimerTps,            "TPS", "TPS") \
	X(TipTimerTps,         "Ticks por segundo. 20 es la velocidad normal del juego.", "Ticks per second. 20 is the game's normal speed.") \
	X(TimerMode,           "Modo", "Mode") \
	X(TimerFixed,          "Fijo", "Fixed") \
	X(TimerBalance,        "Balance", "Balance") \
	X(TipTimerMode,        "Fijo mantiene los TPS siempre. Balance junta ticks de ventaja hasta el máximo y después vuelve a 20 TPS hasta devolverlos, así el servidor no te corrige.", "Fixed always keeps the TPS. Balance builds up extra ticks up to the maximum and then goes back to 20 TPS until they are paid back, so the server doesn't correct you.") \
	X(TimerMaxBalance,     "Ventaja máxima", "Max balance") \
	X(TipTimerMaxBalance,  "Ticks de ventaja que se pueden acumular antes de volver a 20 TPS.", "Extra ticks that can build up before going back to 20 TPS.") \
	X(TimerSuffix,         "%d TPS", "%d TPS") \
	X(TimerCooldown,       "pausa", "cooldown") \
	X(TimerNotFound,       "Timer: no se encontró el reloj del juego", "Timer: the game clock was not found") \
	/* Welcomer */ \
	X(TabWelcomer,         "Welcomer", "Welcomer") \
	X(WelcomerJoin,        "Mensajes al entrar", "Join messages") \
	X(WelcomerLeaveList,   "Mensajes al salir", "Leave messages") \
	X(WelcomerCooldown,    "Espera entre mensajes", "Delay between messages") \
	X(TipWelcomerCooldown, "Segundos mínimos entre dos mensajes al chat del servidor, para que no te expulsen por spam.", "Minimum seconds between two server chat messages, so you don't get kicked for spam.") \
	X(TipWelcomerMessages, "!player! se cambia por el nombre del jugador y !clientname! por el del cliente. $ sirve en lugar de §.", "!player! becomes the player's name and !clientname! the client's name. $ works instead of §.") \
	X(WelcomerLocalJoin,   "§a[+] §f%s entró al servidor", "§a[+] §f%s joined the server") \
	X(WelcomerLocalLeave,  "§c[-] §f%s salió del servidor", "§c[-] §f%s left the server") \
	/* HUD de efectos y armadura */ \
	X(SectionEffects,      "Efectos", "Effects") \
	X(SectionArmor,        "Armadura", "Armor") \
	X(HudScale,            "Tamaño", "Size") \
	X(OffhandSmartShort,   "Inteligente", "Smart") \
	X(EffectInfinite,      "∞", "∞") \
	/* Lista de modulos */ \
	X(AlAlign,             "Alineación", "Alignment") \
	X(AlAlignAuto,         "Automática", "Automatic") \
	X(AlAlignRight,        "Derecha", "Right") \
	X(AlAlignLeft,         "Izquierda", "Left") \
	X(TipAlAlign,          "Automática alinea según el lado de la pantalla donde dejes la lista.", "Automatic aligns according to the side of the screen where you put the list.") \
	X(AlSort,              "Orden", "Order") \
	X(AlSortWidth,         "Por largo", "By length") \
	X(AlSortName,          "Alfabético", "Alphabetical") \
	X(AlSortCategory,      "Por categoría", "By category") \
	X(AlColorMode,         "Color", "Color") \
	X(AlColorPalette,      "Paleta", "Palette") \
	X(AlColorCustom,       "Color propio", "Custom color") \
	X(AlColorWhite,        "Texto blanco", "White text") \
	X(AlBarStyle,          "Barra", "Bar") \
	X(AlBarOuter,          "Exterior", "Outer") \
	X(AlBarInner,          "Interior", "Inner") \
	X(AlBarNone,           "Sin barra", "No bar") \
	X(AlBarOutline,        "Contorno", "Outline") \
	X(AlBgOpacity,         "Opacidad del fondo", "Background opacity") \
	X(AlTextScale,         "Tamaño del texto", "Text size") \
	X(AlModules,           "Módulos en la lista", "Modules in the list") \
	X(AlModulesAll,        "Todos", "All") \
	X(AlModulesCount,      "%d de %d", "%d of %d") \
	X(AlShowAll,           "Mostrar todos", "Show all") \
	X(AlHideAll,           "Ocultar todos", "Hide all") \
	X(TipAlModules,        "Desmarca un módulo para que no aparezca en la lista aunque esté encendido.", "Untick a module so it never shows in the list, even while it's on.") \
	X(WatermarkText,       "Texto de la marca", "Brand text") \
	/* Apariencia */ \
	X(UiRounding,          "Redondeo de esquinas", "Corner rounding") \
	X(TipUiRounding,       "Redondea las esquinas del menú, sus botones y los paneles del HUD.", "Rounds the corners of the menu, its buttons and the HUD panels.") \
	X(ThemeMidnight,       "Medianoche", "Midnight") \
	X(ThemeForest,         "Bosque", "Forest") \
	X(ThemeAmoled,         "AMOLED", "AMOLED") \
	X(TipDoubleTap,        "Toca dos veces el número de un deslizador para escribir el valor con el teclado.", "Double-tap a slider's number to type the value with the keyboard.") \
	X(NumberValue,         "Valor", "Value") \
	/* Archivos */ \
	X(ExportFile,          "Exportar…", "Export…") \
	X(ImportFile,          "Importar…", "Import…") \
	X(ImportProfile,       "Importar perfil…", "Import profile…") \
	X(ExportShort,         "Exportar", "Export") \
	X(PickImage,           "Elegir imagen…", "Choose image…") \
	X(PickVideo,           "Elegir video…", "Choose video…") \
	X(TipFilePicker,       "Abre el explorador de archivos de Android para elegir dónde guardar o qué archivo abrir.", "Opens Android's file explorer to choose where to save or which file to open.") \
	X(NotifyImageImported, "Imagen cargada", "Image loaded") \
	X(NotifyVideoImported, "Video cargado", "Video loaded") \
	X(NotifyVideoError,    "No se pudo reproducir el video", "The video could not be played") \
	X(NotifyProfileImported, "Perfil importado: %s", "Profile imported: %s") \
	X(NotifyFileError,     "No se pudo leer o guardar el archivo", "The file could not be read or saved") \
	X(NotifyFileSaved,     "Archivo guardado: %s", "File saved: %s")

#include "lang_panelanim_gatyo.h"  // animaciones de abrir y cerrar el panel
#include "lang_cardgui_gatyo.h"    // modo Tarjetas del menu

enum StrId {
#define GATYO_STR_ENUM(id, es, en) S_##id,
	GATYO_STRINGS(GATYO_STR_ENUM)
	GATYO_CRYSTAL_STRINGS(GATYO_STR_ENUM)
	GATYO_WORLDESP_STRINGS(GATYO_STR_ENUM)
	GATYO_SURROUND_STRINGS(GATYO_STR_ENUM)
	GATYO_BLAST_STRINGS(GATYO_STR_ENUM)
	GATYO_CHARMS_STRINGS(GATYO_STR_ENUM)
	GATYO_EXTRA_STRINGS(GATYO_STR_ENUM)
	GATYO_PANELANIM_STRINGS(GATYO_STR_ENUM)
	GATYO_CARDGUI_STRINGS(GATYO_STR_ENUM)
#undef GATYO_STR_ENUM
	S_COUNT
};

static const char* const kStringsEs[S_COUNT] = {
#define GATYO_STR_ES(id, es, en) es,
	GATYO_STRINGS(GATYO_STR_ES)
	GATYO_CRYSTAL_STRINGS(GATYO_STR_ES)
	GATYO_WORLDESP_STRINGS(GATYO_STR_ES)
	GATYO_SURROUND_STRINGS(GATYO_STR_ES)
	GATYO_BLAST_STRINGS(GATYO_STR_ES)
	GATYO_CHARMS_STRINGS(GATYO_STR_ES)
	GATYO_EXTRA_STRINGS(GATYO_STR_ES)
	GATYO_PANELANIM_STRINGS(GATYO_STR_ES)
	GATYO_CARDGUI_STRINGS(GATYO_STR_ES)
#undef GATYO_STR_ES
};

static const char* const kStringsEn[S_COUNT] = {
#define GATYO_STR_EN(id, es, en) en,
	GATYO_STRINGS(GATYO_STR_EN)
	GATYO_CRYSTAL_STRINGS(GATYO_STR_EN)
	GATYO_WORLDESP_STRINGS(GATYO_STR_EN)
	GATYO_SURROUND_STRINGS(GATYO_STR_EN)
	GATYO_BLAST_STRINGS(GATYO_STR_EN)
	GATYO_CHARMS_STRINGS(GATYO_STR_EN)
	GATYO_EXTRA_STRINGS(GATYO_STR_EN)
	GATYO_PANELANIM_STRINGS(GATYO_STR_EN)
	GATYO_CARDGUI_STRINGS(GATYO_STR_EN)
#undef GATYO_STR_EN
};

inline const char* T(StrId id) {
	return uiLang == 1 ? kStringsEn[id] : kStringsEs[id];
}

// Etiqueta para widgets: texto traducido con un ID estable ("texto###sN"),
// asi cambiar de idioma no reinicia el estado de pestañas y combos.
const char* TL(StrId id) {
	static char ring[64][192];
	static int slot = 0;
	char* buf = ring[slot];
	slot = (slot + 1) % 64;
	snprintf(buf, sizeof(ring[0]), "%s###s%d", T(id), (int)id);
	return buf;
}

// Formatea una cadena traducida con argumentos (para notificaciones y textos).
// Recibe int y no StrId: va_start no admite un parametro que se promociona.
std::string TF(int id, ...) {
	char buf[256];
	va_list args;
	va_start(args, id);
	vsnprintf(buf, sizeof(buf), T((StrId)id), args);
	va_end(args);
	return buf;
}

// ---------------------------------------------------------------------------
// Registro de modulos: cada interruptor del cliente con su variable, pagina,
// nombre y descripcion. Alimenta el menu, el buscador, los favoritos, los
// keybinds y la lista de modulos activos. La clave de config es el nombre de
// la variable.
// ---------------------------------------------------------------------------
enum ModuleFlags {
	MF_NONE  = 0,
	MF_NOLAN = 1 << 0,  // se oculta cuando hay anti-cheat (isLANGame)
	MF_XRAY  = 1 << 1,  // al cambiar hay que reconstruir los chunks
	MF_LIST  = 1 << 2,  // aparece en la lista de modulos activos del HUD
};

#define GATYO_MODULES(X) \
	X(alwaysSprinting,    PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Correr siempre", "Always sprint", "Mantiene el sprint activo sin tocar el botón de correr.", "Keeps you sprinting without holding the sprint button.") \
	X(noSlowDown,         PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Sin ralentización", "No slowdown", "Comer, usar el escudo o tensar el arco ya no te frena.", "Eating, blocking or drawing a bow no longer slows you down.") \
	X(offSlowdownTrigger, PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Sin telarañas", "No cobweb", "Las telarañas y bloques parecidos ya no te frenan.", "Cobwebs and similar blocks no longer slow you down.") \
	X(noJumpDelay,        PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Salto sin espera", "No jump delay", "Quita la pausa entre saltos seguidos.", "Removes the pause between consecutive jumps.") \
	X(fastFall,           PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Caída rápida", "Fast fall", "Caes más rápido al dejar un borde.", "You fall faster after leaving a ledge.") \
	X(step,               PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Step", "Step", "Subes bloques caminando. Con PM1 sube bordes libres con un impulso vertical acotado en vez de la altura nativa.", "Walk up blocks. With PM1 it climbs clear ledges with a bounded vertical impulse instead of the native step height.") \
	X(ladderFly,          PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Vuelo en escaleras", "Ladder fly", "Subes escaleras y enredaderas a gran velocidad.", "Climb ladders and vines at high speed.") \
	X(noclip,             PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Noclip", "Noclip", "Atraviesas bloques. Combínalo con vuelo para no caer.", "Move through blocks. Combine it with flight to avoid falling.") \
	X(creativeFly,        PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Vuelo creativo", "Creative fly", "Te permite volar como en modo creativo.", "Lets you fly like in creative mode.") \
	X(forceCreativeFly,   PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Forzar vuelo creativo", "Force creative fly", "Mantiene el vuelo aunque el servidor intente quitarlo.", "Keeps flight on even if the server tries to remove it.") \
	X(offWaterTrigger,    PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Sin agua", "No water", "El agua deja de frenarte y de empujarte.", "Water no longer slows or pushes you.") \
	X(strafe,             PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Strafe", "Strafe", "Cambias de dirección en el aire sin perder impulso.", "Change direction mid-air without losing momentum.") \
	X(offDrown,           PAGE_MOVEMENT, MF_LIST,            "Sin ahogo", "No drowning", "Evita el daño por ahogo en agua y lava.", "Prevents drowning damage in water and lava.") \
	X(damageFly,          PAGE_MOVEMENT, MF_LIST,            "Vuelo por daño", "Damage fly", "Te impulsa al recibir daño. Corre para controlarlo.", "Boosts you when you take damage. Sprint to control it.") \
	X(timer,              PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Timer", "Timer", "Acelera los ticks del juego: te mueves, pegas y usas items más rápido. En Balance vuelve a 20 TPS cada tanto para que el servidor no te corrija.", "Speeds up the game ticks: you move, hit and use items faster. Balance drops back to 20 TPS now and then so the server doesn't correct you.") \
	X(timerResyncDamage,  PAGE_MOVEMENT, MF_NONE,            "Resincronizar al recibir daño", "Resync on damage", "Al recibir daño baja a 20 TPS un momento para que tus golpes vuelvan a contar.", "When you take damage it drops to 20 TPS for a moment so your hits register again.") \
	X(gatoFly,            PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Fly", "Fly", "Vuelo de GatoClient. El joystick te mueve; salta para subir y toca agacharse para bajar (otro toque lo para).", "GatoClient flight. The joystick moves you; jump to rise and tap sneak to descend (tap again to stop).") \
	X(bypassFly,          PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "BypassFly", "BypassFly", "Vuelo de GatoClient con fase de bypass al subir mientras te mueves. Mismos controles que Fly.", "GatoClient flight with a bypass phase while rising and moving. Same controls as Fly.") \
	X(flyLookControl,     PAGE_MOVEMENT, MF_NONE,            "Subir y bajar mirando", "Rise and descend by looking", "Además de los botones, mirar hacia arriba o abajo sube o baja. Sin conexión a un servidor siempre está activo.", "Besides the buttons, looking up or down rises or descends. Always on when not connected to a server.") \
	X(flyDynamic,         PAGE_MOVEMENT, MF_NONE,            "Velocidad dinámica", "Dynamic speed", "Al subir usa las velocidades dinámicas en lugar de las normales.", "Uses the dynamic speeds instead of the normal ones while rising.") \
	X(flyAntiKick,        PAGE_MOVEMENT, MF_NONE,            "Anti-expulsión", "Anti-kick", "Oscila un poco en el aire cuando estás quieto para que el servidor no te expulse por volar.", "Bobs slightly in the air while idle so the server doesn't kick you for flying.") \
	X(killAura,           PAGE_COMBAT,   MF_LIST,            "KillAura", "KillAura", "Ataca automáticamente a los jugadores dentro del alcance.", "Automatically attacks players within range.") \
	X(gatoAuraX,          PAGE_COMBAT,   MF_LIST,            "SavageAura", "SavageAura", "Aura de GatoClient con 16 modos de rotación: ataca a los jugadores dentro del alcance y gira hacia ellos.", "SavageClient aura with 16 rotation modes: attacks players within range and turns toward them.") \
	X(gaxHurttime,        PAGE_COMBAT,   MF_NONE,            "Respetar invulnerabilidad", "Hurttime check", "No golpea mientras el objetivo sigue invulnerable por el golpe anterior.", "Doesn't hit while the target is still invulnerable from the last hit.") \
	X(gaxAttackMobs,      PAGE_COMBAT,   MF_NONE,            "Atacar mobs", "Attack mobs", "También ataca a los mobs dentro del alcance.", "Also attacks mobs within range.") \
	X(gaxRandomizeHit,    PAGE_COMBAT,   MF_NONE,            "Golpes aleatorios", "Randomize hit", "Usa la probabilidad de golpe para saltarse algunos ataques.", "Uses the hit chance to skip some attacks.") \
	X(gaxTargetVisualize, PAGE_COMBAT,   MF_NONE,            "Marcar objetivo", "Target visualize", "Dibuja la caja del objetivo actual.", "Draws the current target's box.") \
	X(gaxNoSwing,         PAGE_COMBAT,   MF_NONE,            "Sin animación de golpe", "No swing", "Ataca sin mover el brazo.", "Attacks without swinging the arm.") \
	X(gaxMoveCamera,      PAGE_COMBAT,   MF_NONE,            "Girar la cámara", "Turn the camera", "Además de la cabeza y de lo que recibe el servidor, gira tu cámara hacia el objetivo, como en GatoClient.", "Besides your head and what the server receives, turns your camera toward the target, like GatoClient.") \
	X(offhand,            PAGE_COMBAT,   MF_LIST,            "AutoTotem", "AutoTotem", "Pone un tótem o un escudo en la segunda mano desde el inventario; en modo Smart elige según tu vida.", "Equips a totem or a shield in your offhand from the inventory; Smart picks by your health.") \
	X(offhandSmart,       PAGE_COMBAT,   MF_NONE,            "Modo inteligente", "Smart mode", "Escudo con vida alta y tótem con vida baja.", "Shield at high health, totem at low health.") \
	X(offhandSurroundOnly, PAGE_COMBAT,  MF_NONE,            "Escudo solo rodeado", "Shield only when surrounded", "Solo pone el escudo si los cuatro bloques alrededor de tus pies son sólidos.", "Only uses the shield if the four blocks around your feet are solid.") \
	X(offhandInstantPop,  PAGE_COMBAT,   MF_NONE,            "Cambio instantáneo al popear", "Instant swap on pop", "Cuando se te rompe un tótem pone otro en el mismo momento en que llega el pop, sin esperar al siguiente tick ni la demora.", "When a totem breaks it puts another one in the moment the pop arrives, without waiting for the next tick or the delay.") \
	X(popCounter,         PAGE_COMBAT,   MF_LIST,            "PopCounter", "PopCounter", "Cuenta los tótems que usa cada jugador y lo avisa en tu chat, como el PopCounter de GatoClient. También avisa cuántos usó al morir.", "Counts the totems each player uses and tells you in your chat, like GatoClient's PopCounter. It also tells you how many they used when they die.") \
	X(popCountSelf,       PAGE_COMBAT,   MF_NONE,            "Contar los tuyos", "Track self", "También avisa cuando tú usas un tótem.", "Also tells you when you use a totem.") \
	X(popCountFriends,    PAGE_COMBAT,   MF_NONE,            "Contar amigos", "Track friends", "También avisa cuando un amigo usa un tótem.", "Also tells you when a friend uses a totem.") \
	X(popSendPop,         PAGE_COMBAT,   MF_NONE,            "Mensaje al popear", "Send pop message", "Escribe en el chat del servidor cuando un enemigo usa un tótem, con uno de tus mensajes.", "Writes in the server chat when an enemy uses a totem, with one of your messages.") \
	X(popSendDeath,       PAGE_COMBAT,   MF_NONE,            "Mensaje al morir", "Send death message", "Escribe en el chat del servidor cuántos tótems usó un enemigo al morir.", "Writes in the server chat how many totems an enemy used when they die.") \
	X(popRandomMessage,   PAGE_COMBAT,   MF_NONE,            "Mensajes al azar", "Random messages", "Elige un mensaje al azar de la lista. Apagado, los usa en orden.", "Picks a random message from the list. When off, they're used in order.") \
	X(useGeyserCooldown,  PAGE_COMBAT,   MF_NONE,           "Espera de Geyser", "Geyser cooldown", "Sincroniza los golpes con la recarga de ataque de los servidores Geyser.", "Syncs hits with the attack cooldown used by Geyser servers.") \
	X(hitBox,             PAGE_COMBAT,   MF_LIST,            "Hitbox", "Hitbox", "Agranda el ancho y el alto de la caja de los jugadores (y de los mobs si quieres) para acertar más fácil.", "Enlarges the width and height of players' boxes (and mobs' if you want) so they are easier to hit.") \
	X(swing,              PAGE_COMBAT,   MF_NONE,            "Animación de golpe", "Swing", "Muestra la animación del brazo al atacar.", "Plays the arm swing animation when attacking.") \
	X(rotations,          PAGE_COMBAT,   MF_NONE,            "Rotaciones", "Rotations", "Gira la cabeza y el cuerpo hacia el objetivo.", "Turns your head and body toward the target.") \
	X(targetLock,         PAGE_COMBAT,   MF_NONE,            "Fijar objetivo", "Target lock", "Mueve tu cámara para seguir al objetivo.", "Moves your camera to follow the target.") \
	X(hurtCheck,          PAGE_COMBAT,   MF_NONE,            "Respetar invulnerabilidad", "Hurt check", "No ataca mientras el objetivo sigue invulnerable por el golpe anterior.", "Skips attacks while the target is still invulnerable from the last hit.") \
	X(emulateNativeAttack,PAGE_COMBAT,   MF_NONE,            "Simular ataque nativo", "Simulate native attack", "Ataca como si tocaras la pantalla. Se recomienda activar el toque dividido.", "Attacks as if you tapped the screen. Split touch is recommended.") \
	X(mobAura,            PAGE_COMBAT,   MF_LIST,            "MobAura", "MobAura", "Ataca automáticamente a las criaturas cercanas.", "Automatically attacks nearby mobs.") \
	X(killItems,          PAGE_COMBAT,   MF_LIST,            "Destruir objetos cercanos", "Kill nearby items", "Golpea los objetos tirados en el suelo a tu alrededor.", "Hits dropped items lying around you.") \
	X(antiFireball,       PAGE_COMBAT,   MF_LIST,            "Anti bola de fuego", "Anti fireball", "Devuelve las bolas de fuego que se acercan.", "Deflects incoming fireballs.") \
	X(autoClicker,        PAGE_COMBAT,   MF_LIST,            "Autoclic", "Auto clicker", "Ataca o rompe una y otra vez con el retraso elegido.", "Attacks or breaks repeatedly with the chosen delay.") \
	X(antiKnockback,      PAGE_COMBAT,   MF_NOLAN | MF_LIST, "Velocity", "Velocity", "Controla el empuje que recibes: Horizontal y Vertical son el porcentaje que se aplica (0 = nada).", "Controls the knockback you take: Horizontal and Vertical are the percentage applied (0 = none).") \
	X(clickAutoMine,      PAGE_BUILDING, MF_LIST,            "Minado con un toque", "One-tap auto mine", "Mina el bloque completo con un solo toque.", "Mines the whole block with a single tap.") \
	X(fastBridge,         PAGE_BUILDING, MF_LIST,            "Construcción automática", "Auto build", "Coloca bloques sin parar mientras mantienes el botón de construir.", "Keeps placing blocks while you hold the build button.") \
	X(blockReach,         PAGE_BUILDING, MF_LIST,            "BlockReach", "BlockReach", "Alarga hasta dónde puedes colocar y romper bloques.", "Extends how far you can place and break blocks.") \
	X(antiBot,            PAGE_PLAYERS,  MF_NONE,            "Anti bot", "Anti bot", "Detecta jugadores falsos del servidor y los ignora en la lista, el ESP y el aura.", "Detects fake server players and ignores them in the list, the ESP and the aura.") \
	X(fakePlayer,         PAGE_PLAYERS,  MF_LIST,            "Jugador falso", "Fake player", "Agrega un jugador de prueba con física, vida, armadura y tótems que solo existe en tu cliente, como el FakePlayer de GatoClient.", "Adds a test player with physics, health, armor and totems that only exists on your client, like GatoClient's FakePlayer.") \
	X(fakePlayerGapples,  PAGE_PLAYERS,  MF_NONE,            "Come manzanas doradas", "Eats golden apples", "Con poca vida come una manzana dorada: absorción y regeneración, como un jugador.", "At low health it eats a golden apple: absorption and regeneration, like a player.") \
	X(fakePlayerMove,     PAGE_PLAYERS,  MF_NONE,            "Caminar en círculo", "Walk in circles", "El jugador falso da vueltas alrededor de donde apareció.", "The fake player walks around where it appeared.") \
	X(fakePlayerCombat,   PAGE_PLAYERS,  MF_NONE,            "Pelea simulada", "Simulated fight", "Recibe golpes tuyos cada poco, con el arma que tengas en la mano: usa sus tótems, muere y reaparece.", "Takes hits from you every so often, with the weapon in your hand: uses its totems, dies and respawns.") \
	X(fakePlayerNoKnockback, PAGE_PLAYERS, MF_NONE,          "Sin empuje", "No knockback", "Los golpes y las explosiones no lo mueven, como el FakePlayer de GatoClient: se queda en su sitio para probar cristales y auras.", "Hits and explosions don't move it, like GatoClient's FakePlayer: it stays put to test crystals and auras.") \
	X(fakePlayerInfinite, PAGE_PLAYERS,  MF_NONE,            "Vida infinita", "Infinite health", "Nunca muere: cada golpe mortal le hace usar un tótem que no se gasta y vuelve con la vida llena, como en GatoClient. El contador de pops los cuenta igual.", "Never dies: every lethal hit pops a totem that never runs out and it comes back at full health, like in GatoClient. The pop counter still counts them.") \
	X(xrayDefault,        PAGE_VISUALS,  MF_XRAY | MF_LIST,  "Xray", "Xray", "Muestra los minerales elegidos a través de los bloques.", "Shows the selected ores through blocks.") \
	X(xrayCaves,          PAGE_VISUALS,  MF_LIST,            "Xray de cuevas", "Xray caves", "Deja ver las cuevas a través del terreno.", "Lets you see caves through terrain.") \
	X(xrayCam,            PAGE_VISUALS,  MF_LIST,            "Cámara Xray", "Xray camera", "En tercera persona, la cámara atraviesa los bloques.", "In third person, the camera passes through blocks.") \
	X(enableFov,          PAGE_VISUALS,  MF_LIST,            "FOV personalizado", "Custom FOV", "Cambia el campo de visión con el control deslizante.", "Changes the field of view with the slider.") \
	X(customFov,          PAGE_VISUALS,  MF_LIST,            "FOV sin límite", "Unlimited FOV", "Reemplaza el campo de visión por un valor fijo de 1 a 359, como el CustomFov de GatoClient.", "Replaces the field of view with a fixed value from 1 to 359, like GatoClient's CustomFov.") \
	X(fullBright,         PAGE_VISUALS,  MF_LIST,            "Brillo total", "Full bright", "Ilumina todo como si fuera de día.", "Lights everything up as if it were daytime.") \
	X(osmtBoost,          PAGE_VISUALS,  MF_LIST,            "Optimización OSMT", "OSMT boost", "Simplifica el renderizado para ganar FPS.", "Simplifies rendering to gain FPS.") \
	X(look360,            PAGE_VISUALS,  MF_LIST,            "Vista libre", "Freelook", "Mueve la cámara sin girar a tu personaje.", "Move the camera without turning your character.") \
	X(noHurtCam,          PAGE_VISUALS,  MF_LIST,            "Sin sacudida por daño", "No hurt cam", "Quita el temblor de cámara al recibir daño.", "Removes the camera shake when you take damage.") \
	X(noCamDist,          PAGE_VISUALS,  MF_LIST,            "Sin distorsión de cámara", "No camera distortion", "Quita la distorsión de las náuseas y los portales.", "Removes nausea and portal distortion.") \
	X(noBoatRotation,     PAGE_VISUALS,  MF_LIST,            "Giro libre en bote", "No boat rotation limit", "Te deja mirar en cualquier dirección desde un bote.", "Look in any direction while in a boat.") \
	X(noCamSleep,         PAGE_VISUALS,  MF_LIST,            "Sin viñeta al dormir", "No sleep vignette", "Quita el oscurecimiento al acostarte.", "Removes the darkening when you lie in bed.") \
	X(placeCam,           PAGE_VISUALS,  MF_LIST,            "Fijar cámara", "Place camera", "En tercera persona, deja la cámara fija en un punto.", "In third person, keeps the camera fixed in place.") \
	X(antiInvis,          PAGE_VISUALS,  MF_LIST,            "Ver invisibles", "Anti invisibility", "Muestra a los jugadores con invisibilidad.", "Reveals players under the invisibility effect.") \
	X(derp,               PAGE_VISUALS,  MF_NOLAN | MF_LIST, "Derp", "Derp", "Tu cabeza gira sin parar para los demás jugadores.", "Your head spins constantly for other players.") \
	X(noBlur,             PAGE_VISUALS,  MF_LIST,            "Sin desenfoque", "No blur", "Quita el desenfoque detrás de los menús del juego.", "Removes the blur behind game menus.") \
	X(antiBlind,          PAGE_VISUALS,  MF_LIST,            "Anti ceguera", "Anti blindness", "Anula la ceguera y la oscuridad, y activa la niebla despejada.", "Cancels blindness and darkness, and turns on clear fog.") \
	X(showPaperdoll,      PAGE_VISUALS,  MF_NONE,            "Mostrar siempre el muñeco", "Always show paperdoll", "Deja visible el modelo del jugador en la esquina de la pantalla.", "Keeps the player model visible in the corner of the screen.") \
	X(noCaveVignette,     PAGE_VISUALS,  MF_NONE,            "Sin viñeta de cueva", "No cave vignette", "Quita el borde oscuro dentro de las cuevas.", "Removes the dark border inside caves.") \
	X(deathPosition,      PAGE_VISUALS,  MF_NONE,            "Posición de muerte", "Death position", "Marca en el mundo el lugar de tu última muerte.", "Marks the place of your last death in the world.") \
	X(esp,                PAGE_VISUALS,  MF_LIST,            "ESP", "ESP", "Dibuja información de los jugadores a través de las paredes.", "Draws player information through walls.") \
	X(espBox,             PAGE_VISUALS,  MF_NONE,            "Caja", "Box", "Dibuja una caja alrededor de cada jugador.", "Draws a box around each player.") \
	X(espLine,            PAGE_VISUALS,  MF_NONE,            "Líneas", "Tracers", "Traza una línea desde el origen elegido hasta cada jugador.", "Draws a line from the chosen origin to each player.") \
	X(espDistance,        PAGE_VISUALS,  MF_NONE,            "Distancia", "Distance", "Muestra a cuántos bloques está cada jugador.", "Shows how many blocks away each player is.") \
	X(espNametag,         PAGE_VISUALS,  MF_NONE,            "Nombre", "Nametag", "Muestra el nombre del jugador con sus colores.", "Shows the player's name with its colors.") \
	X(espHealth,          PAGE_VISUALS,  MF_NONE,            "Vida", "Health", "Muestra la vida en números junto a un corazón.", "Shows health as a number next to a heart.") \
	X(espPlatform,        PAGE_VISUALS,  MF_NONE,            "Plataforma", "Platform", "Muestra el dispositivo desde el que juega cada jugador.", "Shows the device each player is playing on.") \
	X(espHealthBar,       PAGE_VISUALS,  MF_NONE,            "Barra de vida", "Health bar", "Dibuja una barra de vida al costado de cada jugador.", "Draws a health bar beside each player.") \
	X(espHealthColor,     PAGE_VISUALS,  MF_NONE,            "Color por vida", "Health color", "Colorea la caja y las líneas según la vida restante.", "Colors the box and tracers by remaining health.") \
	X(espHealthGradient,  PAGE_VISUALS,  MF_NONE,            "Degradado de vida", "Health gradient", "Usa un degradado suave de rojo a verde en lugar de tres colores fijos.", "Uses a smooth red-to-green gradient instead of three fixed colors.") \
	X(espDistanceScale,   PAGE_VISUALS,  MF_NONE,            "Escalar por distancia", "Scale by distance", "Engrosa las líneas de los jugadores cercanos y afina las de los lejanos.", "Thicker lines for close players, thinner for distant ones.") \
	X(espPaletteColor,    PAGE_VISUALS,  MF_NONE,            "Usar la paleta compartida", "Use shared palette", "Pinta a los jugadores con la paleta en lugar de un color fijo.", "Colors players with the palette instead of a fixed color.") \
	X(tracerGradient,     PAGE_VISUALS,  MF_NONE,            "Líneas con degradado", "Gradient tracers", "La línea pasa del color secundario al color del jugador.", "The line blends from the secondary color to the player's color.") \
	X(damageIndicators,   PAGE_VISUALS,  MF_LIST,            "Números de daño", "Damage numbers", "Muestra el daño y la curación sobre los jugadores.", "Shows damage and healing above players.") \
	X(espPops,            PAGE_VISUALS,  MF_NONE,            "Tótems usados", "Totem pops", "Muestra junto al nombre cuántos tótems usó el jugador desde su última muerte.", "Shows next to the name how many totems the player used since their last death.") \
	X(pearlTracker,       PAGE_VISUALS,  MF_LIST,            "PearlTracker", "PearlTracker", "Dibuja el recorrido de las perlas de ender en el aire, como el PearlTracker de GatoClient.", "Draws the path of ender pearls in flight, like GatoClient's PearlTracker.") \
	X(pearlPredict,       PAGE_VISUALS,  MF_NONE,            "Predecir caída", "Predict landing", "Sigue la trayectoria de cada perla y marca dónde va a caer.", "Follows each pearl's trajectory and marks where it will land.") \
	X(pearlOwner,         PAGE_VISUALS,  MF_NONE,            "Mostrar quién la tiró", "Show thrower", "Escribe el nombre del jugador más cercano al punto de lanzamiento.", "Shows the name of the player closest to where it was thrown.") \
	X(logSpot,            PAGE_VISUALS,  MF_LIST,            "LogSpot", "LogSpot", "Marca con una caja el lugar donde un jugador cercano se desconectó.", "Marks with a box where a nearby player logged out.") \
	X(logSpotNotify,      PAGE_VISUALS,  MF_NONE,            "Avisar en el chat", "Notify in chat", "Escribe en tu chat quién se desconectó y dónde.", "Writes in your chat who logged out and where.") \
	X(waypoints,          PAGE_VISUALS,  MF_LIST,            "Waypoints", "Waypoints", "Muestra en el mundo los puntos que guardaste, con su nombre.", "Shows the points you saved in the world, with their names.") \
	X(waypointDistance,   PAGE_VISUALS,  MF_NONE,            "Mostrar distancia", "Show distance", "Agrega a cuántos bloques está cada punto.", "Adds how many blocks away each point is.") \
	X(chunkBorders,       PAGE_VISUALS,  MF_LIST,            "Bordes de chunk", "Chunk borders", "Dibuja los límites del chunk donde estás y las esquinas de los vecinos.", "Draws the edges of the chunk you're in and the corners of its neighbors.") \
	X(screenTint,         PAGE_VISUALS,  MF_LIST,            "Tinte de pantalla", "Screen tint", "Cubre la pantalla del juego con un color translúcido.", "Covers the game screen with a translucent color.") \
	X(holeEsp,            PAGE_VISUALS,  MF_LIST,            "HoleESP", "HoleESP", "Marca los hoyos de bedrock y obsidiana donde los cristales no te alcanzan, como el HoleESP de GatoClient.", "Marks the bedrock and obsidian holes where crystals can't reach you, like GatoClient's HoleESP.") \
	X(holeEspFill,        PAGE_VISUALS,  MF_NONE,            "Relleno degradado", "Gradient fill", "Rellena cada hoyo con un degradado que se desvanece hacia arriba.", "Fills each hole with a gradient that fades upward.") \
	X(holeEspOutline,     PAGE_VISUALS,  MF_NONE,            "Contorno", "Outline", "Dibuja el borde del suelo de cada hoyo.", "Draws the edge of each hole's floor.") \
	X(allEsp,             PAGE_VISUALS,  MF_LIST,            "AllESP", "AllESP", "Resalta los bloques y las entidades que elijas, a través de las paredes, como el AllESP de GatoClient.", "Highlights the blocks and entities you choose, through walls, like GatoClient's AllESP.") \
	X(allEspPlayers,      PAGE_VISUALS,  MF_NONE,            "Jugadores", "Players", "Caja en cada jugador.", "A box on every player.") \
	X(allEspMobs,         PAGE_VISUALS,  MF_NONE,            "Mobs", "Mobs", "Caja en cada animal o monstruo.", "A box on every animal or monster.") \
	X(allEspItems,        PAGE_VISUALS,  MF_NONE,            "Items tirados", "Dropped items", "Caja en los items que hay en el suelo.", "A box on items lying on the ground.") \
	X(allEspXp,           PAGE_VISUALS,  MF_NONE,            "Orbes de experiencia", "XP orbs", "Caja en cada orbe de experiencia.", "A box on every experience orb.") \
	X(allEspCrystals,     PAGE_VISUALS,  MF_NONE,            "Cristales del End", "End crystals", "Caja en cada cristal del End.", "A box on every end crystal.") \
	X(allEspTnt,          PAGE_VISUALS,  MF_NONE,            "TNT encendida", "Lit TNT", "Caja en la TNT a punto de explotar.", "A box on TNT about to explode.") \
	X(allEspBoats,        PAGE_VISUALS,  MF_NONE,            "Botes", "Boats", "Caja en cada bote.", "A box on every boat.") \
	X(allEspMinecarts,    PAGE_VISUALS,  MF_NONE,            "Vagonetas", "Minecarts", "Caja en cada vagoneta.", "A box on every minecart.") \
	X(noRender,           PAGE_VISUALS,  MF_LIST,            "NoRender", "NoRender", "Deja de dibujar lo que elijas para ganar FPS o ver mejor, como el NoRender de GatoClient. Solo cambia lo que ves tú.", "Stops drawing what you choose to gain FPS or see better, like GatoClient's NoRender. Only changes what you see.") \
	X(noRenderEntities,   PAGE_VISUALS,  MF_NONE,            "Entidades", "Entities", "Oculta jugadores, mobs, items y demás entidades.", "Hides players, mobs, items and other entities.") \
	X(noRenderBlockEntities, PAGE_VISUALS, MF_NONE,          "Bloques con entidad", "Block entities", "Oculta cofres, carteles, cabezas, estandartes y bloques parecidos.", "Hides chests, signs, heads, banners and similar blocks.") \
	X(noRenderParticles,  PAGE_VISUALS,  MF_NONE,            "Partículas", "Particles", "Oculta las partículas: explosiones, golpes, pociones y demás.", "Hides particles: explosions, hits, potions and the rest.") \
	X(noRenderWeather,    PAGE_VISUALS,  MF_NONE,            "Clima", "Weather", "Oculta la lluvia y la nieve.", "Hides rain and snow.") \
	X(watermark,          PAGE_HUD,      MF_NONE,            "Marca de agua", "Watermark", "Muestra el nombre del cliente y datos de la partida.", "Shows the client name and game stats.") \
	X(watermarkFps,       PAGE_HUD,      MF_NONE,            "Mostrar FPS", "Show FPS", "Agrega los FPS actuales a la marca de agua.", "Adds the current FPS to the watermark.") \
	X(watermarkTps,       PAGE_HUD,      MF_NONE,            "Mostrar TPS", "Show TPS", "Agrega los ticks por segundo del mundo.", "Adds the world's ticks per second.") \
	X(watermarkCoords,    PAGE_HUD,      MF_NONE,            "Mostrar coordenadas", "Show coordinates", "Agrega tu posición a la marca de agua.", "Adds your position to the watermark.") \
	X(watermarkVersion,   PAGE_HUD,      MF_NONE,            "Mostrar versión", "Show version", "Agrega la versión y el número de build de Savage.", "Adds Savage's version and build number.") \
	X(showPosition,       PAGE_HUD,      MF_NONE,            "Panel de posición", "Position panel", "Muestra tus coordenadas en un panel que puedes mover.", "Shows your coordinates in a panel you can move.") \
	X(hudCoordsDecimals,  PAGE_HUD,      MF_NONE,            "Coordenadas con decimales", "Coordinates with decimals", "Muestra dos decimales en lugar de números enteros.", "Shows two decimals instead of whole numbers.") \
	X(playerNear,         PAGE_HUD,      MF_NONE,            "Contador de jugadores", "Player counter", "Cuenta los jugadores y amigos que hay cerca.", "Counts nearby players and friends.") \
	X(hudFpsGraph,        PAGE_HUD,      MF_NONE,            "Gráfico de FPS", "FPS graph", "Dibuja los FPS de los últimos segundos.", "Plots FPS over the last few seconds.") \
	X(hudArrayList,       PAGE_HUD,      MF_NONE,            "Lista de módulos activos", "Active module list", "Muestra en pantalla los módulos encendidos.", "Shows the modules you have turned on.") \
	X(alShadow,           PAGE_HUD,      MF_NONE,            "Sombra del texto", "Text shadow", "Dibuja una sombra bajo los nombres de la lista.", "Draws a shadow under the names in the list.") \
	X(alSuffix,           PAGE_HUD,      MF_NONE,            "Mostrar el modo", "Show mode", "Agrega en gris el modo o el valor principal de cada módulo (por ejemplo los TPS del Timer).", "Adds each module's mode or main value in gray (for example the Timer TPS).") \
	X(alLowercase,        PAGE_HUD,      MF_NONE,            "Minúsculas", "Lowercase", "Escribe los nombres en minúsculas.", "Writes the names in lowercase.") \
	X(alAnimate,          PAGE_HUD,      MF_NONE,            "Animación", "Animation", "Los módulos entran y salen de la lista deslizándose.", "Modules slide in and out of the list.") \
	X(alHideVisuals,      PAGE_HUD,      MF_NONE,            "Ocultar visuales", "Hide visuals", "No muestra en la lista los módulos de la página Visuales.", "Doesn't list the modules from the Visuals page.") \
	X(targetHud,          PAGE_HUD,      MF_NONE,            "TargetHUD", "TargetHUD", "Tarjeta con la vida, la distancia y los tótems del jugador que atacas o del más cercano.", "Card with the health, distance and totems of the player you attack or the nearest one.") \
	X(targetHudCompare,   PAGE_HUD,      MF_NONE,            "Comparar vida", "Compare health", "Indica si vas ganando según tu vida y la del objetivo.", "Shows whether you're winning based on your health and the target's.") \
	X(targetHudFollow,    PAGE_HUD,      MF_NONE,            "Sobre el objetivo", "Above the target", "La tarjeta sigue al jugador y se dibuja encima de su cabeza. Si no está en pantalla, vuelve a su lugar del HUD.", "The card follows the player and is drawn above their head. When they're off screen it goes back to its HUD spot.") \
	X(targetHudTotems,    PAGE_HUD,      MF_NONE,            "Tótems del objetivo", "Target totems", "Indica si tiene un tótem en la segunda mano y cuántos usó.", "Shows whether they hold a totem in their offhand and how many they used.") \
	X(itemCounter,        PAGE_HUD,      MF_NONE,            "Contador de items", "Item counter", "Muestra cuántos tótems, manzanas doradas, cristales, perlas, botellas de experiencia y pociones arrojadizas de curación (pots) llevas.", "Shows how many totems, golden apples, crystals, pearls, experience bottles and splash healing potions (pots) you carry.") \
	X(itemCounterVertical, PAGE_HUD,     MF_NONE,            "En columna", "Vertical", "Pone los items uno debajo del otro.", "Stacks the items one below the other.") \
	X(itemCounterHideZero, PAGE_HUD,     MF_NONE,            "Ocultar los que no tienes", "Hide empty", "No muestra los items de los que no llevas ninguno.", "Hides the items you carry none of.") \
	X(hudInfo,            PAGE_HUD,      MF_NONE,            "Panel de información", "Info panel", "Muestra hacia dónde miras y tu velocidad.", "Shows where you're facing and your speed.") \
	X(hudInfoDirection,   PAGE_HUD,      MF_NONE,            "Dirección", "Direction", "Agrega el punto cardinal y el ángulo.", "Adds the cardinal direction and the angle.") \
	X(hudInfoBps,         PAGE_HUD,      MF_NONE,            "Velocidad", "Speed", "Agrega los bloques por segundo.", "Adds blocks per second.") \
	X(sessionHud,         PAGE_HUD,      MF_NONE,            "Sesión", "Session", "Cuenta el tiempo, las kills, las muertes, los tótems que hiciste usar y la distancia desde que entraste al mundo.", "Counts time, kills, deaths, totems you popped and distance since you joined the world.") \
	X(customText,         PAGE_HUD,      MF_NONE,            "Texto propio", "Custom text", "Muestra un texto tuyo con el color de la paleta.", "Shows your own text with the palette color.") \
	X(hudImage,           PAGE_HUD,      MF_NONE,            "Imagen en el HUD", "HUD image", "Muestra una imagen tuya (hud.png en la carpeta de Savage) en la pantalla.", "Shows your own image (hud.png in the Savage folder) on screen.") \
	X(effectsHud,         PAGE_HUD,      MF_NONE,            "Efectos", "Effects", "Muestra tus efectos de poción con su nivel y el tiempo que les queda.", "Shows your potion effects with their level and time left.") \
	X(effectsHudIcons,    PAGE_HUD,      MF_NONE,            "Íconos", "Icons", "Dibuja el ícono de cada efecto.", "Draws each effect's icon.") \
	X(effectsHudColors,   PAGE_HUD,      MF_NONE,            "Colores del efecto", "Effect colors", "Pinta cada nombre con el color de su efecto.", "Colors each name with its effect's color.") \
	X(effectsHudVertical, PAGE_HUD,      MF_NONE,            "En columna", "Vertical", "Pone los efectos uno debajo del otro en vez de en fila.", "Stacks the effects in a column instead of a row.") \
	X(effectsHudBlink,    PAGE_HUD,      MF_NONE,            "Parpadear al terminar", "Blink when ending", "Los efectos con menos de 10 segundos parpadean.", "Effects with less than 10 seconds left blink.") \
	X(armorHud,           PAGE_HUD,      MF_NONE,            "Armadura", "Armor", "Muestra tu armadura con lo que le queda de durabilidad.", "Shows your armor with its remaining durability.") \
	X(armorHudVertical,   PAGE_HUD,      MF_NONE,            "En columna", "Vertical", "Pone las piezas una debajo de la otra.", "Stacks the pieces in a column.") \
	X(armorHudDurability, PAGE_HUD,      MF_NONE,            "Durabilidad", "Durability", "Muestra el porcentaje y una barra de durabilidad.", "Shows the durability percentage and a bar.") \
	X(armorHudHands,      PAGE_HUD,      MF_NONE,            "Manos", "Hands", "Agrega el item de la mano y el de la segunda mano.", "Adds the held item and the offhand item.") \
	X(uiAnimations,       PAGE_APPEARANCE, MF_NONE,          "Animaciones", "Animations", "Activa las transiciones del menú, el fondo animado y el degradado.", "Enables menu transitions, the animated background and the gradient.") \
	X(uiTooltips,         PAGE_APPEARANCE, MF_NONE,          "Descripciones emergentes", "Tooltips", "Muestra qué hace cada ajuste al dejar el cursor o el dedo encima.", "Shows what each setting does when you hover or hold over it.") \
	X(uiBgImage,          PAGE_APPEARANCE, MF_NONE,          "Imagen de fondo", "Background image", "Usa tu propia imagen como fondo del menú.", "Uses your own image as the menu background.") \
	X(uiBgVideo,          PAGE_APPEARANCE, MF_NONE,          "Video de fondo", "Background video", "Reproduce tu propio video detrás del menú. Se pausa cuando cierras el menú.", "Plays your own video behind the menu. It pauses when you close the menu.") \
	X(notifEnabled,       PAGE_APPEARANCE, MF_NONE,          "Notificaciones", "Notifications", "Muestra avisos al usar keybinds, guardar o restablecer.", "Shows alerts for keybinds, saving and resets.") \
	X(telemetry,          PAGE_APPEARANCE, MF_NONE,          "Informes de crash y rendimiento", "Crash and performance reports", "Manda al desarrollador los crashes y cómo rinde el cliente (FPS, tiempos, RAM, dispositivo y módulos activos). Nada de tu cuenta ni del servidor.", "Sends crashes and client performance (FPS, timings, RAM, device and active modules) to the developer. Nothing about your account or server.") \
	X(uiHudShadow,        PAGE_APPEARANCE, MF_NONE,          "Sombra en el HUD", "HUD shadow", "Dibuja una sombra suave bajo los paneles del HUD.", "Draws a soft shadow under the HUD panels.") \
	X(screenButtonsLocked, PAGE_KEYBINDS, MF_NONE,           "Bloquear botones", "Lock buttons", "Los botones en pantalla dejan de moverse al arrastrarlos.", "On-screen buttons stop moving when dragged.") \
	X(iris,               PAGE_OTHER,    MF_LIST,            "Iris", "Iris", "Port de Iris de Gato Client: ventanas de encantadora y afiladora, transacciones y medicion del inventario.", "Gato Client Iris port: enchanting table and grindstone windows, transactions and inventory measurement.") \
	X(unlockMarket,       PAGE_OTHER,    MF_NONE,            "Desbloquear el Marketplace", "Unlock Marketplace items", "Habilita los objetos del Marketplace en el juego.", "Enables Marketplace items in the game.") \
	X(fastDrop,           PAGE_OTHER,    MF_LIST,            "Soltar objetos rápido", "Fast item drop", "Suelta pilas de objetos sin esperar.", "Drops item stacks without waiting.") \
	X(noEmoteCooldown,    PAGE_OTHER,    MF_LIST,            "Gestos sin espera", "No emote cooldown", "Quita la espera entre gestos.", "Removes the cooldown between emotes.") \
	X(welcomer,           PAGE_OTHER,    MF_LIST,            "Welcomer", "Welcomer", "Saluda a los jugadores que entran al servidor y se despide de los que salen, en tu chat o en el del servidor.", "Greets players who join the server and says goodbye to those who leave, in your chat or the server's.") \
	X(welcomerLeave,      PAGE_OTHER,    MF_NONE,            "Despedir al salir", "Say goodbye", "También escribe cuando alguien sale.", "Also writes when someone leaves.") \
	X(welcomerPublic,     PAGE_OTHER,    MF_NONE,            "En el chat del servidor", "In server chat", "Manda el saludo al chat del servidor (todos lo ven). Apagado, solo lo ves tú.", "Sends the greeting to the server chat (everyone sees it). Off, only you see it.") \
	X(welcomerRandom,     PAGE_OTHER,    MF_NONE,            "Mensaje al azar", "Random message", "Elige uno de la lista al azar en vez de ir en orden.", "Picks a random message from the list instead of going in order.") \
	X(welcomerFriendsOnly, PAGE_OTHER,   MF_NONE,            "Solo amigos", "Friends only", "Solo saluda a los jugadores de tu lista de amigos.", "Only greets players on your friend list.") \
	X(chatModule,         PAGE_OTHER,    MF_LIST,            "Chat", "Chat", "Cambia los mensajes que mandas al chat, como el módulo Chat de GatoClient. No toca los comandos.", "Changes the chat messages you send, like GatoClient's Chat module. Commands are left alone.") \
	X(chatGreenText,      PAGE_OTHER,    MF_NONE,            "Texto verde", "Green text", "Agrega \"> \" al principio del mensaje.", "Adds \"> \" at the start of the message.") \
	X(chatFancy,          PAGE_OTHER,    MF_NONE,            "Letras pequeñas", "Small caps", "Escribe el mensaje con letras versalitas (ᴀʙᴄ) y números pequeños.", "Writes the message in small caps (ᴀʙᴄ) and small digits.") \
	X(chatClientSuffix,   PAGE_OTHER,    MF_NONE,            "Nombre del cliente al final", "Client name suffix", "Agrega \" | Savage\" (o tu nombre) al final del mensaje.", "Adds \" | Savage\" (or your own name) at the end of the message.") \
	X(chatPrefixTag,      PAGE_OTHER,    MF_NONE,            "Etiqueta antes", "Tag before", "Agrega letras al azar antes del mensaje.", "Adds random characters before the message.") \
	X(chatPrefixUpper,    PAGE_OTHER,    MF_NONE,            "Mayúsculas (antes)", "Uppercase (before)", "La etiqueta de antes usa mayúsculas.", "The tag before uses uppercase letters.") \
	X(chatPrefixLower,    PAGE_OTHER,    MF_NONE,            "Minúsculas (antes)", "Lowercase (before)", "La etiqueta de antes usa minúsculas.", "The tag before uses lowercase letters.") \
	X(chatPrefixNums,     PAGE_OTHER,    MF_NONE,            "Números (antes)", "Numbers (before)", "La etiqueta de antes usa números.", "The tag before uses numbers.") \
	X(chatSuffixTag,      PAGE_OTHER,    MF_NONE,            "Etiqueta después", "Tag after", "Agrega letras al azar después del mensaje.", "Adds random characters after the message.") \
	X(chatSuffixUpper,    PAGE_OTHER,    MF_NONE,            "Mayúsculas (después)", "Uppercase (after)", "La etiqueta de después usa mayúsculas.", "The tag after uses uppercase letters.") \
	X(chatSuffixLower,    PAGE_OTHER,    MF_NONE,            "Minúsculas (después)", "Lowercase (after)", "La etiqueta de después usa minúsculas.", "The tag after uses lowercase letters.") \
	X(chatSuffixNums,     PAGE_OTHER,    MF_NONE,            "Números (después)", "Numbers (after)", "La etiqueta de después usa números.", "The tag after uses numbers.") \
	X(autoCrystal,        PAGE_COMBAT,   MF_LIST,            "AutoCrystal", "AutoCrystal", "Coloca cristales sobre los bloques que más daño harán y rompe los cercanos, como el AutoCrystal de GatoClient.", "Places crystals on the blocks that would deal the most damage and breaks nearby ones, like GatoClient's AutoCrystal.") \
	X(autoCrystalX,       PAGE_COMBAT,   MF_LIST,            "AutoCrystalX", "AutoCrystalX", "La versión dinámica del cristal: estima el movimiento del objetivo, puede armar terreno de obsidiana y ajusta cada golpe.", "The dynamic version: estimates target movement, can build obsidian terrain and tunes every hit.") \
	X(crystalPlacer,      PAGE_COMBAT,   MF_LIST,            "CrystalPlacer", "CrystalPlacer", "Con obsidiana en la mano, tocar un bloque de obsidiana le pone un cristal encima al instante (cambia al cristal y vuelve).", "Holding obsidian, tapping an obsidian block instantly places a crystal on it (switches to the crystal and back).") \
	X(crystalHelper,      PAGE_COMBAT,   MF_LIST,            "CrystalHelper", "CrystalHelper", "Rompe el cristal más cercano dentro del alcance apenas aparece.", "Breaks the closest crystal in range as soon as it appears.") \
	X(selfTrap,           PAGE_COMBAT,   MF_LIST,            "SelfTrap", "SelfTrap", "Te encierra con obsidiana: Normal arma paredes, piso y techo (estirándose si hay alguien al lado); Minimal solo una pared y el techo.", "Traps you with obsidian: Normal builds walls, floor and roof (stretching if someone is next to you); Minimal just one wall and the roof.") \
	X(surround,           PAGE_COMBAT,   MF_LIST,            "FeetTrap", "FeetTrap", "Rodea tus pies con obsidiana de a tandas, rompe los cristales que tapan un hueco y se estira si alguien ocupa un costado.", "Surrounds your feet with obsidian in batches, breaks crystals blocking a gap and stretches if someone takes a side.") \
	X(packetMine,         PAGE_BUILDING, MF_LIST,            "PacketMine", "PacketMine", "Termina de minar el bloque aunque sueltes el dedo: lleva su propio progreso con la mejor herramienta y manda el golpe final. Como el PacketMine de GatoClient.", "Finishes mining the block even if you let go: it tracks its own progress with the best tool and sends the final break. Like GatoClient's PacketMine.") \
	X(autoTrap,           PAGE_COMBAT,   MF_LIST,            "AutoTrap", "AutoTrap", "Encierra a los otros jugadores con obsidiana (o netherite): paredes, tapa y piso opcional. Como el SelfTrap pero con el rival, igual que el AutoTrap de GatoClient.", "Traps other players with obsidian (or netherite): walls, lid and an optional floor. Like SelfTrap but on the target, as GatoClient's AutoTrap.") \
	X(autoAnchor,         PAGE_COMBAT,   MF_LIST,            "AnchorAura", "AnchorAura", "Coloca, carga y detona respawn anchors junto al rival. Motor Calculado: la celda segura con más daño (no explota en el Nether). Motor Directo: celdas fijas junto a la cabeza y todo por paquetes en el mismo tick.", "Places, charges and detonates respawn anchors next to the target. Calculated engine: the safe cell with the most damage (doesn't explode in the Nether). Direct engine: fixed cells next to the head and everything as packets in the same tick.") \
	X(autoBed,            PAGE_COMBAT,   MF_LIST,            "BedAura", "BedAura", "Coloca y explota camas junto al rival (Nether y End), con extrapolación, modo seguro y terreno opcional.", "Places and blows up beds next to the target (Nether and End), with extrapolation, a safety mode and optional terrain.") \
	X(autoCity,           PAGE_COMBAT,   MF_LIST,            "AutoCity", "AutoCity", "Mina el surround del rival con PacketMine: el costado más cercano de sus pies (o el bloque de los pies con Burrow).", "Mines the target's surround with PacketMine: the closest side of their feet (or the feet block with Burrow).") \
	X(autoMapart, PAGE_BUILDING, MF_LIST, "AutoMapart", "AutoMapart", "Convierte imagenes a mapas y construye con materiales de cofres.", "Convert images to map art and build using chest materials.") \
	X(platform,           PAGE_BUILDING, MF_LIST,            "Plataforma", "Platform", "Pone el bloque que tienes en la mano debajo de ti y alrededor, como el Platform de GatoClient.", "Places the block in your hand under you and around you, like GatoClient's Platform.") \
	X(antiCrystal,        PAGE_COMBAT,   MF_LIST,            "AntiCrystal", "AntiCrystal", "Baja tu Y en el paquete de movimiento (Reduce) para meter la mitad de abajo en el bloque y que los cristales peguen menos.", "Lowers your Y in the movement packet (Reduce) to sink your bottom half into the block so crystals hit less.") \
	X(crystalChams,       PAGE_VISUALS,  MF_LIST,            "CrystalChams", "CrystalChams", "Cristales rellenos con la profundidad del mundo, con giro, balanceo y colores propios.", "Solid crystals rendered with world depth, with rotation, bobbing and your own colors.") \
	X(chatFakeName,       PAGE_OTHER,    MF_NONE,            "Nombre falso", "Fake name", "Manda tus mensajes con otro nombre de autor. El servidor puede ignorarlo.", "Sends your messages with another author name. The server may ignore it.") \
	X(charms,             PAGE_VISUALS,  MF_LIST,            "Charms", "Charms", "Efectos de pelea: un fantasma cuando alguien usa un tótem, un efecto cuando muere y partículas al golpear.", "Combat effects: a ghost when someone pops a totem, an effect when they die and particles when you hit.") \
	X(plus999Aura,        PAGE_COMBAT,   MF_LIST,            "AuraV2", "AuraV2", "El Killaura +999 de GatoClient: 12 modos de rotación (5 con predicción propia), cambio de arma y tridente con lluvia o agua.", "GatoClient's +999 Killaura: 12 rotation modes (5 with their own prediction), weapon switch and trident in rain or water.") \
	X(autoHotbar,         PAGE_COMBAT,   MF_LIST,            "AutoHotbar", "AutoHotbar", "Pone solos en la hotbar los items que elijas, cada uno en su slot, trayéndolos del inventario. Como el AutoHotbar de GatoClient.", "Puts the items you choose in the hotbar by itself, each in its slot, pulling them from the inventory. Like GatoClient's AutoHotbar.") \
	X(nametags,           PAGE_VISUALS,  MF_LIST,            "Nametags", "Nametags", "Nombres en un recuadro con los tótems usados, los amigos en degradado y la armadura arriba, como los NoveraNametags de GatoClient.", "Names in a box with the totems used, friends in a gradient and their armor above, like GatoClient's NoveraNametags.") \
	X(viewModel,          PAGE_VISUALS,  MF_LIST,            "ViewModel", "ViewModel", "Mueve, gira y cambia el tamaño del item o la mano que ves en pantalla, por separado para cada mano. Como el ViewModel de GatoClient.", "Moves, rotates and resizes the item or hand you see on screen, separately for each hand. Like GatoClient's ViewModel.") \
	X(swingSpeed,         PAGE_VISUALS,  MF_LIST,            "SwingSpeed", "SwingSpeed", "Cambia la velocidad de la animación de la mano al pegar o picar. Solo la ves tú.", "Changes how fast your hand animates when hitting or mining. Only you see it.") \
	X(shulkerPreview,     PAGE_VISUALS,  MF_LIST,            "ShulkerPreview", "ShulkerPreview", "Al seleccionar una shulker en el inventario muestra sus 27 slots con el color de la caja, como el ShulkerPreview de GatoClient.", "When you select a shulker in the inventory it shows its 27 slots in the box's color, like GatoClient's ShulkerPreview.") \
	X(chatCustomBefore,   PAGE_OTHER,    MF_NONE,            "Frase antes", "Phrase before", "Pone una frase o símbolo tuyo antes de cada mensaje.", "Puts your own phrase or symbol before every message.") \
	X(chatCustomAfter,    PAGE_OTHER,    MF_NONE,            "Frase después", "Phrase after", "Pone una frase o símbolo tuyo después de cada mensaje.", "Puts your own phrase or symbol after every message.") \
	X(autoHoleFill,       PAGE_COMBAT,   MF_LIST,            "AutoHoleFill", "AutoHoleFill", "Tapa con obsidiana los hoyos seguros cerca tuyo; con Smart solo los que tiene a mano el rival.", "Fills nearby safe holes with obsidian; with Smart only the ones the target can reach.") \
	X(autoAnvil,          PAGE_COMBAT,   MF_LIST,            "AutoAnvil", "AutoAnvil", "Propio: deja caer un yunque en tu propio hoyo, unos bloques sobre tus pies. Rival: le tira yunques sobre la cabeza al rival más cercano.", "Self: drops an anvil into your own hole, a few blocks above your feet. Target: drops anvils on the closest target's head.") \
	X(autoSand,           PAGE_COMBAT,   MF_LIST,            "AutoSand", "AutoSand", "Pone arena sobre la cabeza del rival más cercano (o a los costados de la cabeza); con Soporte completa un pilar de obsidiana.", "Places sand on the closest target's head (or next to it); Support completes an obsidian pillar.") \
	X(autoObsidian,       PAGE_BUILDING, MF_LIST,            "AutoObsidian", "AutoObsidian", "Arma una plataforma de obsidiana bajo el rival más cercano (o bajo vos).", "Builds an obsidian platform under the closest target (or under you).") \
	X(basePlace,          PAGE_BUILDING, MF_LIST,            "BasePlace", "BasePlace", "Aplana bajo el rival con obsidiana o el bloque de la mano; con Soporte agrega vigas.", "Flattens under the target with obsidian or your held block; Support adds beams.") \
	X(kaPlus,             PAGE_COMBAT,   MF_LIST,            "KillAura+", "KillAura+", "KillAura de la suite cpvp: espada, espada silenciosa o la mejor arma en cada golpe, rotación al pegar o siempre, y coordinado con CrystalAura.", "The cpvp suite KillAura: sword, silent sword or the best weapon per hit, rotation on hit or always, coordinated with CrystalAura.") \
	X(crystalAura,        PAGE_COMBAT,   MF_LIST,            "CrystalAura", "CrystalAura", "Coloca y rompe cristales por anillos alrededor del rival, con terreno de obsidiana, ID Predict y coordinado con KillAura+.", "Places and breaks crystals in rings around the target, with obsidian terrain, ID Predict and coordination with KillAura+.") \
	X(pistonAura,         PAGE_COMBAT,   MF_LIST,            "PistonAuraBlock", "PistonAuraBlock", "Empuja al rival con un pistón activado: bloque de netherite junto a él, pistón detrás y redstone.", "Pushes the target with a powered piston: a netherite block next to them, the piston behind and redstone.") \
	X(pistonCrystal,      PAGE_COMBAT,   MF_LIST,            "PistonCrystal", "PistonCrystal", "Pone un cristal sobre el surround del rival y lo mete en su celda con un pistón; después lo rompe.", "Places a crystal on the target's surround and pushes it into their cell with a piston, then breaks it.") \
	X(criticals,          PAGE_COMBAT,   MF_NOLAN | MF_LIST, "Criticals", "Criticals", "Packet Fall: retiene el golpe dos paquetes y falsea un salto para que pegue crítico.", "Packet Fall: holds the hit for two packets and fakes a jump so it lands as a critical.") \
	X(fastUse,            PAGE_COMBAT,   MF_LIST,            "FastUse", "FastUse", "Usa los items muy rápido mientras los mantienes (por ejemplo botellas de experiencia).", "Uses items very quickly while you hold them (for example experience bottles).") \
	X(autoBowRelease,     PAGE_COMBAT,   MF_LIST,            "AutoBowRelease", "AutoBowRelease", "Mientras mantienes el arco lo suelta cada Delay ticks y lo vuelve a tensar: flechas seguidas.", "While you hold the bow it releases it every Delay ticks and draws it again: arrow spam.") \
	X(switcher,           PAGE_COMBAT,   MF_LIST,            "Switcher", "Switcher", "Recorre los slots de la hotbar al pegar, o solo cada pocos ticks.", "Cycles through hotbar slots when you hit, or on its own every few ticks.") \
	X(eatFix,             PAGE_COMBAT,   MF_LIST,            "EatFix", "EatFix", "Si comiendo una manzana dorada deja de sonar el mordisco, vuelve a empezar a comer.", "If the eating sound stops while eating a golden apple, it restarts eating.") \
	X(mvPhase,            PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Phase", "Phase", "Aplasta tu caja de colisión para atravesar paredes.", "Flattens your collision box so you can pass through walls.") \
	X(mvClip,             PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Clip", "Clip", "Angosta tu caja de colisión para meterte en las paredes; sobre una cama también la aplasta.", "Narrows your collision box to sink into walls; on a bed it also flattens it.") \
	X(mvReverseStep,      PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "ReverseStep", "ReverseStep", "Bajas los bordes más rápido cuando hay un piso cerca.", "Descend nearby ledges faster when a landing is close.") \
	X(mvSpeed,            PAGE_MOVEMENT, MF_NOLAN | MF_LIST, "Speed", "Speed", "Velocidad con seis modos: Motion, Timer, LowHop, IGNStrict, IGN y TickShift.", "Speed with six modes: Motion, Timer, LowHop, IGNStrict, IGN and TickShift.") \
	X(counterRotation,    PAGE_COMBAT,   MF_LIST,            "CounterRotation", "CounterRotation", "Lee hacia dónde se mueve el rival más cercano y gira tu cámara en contra de ese movimiento, como el CounterRotation de GatoClient.", "Reads where the closest rival is moving and turns your camera against that movement, like GatoClient's CounterRotation.") \
	X(autoArmor,          PAGE_COMBAT,   MF_LIST,            "AutoArmor", "AutoArmor", "Se pone la mejor armadura del inventario, una pieza por vez; con CPE alterna elytra y pechera mientras vuelas con BypassFly.", "Equips the best armor from your inventory one piece at a time; with CPE it swaps elytra and chestplate while flying with BypassFly.") \
	X(ambience,           PAGE_VISUALS,  MF_LIST,            "Ambiente", "Ambience", "Cambia la hora, los colores del cielo, las nubes y la niebla, y tiñe la luz del mundo, como el Ambience de GatoClient.", "Changes the time, the sky, cloud and fog colors, and tints the world light, like GatoClient's Ambience.") \
	X(skybox,             PAGE_VISUALS,  MF_LIST,            "Skybox", "Skybox", "Reemplaza el cielo por uno generado (atardecer, noche, aurora, galaxia, pastel, tema) o por una imagen de Savage/skybox.", "Replaces the sky with a generated one (sunset, night, aurora, galaxy, pastel, theme) or with an image from Savage/skybox.") \
	X(glintColor,         PAGE_VISUALS,  MF_LIST,            "Color del brillo", "Glint color", "El brillo de los encantamientos (armadura, armas e items) con el color de la paleta, en arcoíris o con un color fijo.", "The enchantment glint (armor, weapons and items) in the palette color, in rainbow or in a fixed color.") \
	X(targetRing,         PAGE_VISUALS,  MF_LIST,            "Anillo de objetivo", "Target ring", "Un anillo animado alrededor del jugador con el que peleas: halo, órbita de luces o círculo en el piso.", "An animated ring around the player you're fighting: a halo, orbiting lights or a circle on the floor.") \
	X(groundRings,        PAGE_VISUALS,  MF_LIST,            "Anillos en el suelo", "Ground rings", "Anillos que se abren en el suelo al saltar, al caer y al golpear.", "Rings that spread on the ground when you jump, land and hit.") \
	X(offscreenArrows,    PAGE_VISUALS,  MF_LIST,            "Flechas", "Offscreen arrows", "Flechas alrededor de la mira que apuntan a los jugadores que no estás viendo.", "Arrows around the crosshair that point to the players you can't see.") \
	X(shaders,            PAGE_VISUALS,  MF_LIST,            "Shaders", "Shaders", "Efectos en los modelos de jugadores y cristales, como el Shaders de Miu: contorno, relleno, imagen o humo azul, con pulso, barrido de luz y brillo exterior.", "Effects on player and crystal models, like Miu's Shaders: outline, fill, image or blue smoke, with pulse, light sweep and outer glow.")

enum ModId {
#define GATYO_MOD_ENUM(var, page, flags, es, en, des, den) MOD_##var,
	GATYO_MODULES(GATYO_MOD_ENUM)
#undef GATYO_MOD_ENUM
	MOD_COUNT
};

struct ModuleInfo {
	const char* key;
	bool* value;
	int page;
	int flags;
	const char* name[2];
	const char* desc[2];
};

static const ModuleInfo kModules[MOD_COUNT] = {
#define GATYO_MOD_INFO(var, page, flags, es, en, des, den) {#var, &var, page, flags, {es, en}, {des, den}},
	GATYO_MODULES(GATYO_MOD_INFO)
#undef GATYO_MOD_INFO
};

inline const char* ModName(int id) { return kModules[id].name[uiLang == 1 ? 1 : 0]; }
inline const char* ModDesc(int id) { return kModules[id].desc[uiLang == 1 ? 1 : 0]; }

int FindModuleByKey(const std::string& key) {
	for (int i = 0; i < MOD_COUNT; i++) {
		if (key == kModules[i].key) return i;
	}
	return -1;
}

// Nombres de las paginas, en el orden de GatyoPage.
static const StrId kPageNames[PAGE_COUNT] = {
	S_PageMovement, S_PageCombat, S_PageBuilding, S_PagePlayers, S_PageVisuals, S_PageHud,
	S_PageAppearance, S_PageKeybinds, S_PageOther, S_PageConfig, S_PageInfo,
};

// Opciones de cada keybind, en el orden historico de los indices guardados en
// la config (0 apagado, 1 panico, 2.. modulos). No reordenar.
static const int kHotkeyModules[] = {
	-1, -1, MOD_alwaysSprinting, MOD_noSlowDown, MOD_fastFall, MOD_offDrown, MOD_step,
	MOD_ladderFly, MOD_noclip, MOD_offWaterTrigger, MOD_offSlowdownTrigger, MOD_forceCreativeFly,
	MOD_killAura, MOD_hitBox, MOD_swing, MOD_rotations, MOD_targetLock, MOD_mobAura, MOD_killItems,
	MOD_antiFireball, MOD_fastBridge, MOD_enableFov, MOD_placeCam, MOD_xrayCam, MOD_xrayCaves,
	MOD_look360, MOD_damageFly, MOD_strafe, MOD_autoClicker, MOD_xrayDefault,
};
static const int kHotkeyCount = IM_ARRAYSIZE(kHotkeyModules);

const char* HotkeyName(int index) {
	if (index == 0) return T(S_Off);
	if (index == 1) return T(S_Panic);
	return ModName(kHotkeyModules[index]);
}
