#include "config_validation_gatyo.h"
#include "iris_core.h"
bool iris = false;
GatyoIris::Settings irisSettings;
std::string irisNbtText; // Android clipboard snapshot / editable JSON, with g_textMutex
bool irisManualNbt = false;
json cfg;
bool fullBright, fogEnable, fastDrop, noHurtCam, noCamDist, noBoatRotation,
noCamSleep, placeCam, unlockMarket, noSlowDown, fastFall,
offWaterTrigger, offSlowdownTrigger, noclip, xrayCam, look360,
clickAutoMine, fastBridge, blockReach, offDrown, creativeFly, hitBox, enableFov, killAura,
alwaysSprinting, killItems, mobAura, ladderFly, antiFireball, showPosition, deathPosition,
antiInvis, playerNear, derp, targetLock, step, antiBlind, noEmoteCooldown, noBlur, showPaperdoll,
useGeyserCooldown, emulateNativeAttack, addLevelMe,
removeLevelMe, damageFly, strafe, noJumpDelay, autoClicker, xrayDefault,
forceCreativeFly, antiKnockback, noChickens, noCods, noCows, noGoats,
noPigs, noPiglins, noPufferfishes, noRabbits, noSalmons, noSheeps,
noZombievillagers, noCaveVignette, esp, espNametag, espBox, espLine,
espDistance, espHealth, espPlatform, espHealthColor;
bool espHealthBar = true;
bool watermark = true;
bool watermarkFps = true;
bool watermarkTps = true;
bool watermarkCoords = true;
bool damageIndicators = true;
int espLineMode = 0;
bool noAllays = true;
bool noArmadillos = true;
bool noAxolotls = true;
bool noBats = true;
bool noBees = true;
bool noCamels = true;
bool noCats = true;
bool noHorses = true;
bool noVillagers = true;
bool noSnowMan = true;
bool noIronGolem = true;
bool noDonkeys = true;
bool noCopperGolems = true;
bool noDolphins = true;
bool noFoxes = true;
bool noFrogs = true;
bool noGlowSquids = true;
bool noHappyGhasts = true;
bool noLlamas = true;
bool noOcelots = true;
bool noPandas = true;
bool noParrots = true;
bool noSniffers = true;
bool noSquids = true;
bool noStriders = true;
bool noTadpoles = true;
bool noTropicalfishes = true;
bool noTurtles = true;
bool noWanderingtraders = true;
bool noWolfs = true;
bool noZombiepiglins = true;
float fov = 0;
int fogState = 0;
int speedValue = 1;
int waterSpeedValue = 1;
int lavaSpeedValue = 1;
float jumpValue = 1;
float gravityValue = -0.08;

// Fly y BypassFly (portados de GatoClient). Velocidades en bloques por tick.
bool gatoFly = false, bypassFly = false, flyDynamic = false, flyAntiKick = true;
float flyHSpeed = 1.0f, flyVSpeed = 0.5f, flyGlide = 0.0f, flyHDynamic = 1.0f, flyVDynamic = 1.0f;
float flyKickInterval = 1.2f, flyKickAmount = 0.06f;
float bfInitialH = 2.42f, bfInitialV = 1.62f, bfInitBypH = 1.1585f, bfInitBypV = 1.086f;
float bfFinalH = 2.18f, bfFinalV = 1.42f, bfFinalBypH = 1.09f, bfFinalBypV = 1.05f;
float bfGlide = -0.1266f, bfReleaseDelay = 0.09f, bfDescentSpeed = 4.2997f, bfDescentHorizontal = 1.43f, bfOnlyShift = 3.0f;

// GatoAuraX y FOV sin limite (portados de GatoClient)
bool gatoAuraX = false, gaxHurttime = false, gaxAttackMobs = false, gaxRandomizeHit = false;
bool gaxTargetVisualize = false, gaxNoSwing = false, gaxMoveCamera = true;
int gaxTargetMode = 0;        // 0 uno, 1 varios
int gaxInterval = 0;          // ticks entre ataques
int gaxMultiplier = 1;        // golpes por objetivo
int gaxRotationMode = 0;      // GaxRotation
int gaxHitChance = 100;
float gaxRange = 2.0f, gaxVertOffset = 0.3f, gaxEclipseLead = 1.0f;
float gaxTvColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
int gaxSwitchMode = 0;        // 0 nada, 1 completo, 2 silencioso
bool gaxAutoTrident = false, gaxRainMode = false;
// rots rapidas de Abysm en GatoAuraX
float gaxFastTurbo = 1.0f, gaxFastLockDeg = 4.0f;  // Lynx Smooth, FrontsX y Astral
float gaxAbysmMaxSpeed = 60.0f, gaxAbysmHumanize = 0.0f;
bool gaxAstralWobble = false;
// La Mente de GatoAuraX (cfgVersion 29)
float gaxMindExplore = 10.0f;  // % de decisiones al azar para seguir probando
bool gaxMindLearn = true, gaxMindTiming = true, gaxMindTargeting = true, gaxMindEdgeSafe = true;
int gaxMindMove = 1;           // 0 apagado, 1 asistido (con el joystick), 2 total

// +999 Aura (Plus999Aura de GatoClient)
bool plus999Aura = false, p9Hurttime = false, p9TargetVisualize = false, p9NoSwing = false;
bool p9AutoTrident = false, p9RainMode = false, p9MoveCamera = true;
int p9TargetMode = 0, p9Interval = 0, p9Multiplier = 1, p9RotationMode = 0, p9SwitchMode = 0;
float p9Range = 2.0f, p9VertOffset = 0.3f;
float p9TvColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};

// AutoHotbar: un item por entrada (AutoHotbarItem) y su slot (1..9)
bool autoHotbar = false;
int autoHotbarDelay = 1;      // ticks entre cambios
bool autoHotbarItems[18] = {true, false, true, true, false, false, false, false, false, true,
                            false, false, false, false, false, true, false, false};
int autoHotbarSlots[18] = {1, 2, 8, 4, 5, 5, 9, 6, 7, 3, 2, 6, 7, 5, 6, 9, 2, 7};

// ViewModel y SwingSpeed: posicion, giro (grados) y escala de cada mano, y
// los ticks que dura la animacion de golpe (6 en vanilla)
bool viewModel = false, swingSpeed = false;
float vmMainPos[3] = {0.0f, 0.0f, 0.0f}, vmMainRot[3] = {0.0f, 0.0f, 0.0f}, vmMainScale[3] = {1.0f, 1.0f, 1.0f};
float vmOffPos[3] = {0.0f, 0.0f, 0.0f}, vmOffRot[3] = {0.0f, 0.0f, 0.0f}, vmOffScale[3] = {1.0f, 1.0f, 1.0f};
int swingDuration = 12;

// Nametags (NoveraNametags de GatoClient)
bool nametags = false, ntArmor = true, ntSelf = true, ntDynamic = true, ntHealth = false, ntColoredNames = false;
int ntMode = 2;               // 0 nada, 1 subrayado, 2 contorno
int ntOpacity = 110;          // fondo, 0..255
float ntTextSize = 1.0f;
float ntRectColor[4] = {150 / 255.0f, 150 / 255.0f, 200 / 255.0f, 1.0f};

// ShulkerPreview (GatoClient): contenido de la shulker seleccionada en el inventario
bool shulkerPreview = false, spTint = true;
int spPosition = 0;           // 0 arriba, 1 abajo, 2 izquierda, 3 derecha, 4 junto a la shulker
int spOpacity = 235;          // fondo, 0..255
float spScale = 1.0f;
bool customFov = false;
float customFovValue = 120.0f;

// ---------------------------------------------------------------------------
// Suite de cristales (AutoCrystal, AutoCrystalX, CrystalPlacer, CrystalHelper,
// AntiCrystal, CrystalChams). Los ajustes de "paquete" sin verificacion en
// 1.21.111 siguen visibles, con fallback por las llamadas del juego.
// ---------------------------------------------------------------------------
bool autoCrystal = false, autoCrystalX = false, crystalPlacer = false, crystalHelper = false;
bool antiCrystal = false, crystalChams = false;

// AutoCrystal (ac*)
int acPriority = 0;             // 0 danio, 1 distancia
bool acWhileEating = true;
bool acBreak = true, acInhibit = true;
int acBreakDelay = 0;           // ticks entre golpes
float acBreakRange = 4.5f;
bool acMultitask = false;       // colocar y romper el mismo tick
int acBuildSpeed = 1;           // bloques por tick (techo del Multi Place)
bool acPlace = true;
int acPlaceDelay = 0;           // ticks entre colocaciones
float acPlaceRange = 4.5f;
bool acPacketPlace = false;     // fallback: sale por GameMode::buildBlock
bool acPacketAttack = false;    // fallback: sale por GameMode::attack
float acProximity = 0.0f;       // 0 = sin limite objetivo-cristal
float acEnemyDamage = 3.0f, acSelfDamage = 8.0f;
int acSwitch = 2;               // 0 Ninguno, 1 Normal, 2 Silencioso, 3 Paquete
bool acAlternate = false;       // una accion por tick
int acMultiPlace = 1;
bool acIDPredict = false;       // sin paquetes verificados: inerte
int acIDDelay = 0;
bool acKASync = false;          // ventana tras el golpe del usuario
int acPostDelay = 4;
bool acRotate = true;
bool acSelf = false;            // cristales para uno mismo
bool acRender = true, acDamageText = true, acFade = true, acFlat = false;
bool acSlide = true;
float acSlideSpeed = 3.0f;
int acFadeDuration = 8;         // ticks
float acFillColor[4] = {0.85f, 0.95f, 1.0f, 0.28f};
float acLineColor[4] = {0.85f, 0.95f, 1.0f, 0.75f};
float acTextColor[4] = {1.0f, 0.45f, 0.45f, 1.0f};

// AutoCrystalX (acx*)
bool acxPlace = true;
bool acxPacketPlace = false;    // fallback: sale por GameMode::buildBlock
bool acxBreak = true;
int acxPlaceDelay = 0, acxBreakDelay = 0;
bool acxEatStop = true;         // pausa total mientras se come
bool acxSync = false;
int acxSyncDelay = 4;           // ventana del postgolpe
float acxTargetRange = 12.0f, acxPlaceRange = 4.5f, acxBreakRange = 4.5f;
float acxProximity = 13.0f;     // 0 = sin limite; >= 12 activa el intercepto
float acxEnemyDamage = 3.0f, acxSelfDamage = 20.0f, acxMinDamage = 3.0f;  // self 20 como el original (danio ya con armadura)
int acxPriority = 0;            // 0 danio, 1 distancia
bool acxPhase = false, acxMultitask = false, acxJava = false, acxRotate = true;  // multitask: seguir mientras se come
bool acxTerrain = false;
bool acxPacketTerrain = false;  // fallback: sale por GameMode::buildBlock
bool acxAirPlace = false;       // soporte del terreno sin vecino donde apoyarlo (riesgo servo)
int acxBlocksPerTick = 1;
float acxTerrainProx = 4.5f;
int acxTerrainDelay = 2;        // ticks entre soportes
int acxSwitch = 2;
bool acxAlternate = false;      // una accion por tick
int acxPlaceCount = 2;          // cristales por gesto (el original suelta dos)
bool acxSpread = false;         // repartirlos: ninguno pegado a otro del mismo gesto
float acxWasteAmount = 0.0f;    // margen extra de dano propio
bool acxSelf = false;
bool acxIDPredict = false;      // golpe por paquete a los IDs que va a recibir el cristal
int acxIDDelay = 0;
int acxIDPackets = 4;           // IDs seguidos que golpea (ultimo visto + 1 ... + N)
float acxIDDamage = 4.0f;       // danio minimo al objetivo para predecir
bool acxDynamic = false;        // velocidad EMA + box estimada
int acxPredictTicks = 0;
float acxVelWeight = 0.5f, acxIntercept = 1.0f;
bool acxRender = true, acxDamageText = true, acxFade = true, acxFlat = false;
bool acxLerp = true;
float acxSpeed = 12.0f;
int acxFadeDuration = 8;
float acxFillColor[4] = {0.85f, 0.95f, 1.0f, 0.28f};
float acxLineColor[4] = {0.85f, 0.95f, 1.0f, 0.75f};
float acxTextColor[4] = {1.0f, 0.45f, 0.45f, 1.0f};

// AntiCrystal: mutacion del PlayerAuthInputPacket
float antiCrystalReduceY = 0.6f;    // baja el Y del paquete (Reduce)
float antiCrystalReduceXZ = 0.0f;   // desplaza el XZ
int antiCrystalHorizontal = 0;      // 0 contra la velocidad, 1 contra la mirada
bool antiCrystalMotionSpoof = false;  // velocidad 0x44-0x4C y mMove 0x60/0x64 en cero
bool antiCrystalFeetOnly = false;   // no tocar si hay velocidad vertical

// SelfTrap (cfgVersion 16): obsidiana (o netherite) alrededor del jugador.
bool selfTrap = false;
int selfTrapHeight = 2;             // capas desde los pies
int selfTrapThickness = 1;          // anillos hacia afuera
bool selfTrapNetherite = false;     // netherite en vez de obsidiana (cae a obsidiana si no hay)
bool selfTrapRoof = false;          // bloque sobre la cabeza
bool selfTrapCorners = true;        // esquinas de cada anillo
int selfTrapBlocksPerTick = 4;
int selfTrapSwitch = 2;             // 0 Ninguno, 1 Normal, 2 Silencioso, 3 Paquete
// Surround y Platform (cfgVersion 17).
bool surround = false;
int surroundBlocksPerTick = 4;
int surroundDelay = 0;              // ticks entre tandas
bool surroundFloor = true;          // bloque bajo los pies
bool surroundSupport = true;        // bloque de abajo si una pared no tiene donde apoyarse
bool surroundCorners = false;       // diagonales del anillo
bool surroundNetherite = true;      // netherite si no hay obsidiana (como el original)
bool surroundEatStop = true;
bool surroundJumpDisable = true;
bool surroundCenter = false;        // empuje al centro del bloque al encender
bool surroundBreakCrystals = false; // solo los que tapan un hueco
bool surroundRotate = false;
int surroundSwitch = 2;             // 0 Ninguno, 1 Normal, 2 Silencioso, 3 Paquete
bool surroundRender = true, surroundFade = true;
float surroundFillColor[4] = {0.49f, 0.0f, 1.0f, 0.16f};
float surroundLineColor[4] = {0.49f, 0.0f, 1.0f, 0.69f};
bool autoMapart = false;
bool platform = false;
int platformRadius = 1;             // bloques hacia cada lado
int platformBlocksPerTick = 9;
int platformDelay = 0;              // ticks entre tandas
bool platformSupport = false;       // camino desde el bloque solido mas cercano
int platformProximity = 4;          // alcance de esa busqueda

// PacketMine, AutoTrap, AutoAnchor, AutoBed y AutoCity (cfgVersion 18).
// PacketMine: minado por progreso propio; AutoCity usa el mismo motor.
bool packetMine = false;
int pmType = 0;                     // 0 Normal, 1 Continuo, 2 Instantaneo, 3 Reintento
float pmSpeed = 1.0f;               // multiplicador del progreso por tick
float pmRange = 6.0f;               // alcance maximo al bloque
int pmSwitch = 1;                   // 0 Ninguno, 1 Normal, 2 Silencioso, 3 Paquete
int pmDelay = 0;                    // ticks de espera antes del golpe final
float pmContinueReset = 1.0f;       // progreso con el que arranca cada vuelta en Continuo/Reintento
int pmContinueDelay = 0;            // ticks entre vueltas en Continuo
int pmRetryDelay = 2;               // ticks antes de revisar si el bloque sigue ahi (Reintento)
int pmMultitask = 0;                // 0 Normal (pausa al comer), 1 Estricto (reinicia), 2 Ninguno
bool pmRender = true;
// AutoTrap: jaula alrededor de otros jugadores.
bool autoTrap = false;
float autoTrapRange = 6.0f;
int autoTrapTargets = 1;
int autoTrapBlocksPerTick = 3;
int autoTrapDelay = 0;              // ticks entre tandas
int autoTrapHeight = 2;             // capas de pared desde los pies
bool autoTrapRoof = true;           // bloque sobre la cabeza
bool autoTrapFloor = false;         // bloque bajo los pies si hay aire
bool autoTrapCorners = false;       // esquinas del anillo
bool autoTrapSupport = true;        // bloque de abajo si una pared no tiene donde apoyarse
bool autoTrapNetherite = false;
bool autoTrapEatStop = true;
bool autoTrapRotate = false;
int autoTrapSwitch = 2;             // 0 Ninguno, 1 Normal, 2 Silencioso, 3 Paquete
bool autoTrapRender = true, autoTrapFade = true;
float autoTrapFillColor[4] = {1.0f, 0.55f, 0.0f, 0.16f};
float autoTrapLineColor[4] = {1.0f, 0.55f, 0.0f, 0.69f};
// AnchorAura (Overworld y End) y AutoBed (Nether y End).
bool autoAnchor = false;
float aaTargetRange = 6.0f, aaPlaceRange = 6.0f;   // Range / Place Range
int aaProximity = 3;
float aaEnemyDamage = 4.0f, aaSelfDamage = 6.0f;   // Min Damage / Self Damage
int aaPriority = 0;                 // 0 danio, 1 distancia
int aaDelay = 0;
int aaSwitch = 1;                   // cambio normal (cliente + MobEquipment)
bool aaEatStop = true, aaRotate = false, aaRender = true, aaFade = true;
bool aaIdPredict = true, aaAirPlace = false;
int aaActionDelay = 0;              // ms entre acciones
int aaHoleSupport = 0;              // Off, Horizontal, Vertical
int aaSupportBlocks = 3;
bool autoBed = false;  // BedAura
float abTargetRange = 12.0f, abPlaceRange = 6.0f;  // Target Dist / Place Dist
int abProximity = 4;
float abEnemyDamage = 4.0f, abSelfDamage = 12.0f;
int abPriority = 0;                 // 0 distancia, 1 dano (orden del original)
int abDelay = 0;                    // Place Delay
int abSwitch = 1;
bool abEatStop = true, abRotate = true, abRender = true, abFade = true;
float abBreakDist = 5.0f;
int abBreakDelay = 0;
bool abExtrapolate = false;
int abExtrapolateTicks = 4;
bool abPhasePlace = true, abContainerCheck = true, abSwap = true, abSwapBack = true, abSelfTest = false;
bool abTerrain = false, abTerrainPacket = false;
float abTerrainDamage = 8.5f;
int abTerrainDelay = 1, abTerrainProximity = 6;
bool abSafety = false;
float abRatio = 3.0f, abDangerDamage = 8.0f;
int abRenderMode = 2;               // Off, Box, Flat
bool abRenderDamage = false, abSlide = false;
float abFadeDuration = 1.0f, abSlideSpeed = 10.0f;
float abFillColor[4] = {1.0f, 0.25f, 0.35f, 0.24f}, abLineColor[4] = {1.0f, 0.3f, 0.4f, 0.9f}, abTextColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
// AutoCity: rompe el bloque junto a un rival encerrado y remata con cristal, anchor o cama.
bool autoCity = false;
float ctRange = 6.0f;               // alcance al rival
float ctReach = 5.0f;               // alcance al bloque a romper
int ctMode = 0;                     // 0 Auto, 1 Cristal, 2 Anchor, 3 Cama
bool ctEnclosed = true;             // solo si el rival esta rodeado
bool ctBurrow = false;              // tambien rompe el bloque donde esta metido
float ctEnemyDamage = 6.0f, ctSelfDamage = 14.0f;
int ctPlaceAt = 0;                  // % de progreso al que se pone el cristal
bool ctHit = true;                  // golpea el cristal apenas se abre el hueco
int ctSwitch = 2;
bool ctEatStop = true, ctRender = true;
// Color compartido de AutoAnchor, AutoBed y AutoCity.
float blastFillColor[4] = {1.0f, 0.2f, 0.2f, 0.16f};
float blastLineColor[4] = {1.0f, 0.2f, 0.2f, 0.69f};
// Estilo del render de los cinco (cfgVersion 19).
bool fxSlide = true;                // la marca principal desliza entre posiciones
float fxSlideSpeed = 12.0f;
bool fxText = true;                 // dano, cargas y progreso en texto
bool fxPulse = true;                // el relleno late
bool fxShaded = true;               // caras sombreadas como un bloque
bool fxShockwave = true;            // onda al explotar o romper
float fxTextColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
float pmStartColor[4] = {1.0f, 0.28f, 0.28f, 0.85f};  // progreso de PacketMine y de AutoCity
float pmEndColor[4] = {0.3f, 1.0f, 0.5f, 0.85f};

// CrystalChams
float crystalChamsRotateSpeed = 1.0f;
float crystalChamsBobSpeed = 2.0f;
float crystalChamsBobAmount = 0.1f;
float crystalChamsScale = 1.0f;
bool crystalChamsFancy = false;   // alambre interior
bool crystalChamsFade = true;     // fundido del overlay (en el mundo siempre hay)
int crystalChamsFadeDuration = 10;
float crystalChamsFillColor[4] = {1.0f, 1.0f, 1.0f, 0.30f};
float crystalChamsLineColor[4] = {1.0f, 1.0f, 1.0f, 0.90f};

// Charms: fantasma al popear, efecto al morir y particulas de golpe
bool charms = false;
bool charmsPop = true, charmsDeath = true, charmsHit = true;
bool charmsSelf = false, charmsFriends = true, charmsRainbow = false;
float charmsPopDuration = 2.0f;   // segundos
float charmsPopRise = 1.0f;       // bloques que sube
float charmsPopExpand = 0.15f;    // cuanto crece al desvanecerse
bool charmsPopGlow = false;
float charmsPopFill[4] = {1.0f, 1.0f, 1.0f, 0.16f};
float charmsPopLine[4] = {1.0f, 1.0f, 1.0f, 0.55f};
int charmsDeathMode = 0;          // alma, rayo, estallido, helice, nova
float charmsDeathDuration = 2.0f;
float charmsDeathSize = 1.0f;
float charmsDeathColor[4] = {0.72f, 0.5f, 1.0f, 0.85f};
int charmsHitMode = 0;            // cubos, chispas, anillo
int charmsHitCount = 10;
float charmsHitSize = 0.09f;      // lado de cada cubo en bloques
float charmsHitSpeed = 1.0f;
float charmsHitDuration = 0.6f;
bool charmsHitDamageOnly = true;  // no repetir mientras el objetivo es invulnerable
bool charmsHitMobs = false;
float charmsHitColor[4] = {1.0f, 0.32f, 0.32f, 0.9f};

// Subir/bajar el vuelo mirando (ademas de los botones) y Offhand de GatoClient
bool flyLookControl = false;
bool offhand = false, offhandSmart = false, offhandSurroundOnly = false;
int offhandItem = 0;          // 0 totem, 1 escudo
int offhandDelay = 0;         // ticks entre cambios
float offhandSwapTotem = 0.0f, offhandSwapShield = 0.0f;
bool offhandInstantPop = true; // al popear pone otro totem en el mismo paquete del pop (cfgVersion 24)
// Build 158: motores del Offhand y diagnostico de tfails. Se guardan con la
// tabla de modsettings del modulo (offhand_engines_gatyo.h), no a mano.
int offhandEngine = 1;           // 0 original (b157), 1 modelo del servidor, 2 directo, 3 doble
int offhandRetryMs = 100;        // Directo: espera entre reenvios
bool offhandPreferInv = true;    // sacar los totems del inventario antes que de la hotbar
bool offhandLockOthers = true;   // AutoHotbar espera mientras va un totem en camino
int offhandMainhand = 0;         // totem en la mano: 0 no, 1 al popear, 2 al popear y con vida baja
float offhandMainhandHp = 6.0f;  // "vida baja" del modo 2
int offhandMainhandHold = 500;   // ms que sigue en la mano despues de confirmar la segunda
bool offhandLog = true;          // registro de tfails (logcat GatyoOffhand + gatyo/offhand_tfails.txt)
bool offhandLogChat = true;      // aviso en el chat al morir con totems
bool offhandFixSlot119 = false;  // aplicar los InventorySlotPacket de la segunda mano que el cliente descarta

// KillAura: cambio de arma segun el contexto (cfgVersion 24). 0 apagado, 1
// normal (queda en la mano), 2 silencioso (vuelve al slot de antes).
int kaSwitchMode = 0;
bool kaRainMode = true, kaAutoTrident = true;

// Timer (timer_gatyo.h): ticks por segundo del juego. Balance alterna con 20
// TPS para no desincronizarse del servidor (como el Timer de GatoClient).
bool timer = false, timerResyncDamage = true;
int timerTps = 24, timerMode = 1, timerMaxBalance = 10;

// Welcomer (welcomer_gatyo.h): saluda a los que entran y se despide de los que salen.
bool welcomer = false, welcomerLeave = true, welcomerPublic = false, welcomerRandom = true, welcomerFriendsOnly = false;
int welcomerCooldown = 4;      // segundos entre mensajes al chat del servidor
std::vector<std::string> welcomerJoinMessages = {"Bienvenido, !player!!"};
std::vector<std::string> welcomerLeaveMessages = {"Adiós, !player!"};

// Modulo Chat de GatoClient (ChatSuffix)
bool chatModule = false, chatGreenText = false, chatClientSuffix = true, chatFancy = false, chatFakeName = false;
bool chatPrefixTag = false, chatPrefixUpper = true, chatPrefixLower = true, chatPrefixNums = false;
bool chatSuffixTag = true, chatSuffixUpper = true, chatSuffixLower = true, chatSuffixNums = true;
int chatPrefixLength = 8, chatSuffixLength = 8;
std::string chatFakeNameValue, chatClientName = "Savage";
bool chatCustomBefore = false, chatCustomAfter = false, chatCustomRandom = false;
std::vector<std::string> chatBeforePhrases = {"★"};
std::vector<std::string> chatAfterPhrases = {"⚔"};

// PopCounter de GatoClient: totems que usa cada jugador. Los mensajes al chat
// del servidor salen de estas listas (uno al azar o en orden).
bool popCounter = false, popCountSelf = false, popCountFriends = false;
bool popSendPop = false, popSendDeath = false, popRandomMessage = true;
std::vector<std::string> popMessages = {"@!player! just popped !pops! !totem!"};
std::vector<std::string> popDeathMessages = {"@!player! just died after popping !pops! !totem!"};

// Comandos rapidos: comandos ("/...") o mensajes que se mandan con un toque
std::vector<std::string> quickCommands = {"/spawn"};

// Botones en pantalla: un atajo tactil por modulo
// Forma de un boton en pantalla. Automatica sigue al tema: pildora con el
// vidrio liquido, cuadrada sin el (como eran antes).
enum ScreenButtonShape { SB_SHAPE_AUTO, SB_SHAPE_PILL, SB_SHAPE_ROUNDED, SB_SHAPE_SQUARE, SB_SHAPE_CIRCLE, SB_SHAPE_COUNT };
struct ScreenButton {
	std::string module;  // clave del modulo (kModules[i].key), una accion ("!fly_up", "!fly_down") o "!cmd " + comando rapido
	float x = 0.0f, y = 0.0f;
	// Estilo propio (opcional): con los valores por defecto se ve como antes.
	std::string label;          // texto propio; vacio = nombre del modulo, accion o comando
	float scale = 1.0f;         // se multiplica por screenButtonScale
	float opacity = 1.0f;       // se multiplica por screenButtonOpacity
	int shape = SB_SHAPE_AUTO;
	bool customColor = false;   // color propio en vez del acento del tema
	float color[3] = {168 / 255.f, 85 / 255.f, 247 / 255.f};
	bool DefaultStyle() const {
		return label.empty() && scale == 1.0f && opacity == 1.0f && shape == SB_SHAPE_AUTO && !customColor;
	}
};
std::vector<ScreenButton> screenButtons;
float screenButtonScale = 1.0f, screenButtonOpacity = 0.85f;
bool screenButtonsLocked = false;
int fontSize = 5;
int myMaxPlayers = 100;
float offsetTextPosX = 0;
float offsetTextPosY = 0;
float offsetTextPlayerNearPosX = 0;
float offsetTextPlayerNearPosY = 0;
float killRange = 4;
float rotationsRange = 7;
float mobAuraRange = 4;
int maxKillTick = 3;
int maxMobAuraTick = 3;
int maxAutoClickTick = 5;
bool swing = true;
bool rotations = true;
bool hurtCheck = true;
int auraType = 1;
bool antiBot = true;
float hitBoxValue = 0.6;
std::vector<std::string> friendList;
std::vector<std::string> botList;
bool xrayDiamond = true;
bool xrayIron = true;
bool xrayGold = true;
bool xrayCoal = true;
bool xrayCopper = false;
bool xrayLapis = true;
bool xrayEmerald = true;
bool xrayRedstone = true;
bool xrayAmethyst = false;
bool xrayNetherite = true;
bool xrayQuartz = false;
bool xrayObsidian = false;
bool xrayBarrel = false;

// ---------------------------------------------------------------------------
// Gatyo: idioma, apariencia, HUD y presentacion de modulos (cfgVersion 4).
// Los colores se guardan como float[3] en 0..1.
// ---------------------------------------------------------------------------
int uiLang = 0;                 // 0 Español, 1 English
int uiTheme = 0;                // 0 Gatyo, 1 Oscuro, 2 Claro, 3 Manual, 4 Medianoche, 5 Bosque, 6 AMOLED
float uiAccent[3] = {59 / 255.f, 130 / 255.f, 246 / 255.f};
float uiManualBg[3] = {20 / 255.f, 12 / 255.f, 32 / 255.f};
float uiManualPanel[3] = {36 / 255.f, 22 / 255.f, 58 / 255.f};
float uiManualBorder[3] = {88 / 255.f, 45 / 255.f, 150 / 255.f};
float uiManualText[3] = {245 / 255.f, 235 / 255.f, 255 / 255.f};
float uiManualMuted[3] = {200 / 255.f, 170 / 255.f, 230 / 255.f};
float uiManualSecondary[3] = {249 / 255.f, 168 / 255.f, 212 / 255.f};
float uiManualOff[3] = {60 / 255.f, 40 / 255.f, 90 / 255.f};
// Liquid Glass (GatoClient -> GLES): opt-in, independent of the saved theme.
bool uiLiquidGlass = false;
int uiLiquidStyle = 0;
float uiLiquidElasticity = 0.6f;
float uiLiquidShadow = 0.35f;
float uiLiquidLightAngle = 125.0f;
bool uiLiquidRefractText = false;
int uiLiquidQuality = 1;
float uiLiquidRefraction = 0.85f;
float uiLiquidBevel = 14.0f;
float uiLiquidDispersion = 0.18f;
float uiLiquidRim = 0.65f;
float uiLiquidTint = 0.28f;
float uiLiquidVibrancy = 0.15f;
float uiLiquidContrast = 0.55f;
float uiLiquidMagnify = 0.08f;
float uiLiquidFusion = 10.0f;
bool uiLiquidMouseLight = true;
bool uiLiquidHud = true;
// Independent material profiles for UI controls and GUI wallpaper.
float uiLiquidCurvature = 0.65f;
float uiLiquidBackgroundCurvature = 0.65f;
float uiLiquidOpacity = 1.0f;
float uiLiquidBrightness = 1.02f;
float uiLiquidBlurScale = 1.0f;
float uiLiquidControlRadius = 10.0f;
float uiLiquidSurfaceRadius = 20.0f;
bool uiLiquidCustomTint = false;
bool uiLiquidBackground = true;
bool uiLiquidBackgroundLinked = true;
int uiLiquidBackgroundStyle = 0;
float uiLiquidBackgroundOpacity = 0.88f;
float uiLiquidBackgroundRefraction = 0.85f;
float uiLiquidBackgroundBevel = 28.0f;
float uiLiquidBackgroundDispersion = 0.18f;
float uiLiquidBackgroundRim = 0.65f;
float uiLiquidBackgroundTint = 0.28f;
float uiLiquidBackgroundVibrancy = 0.15f;
float uiLiquidBackgroundContrast = 0.55f;
float uiLiquidBackgroundMagnify = 0.02f;
float uiLiquidBackgroundBrightness = 1.02f;
float uiLiquidBackgroundBlur = 8.4f;
float uiLiquidBackgroundRadius = 20.0f;
bool uiLiquidBackgroundCustomTint = false;
float uiLiquidTintColor[3] = {0.20f,0.30f,0.45f};
float uiLiquidBackgroundTintColor[3] = {0.20f,0.30f,0.45f};
float uiGlassOpacity = 0.88f;
int uiGlassBlur = 24;           // radio en px; 0 desactiva el desenfoque
float uiScale = 1.0f;           // 0.8x .. 1.4x
bool uiAnimations = true;
float uiAnimSpeed = 1.0f;
int uiBgStyle = 1;              // 0 ninguno, 1 puntos, 2 aurora, 3 particulas, 4 rejilla, 5 ondas, 6 estrellas, 7 degradado
int uiBgDotsDensity = 160;      // densidad de puntos, particulas y estrellas
float uiBgIntensity = 0.8f;
bool uiBgImage = false;
float uiBgImageOpacity = 0.35f;
bool uiBgVideo = false;          // video de fondo (videobg_gatyo.h); reemplaza a la imagen mientras se ve
float uiBgVideoOpacity = 0.6f;
float uiBgVideoVolume = 0.0f;    // 0 = sin sonido
bool uiTooltips = true;
// Animaciones de abrir y cerrar el panel: los ajustes viven en panelanim_gatyo.h.
void PanelAnimStoreConfig();
void PanelAnimApplyConfig();
float PanelAnimBlurFactor();
void DrawPanelAnimSettings(float width, bool narrow);
// Interruptores de los modulos con tabla de ajustes (modsettings_gatyo.h): el
// registro de modulos (lang_gatyo.h) necesita la variable antes; sus ajustes
// viven en el archivo de cada modulo.
bool counterRotation = false;
bool ambience = false, skybox = false;  // ambience_gatyo.h
bool glintColor = false, targetRing = false, groundRings = false, offscreenArrows = false;  // vfx_gatyo.h
bool shaders = false;  // shaders_gatyo.h (el Shaders de Miu)
bool autoArmor = false;                 // cpvp_utility_gatyo.h
bool mvPhase = false, mvClip = false, mvReverseStep = false, mvSpeed = false;
bool criticals = false, fastUse = false, switcher = false, eatFix = false;
bool autoSand = false, autoBowRelease = false;  // directauras_gatyo.h, cpvp_combat_gatyo.h
bool offhandDebug = false;  // AutoTotem: muestra la vida
bool autoHoleFill = false, autoAnvil = false, autoObsidian = false, basePlace = false;
bool pistonAura = false, pistonCrystal = false;
bool kaPlus = false, crystalAura = false;

bool uiSkipIntro = false;
bool uiDiscordShown = false;  // la presentacion con el Discord ya se mostro una vez (aunque se haya ocultado antes)
std::vector<std::string> uiFavorites;
bool notifEnabled = true;
bool telemetry = true;           // informes de crash y rendimiento (telemetry_gatyo.h)
float notifDuration = 4.0f;
int notifPosition = 0;          // 0 abajo a la derecha, 1 arriba a la derecha

// ClickGUI: una ventana flotante por categoria (modo alternativo al panel).
int uiLayout = 2;               // 0 panel, 1 ClickGUI, 2 Tarjetas (modo sencillo predeterminado)
// Tarjetas: una ventana grande con categorias a la izquierda y los modulos en
// dos columnas de tarjetas.
float cdWinScale = 1.0f;        // tamaño de la ventana (1 = el maximo que entra)
float cdOpacity = 0.97f;        // opacidad del fondo de la ventana
int cdColorMode = 0;            // 0 monocromo, 1 colores del tema
int cdColumns = 0;              // 0 automatico, 1 una columna, 2 dos columnas
bool cdShowDesc = true;         // descripcion debajo del nombre de cada modulo
float cdX = -1, cdY = -1;       // -1: centrada
float cgWidthScale = 1.0f;      // ancho de ventanas: 1x = justo para los nombres
float cgBubbleX = -1, cgBubbleY = -1;
float cgTextScale = 1.0f;       // tamaño del texto dentro de las ventanas
float cgRowScale = 1.0f;        // alto de las filas de modulos
int cgHeaderStyle = 0;          // 0 vidrio, 1 acento, 2 degradado
float cgBackdropDim = 0.35f;    // cuanto se oscurece el juego detras del ClickGUI
// Posicion (-1 = automatica) y plegado de cada ventana, en el orden de GatyoPage.
float cgWindowX[11] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
float cgWindowY[11] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
bool cgWindowCollapsed[11] = {};

int watermarkStyle = 1;         // 0 compacto, 1 extendido, 2 solo texto
bool watermarkVersion = true;
float hudWatermarkX = -1, hudWatermarkY = -1;   // -1: posicion por defecto
bool hudCoordsDecimals = false;
bool hudFpsGraph = false;
float hudFpsGraphX = -1, hudFpsGraphY = -1;
int hudFpsGraphSeconds = 10;
bool hudArrayList = false;
float hudArrayListX = -1, hudArrayListY = -1;
// Estilo de la lista de modulos (cfgVersion 24)
int alAlign = 0;                // 0 segun el lado de la pantalla, 1 derecha, 2 izquierda
int alSort = 0;                 // 0 por ancho, 1 alfabetico, 2 por categoria
int alColorMode = 0;            // 0 paleta, 1 color propio, 2 blanco con barra de color
int alBarStyle = 0;             // 0 barra exterior, 1 barra interior, 2 sin barra, 3 contorno
float alColor[3] = {168 / 255.f, 85 / 255.f, 247 / 255.f};
float alBgOpacity = 0.7f;
float alTextScale = 1.0f;
bool alShadow = true, alSuffix = true, alLowercase = false, alAnimate = true, alHideVisuals = false;
// Claves (kModules[i].key) de los modulos que el usuario saco de la lista; por
// clave y no por indice para que la config no dependa del orden de los modulos.
std::vector<std::string> alHidden;
std::string watermarkText = "Savage";  // marca del watermark
// HUD de efectos y de armadura (cfgVersion 24)
bool effectsHud = false, effectsHudIcons = true, effectsHudColors = true, effectsHudVertical = true, effectsHudBlink = true;
float effectsHudScale = 1.0f;
float hudEffectsX = -1, hudEffectsY = -1;
bool armorHud = false, armorHudVertical = false, armorHudDurability = true, armorHudHands = true;
float armorHudScale = 1.0f;
float hudArmorX = -1, hudArmorY = -1;
// Apariencia extra (cfgVersion 24)
float uiRounding = 0.0f;        // esquinas del menu y paneles del HUD, en px de referencia
bool uiHudShadow = true;        // sombra bajo los paneles del HUD

int visualColorMode = 1;        // 0 acento fijo, 1 flow, 2 RGB
float flowColorA[3] = {255 / 255.f, 120 / 255.f, 210 / 255.f};
float flowColorB[3] = {140 / 255.f, 110 / 255.f, 255 / 255.f};
float flowSpeed = 1.0f;

int espBoxStyle = 0;            // 0 completa, 1 esquinas, 2 contorno suave
float espThickness = 2.0f;
float espOpacity = 1.0f;
bool espDistanceScale = false;
bool espHealthGradient = true;
bool espPaletteColor = true;
float tracerThickness = 2.0f;
bool tracerGradient = false;

float dmgSize = 1.0f;
float dmgDuration = 1.2f;
int dmgColorMode = 0;           // 0 clasico, 1 paleta, 2 personalizado
float dmgColor[3] = {249 / 255.f, 168 / 255.f, 212 / 255.f};

// Visuales portados de GatoClient (cfgVersion 13). Las posiciones -1 son automaticas.
bool targetHud = false, targetHudCompare = true, targetHudTotems = true, targetHudFollow = true;
float targetHudRange = 10.0f;
float hudTargetX = -1, hudTargetY = -1;
bool itemCounter = false, itemCounterVertical = false, itemCounterHideZero = true;
float hudItemsX = -1, hudItemsY = -1;
bool espPops = true;
bool pearlTracker = false, pearlPredict = true, pearlOwner = true;
float pearlColor[3] = {120 / 255.f, 220 / 255.f, 200 / 255.f};
bool logSpot = false, logSpotNotify = true;
int logSpotMinutes = 5;
float logSpotColor[3] = {255 / 255.f, 70 / 255.f, 90 / 255.f};
bool waypoints = false, waypointDistance = true;
struct Waypoint {
	std::string name;
	float x, y, z;
	float color[3];
};
std::vector<Waypoint> waypointList;
std::string waypointNameDraft;  // nombre para el proximo punto; lo escribe el dialogo de texto
bool hudInfo = false, hudInfoDirection = true, hudInfoBps = true;
float hudInfoX = -1, hudInfoY = -1;
bool sessionHud = false;
float hudSessionX = -1, hudSessionY = -1;
bool chunkBorders = false;
bool screenTint = false;
float screenTintColor[4] = {140 / 255.f, 60 / 255.f, 230 / 255.f, 0.12f};
bool customText = false;
std::string customTextValue = "Savage";
float customTextSize = 1.0f;
float hudTextX = -1, hudTextY = -1;
bool hudImage = false;
float hudImageScale = 1.0f, hudImageOpacity = 1.0f;
float hudImageX = -1, hudImageY = -1;

// Textos que escribe el dialogo de texto de Android desde otro hilo (gatyo_ui.h).
static std::mutex g_textMutex;

// HoleESP y AllESP (worldesp_gatyo.h)
bool holeEsp = false, holeEspFill = true, holeEspOutline = true;
int holeEspRadiusH = 7, holeEspRadiusV = 6, holeEspDistance = 30;
float holeEspHeight = 0.75f, holeEspOpacity = 0.35f;
float holeBedrockColor[3] = {0.0f, 1.0f, 0.0f};
float holeObsidianColor[3] = {1.0f, 0.0f, 0.0f};
float holeMixedColor[3] = {1.0f, 1.0f, 0.0f};
bool allEsp = false, allEspPlayers = false, allEspMobs = false, allEspItems = false, allEspXp = false;
bool allEspCrystals = false, allEspTnt = false, allEspBoats = false, allEspMinecarts = false;
int allEspMode = 0;  // 0 caja, 1 linea, 2 ambas
int allEspRadius = 48, allEspYRange = 32, allEspBudget = 8192, allEspMaxBoxes = 400;
float allEspOpacity = 0.2f;
// Reglas de bloques elegidas (ids de kAllEspRules) y la lista propia. Los
// protege g_textMutex: el juego los lee para armar el filtro.
std::vector<std::string> allEspSelected = {"chest", "trapped_chest", "ender_chest", "shulker_box", "barrel"};
std::string allEspCustom;
// NoRender (norender_gatyo.h)
bool noRender = false, noRenderEntities = false, noRenderBlockEntities = false, noRenderParticles = true, noRenderWeather = true;

// Jugador falso para probar los visuales (fakeplayer_gatyo.h). No se guarda en
// la config: siempre arranca apagado.
bool fakePlayer = false, fakePlayerMove = true, fakePlayerCombat = false, fakePlayerGapples = true;
bool fakePlayerNoKnockback = false;  // los golpes y explosiones no lo mueven
bool fakePlayerInfinite = false;     // tótems sin fin: nunca muere, como en GatoClient
int fakePlayerTotems = 2;
int fakePlayerArmor = 3;       // 0 nada, 1 hierro, 2 diamante, 3 netherite
int fakePlayerProtection = 4;  // nivel de Proteccion en cada pieza
static const char* const kFakePlayerName = "SavageBot";
std::atomic<bool> g_fakeLoggedOut{false};  // "Desconectar": lo cambia el juego, el menu lo lee para el boton

bool inMenu = true;
bool readMe = false;
bool isLANGame = false;
bool inHudScreen = false;
bool inChatScreen = false;
bool manageWorldsScreen = false;
float playerDeathPosX = 0;
float playerDeathPosY = 0;
float playerDeathPosZ = 0;

enum GatyoPage {
	PAGE_MOVEMENT, PAGE_COMBAT, PAGE_BUILDING, PAGE_PLAYERS, PAGE_VISUALS, PAGE_HUD,
	PAGE_APPEARANCE, PAGE_KEYBINDS, PAGE_OTHER, PAGE_CONFIG, PAGE_INFO, PAGE_COUNT
};
int pageId = PAGE_INFO;

struct PlayerStruct {
	std::string nickname;
	std::string nameTag;
    vec3_t position;
	vec2_t hitBox;
	int health;
	int hurtTime;
	int platform;
    bool isProtected;
	bool isFriend;
	bool isBot;
	int pops = 0;  // totems desde su ultima muerte (PopCounter)
	float yaw = 0.0f;  // hacia donde mira (fantasma de los Charms)
};

struct XrayOres {
    std::string oreName;
    vec3_ti orePos;
	vec3_t orePosFloat;
    ImU32 oreColor;
};

// Entidades que no son jugadores (perlas, cristales, mobs) para los visuales.
struct EntityStruct {
	uintptr_t id;  // direccion del actor: solo sirve para seguirlo entre ticks, nunca se desreferencia
	int typeId;
	vec3_t position;
	vec2_t hitBox;
};

// Lo que ve el hilo del juego, copiado para el overlay. ImGui corre en otro
// hilo (el GLSurfaceView de Gatyo), asi que el juego publica esta copia al
// final de NormalTick con g_worldMutex tomado y el overlay la copia una vez
// por frame a g_world. El render nunca toca punteros del juego.
struct WorldSnapshot {
	std::vector<PlayerStruct> players;
	std::vector<XrayOres> ores;
	std::vector<EntityStruct> entities;
	std::vector<EntityStruct> crystals;  // CrystalChams: cristales a la vista
	int nearCount = 0;
	int friendCount = 0;
};
std::mutex g_worldMutex;
std::mutex g_oreMutex;  // renderOresESP: lo llenan los hilos que arman los chunks
WorldSnapshot g_worldShared;
WorldSnapshot g_world;  // copia del overlay, solo la usa el hilo de ImGui

vec3_t CameraPos;
long long g_tickCount = 0;
ClientInstance *CI = NULL;
LocalPlayer *localPlayer = NULL;
vec2_t auraAngle(0, 0);
bool notSaved = true;
vec2_t saveAngle(0, 0);
float saveYHeadRot;
Player *nearestTarget = NULL;
Player *nearestKillTarget = NULL;
Mob *nearestMob = NULL;
float playerPosX = NULL;
float playerPosY = NULL;
float playerPosZ = NULL;
int currentKillTick = 1;
int currentAutoClickTick = 1;
int currentMobTick = 1;
std::vector<PlayerStruct> nearPlayerList;
int removedCount = 0;
std::vector<XrayOres> renderOresESP;
std::vector<std::string> nearFriendList;
std::vector<std::string> nearPlayer;
bool fireballRotation = false;
bool itemRotation = false;
std::vector<Player*> playerList;
std::vector<Mob*> mobList;
bool canKillAuraDamage = true;
bool canMobAuraDamage = true;
bool canClick = true;
vec3_t globalPlayerPos(0, 0, 0);
vec2_t globalPlayerRot(0, 0);
float derpGradys = 0;
float globalPlayerFov = 0;
bool activatedCreativeFly = false;
bool activatedForceCreativeFly = false;
bool doHandleAttack = false;
bool onFunctionSound = false;
bool offFunctionSound = false;
bool errorFunctionSound = false;
bool isLoaded = true;
std::string inMemoryFunction;
bool rebuildChunkGeometry = false;
int nearActorId = 0;

int hotkeyVolumeUp = 0;
int hotkeyVolumeDown = 0;
int hotkeyBack = 0;
int hotkey_Q = 0;
int hotkey_W = 0;
int hotkey_E = 0;
int hotkey_R = 0;
int hotkey_T = 0;
int hotkey_Y = 0;
int hotkey_U = 0;
int hotkey_I = 0;
int hotkey_O = 0;
int hotkey_P = 0;
int hotkey_A = 0;
int hotkey_S = 0;
int hotkey_D = 0;
int hotkey_F = 0;
int hotkey_G = 0;
int hotkey_H = 0;
int hotkey_J = 0;
int hotkey_K = 0;
int hotkey_L = 0;
int hotkey_Z = 0;
int hotkey_X = 0;
int hotkey_C = 0;
int hotkey_V = 0;
int hotkey_B = 0;
int hotkey_N = 0;
int hotkey_M = 0;
int hotkey_numpad_0 = 0;
int hotkey_numpad_1 = 0;
int hotkey_numpad_2 = 0;
int hotkey_numpad_3 = 0;
int hotkey_numpad_4 = 0;
int hotkey_numpad_5 = 0;
int hotkey_numpad_6 = 0;
int hotkey_numpad_7 = 0;
int hotkey_numpad_8 = 0;
int hotkey_numpad_9 = 0;

std::string readFile(const std::string& filename) {
    std::ifstream fileStream(filename, std::ios::in | std::ios::binary);
    std::ostringstream contentStream;
    contentStream << fileStream.rdbuf();
    return contentStream.str();
}

// Escritura atomica: se escribe a un .tmp y se renombra encima. Si el proceso
// muere a mitad (force-stop, cerrar desde recientes) queda el archivo anterior
// entero en vez de uno vacio o cortado.
bool writeFile(const std::string& filename, const std::string& content) {
    std::string tmp = filename + ".tmp";
    FILE* file = fopen(tmp.c_str(), "wb");
    if (!file) return false;
    bool ok = fwrite(content.data(), 1, content.size(), file) == content.size();
    ok = fclose(file) == 0 && ok;
    if (ok) ok = rename(tmp.c_str(), filename.c_str()) == 0;
    if (!ok) remove(tmp.c_str());
    return ok;
}

const int kConfigVersion = 30;

static json colorToJson(const float* c) {
	return json::array({c[0], c[1], c[2]});
}

static void colorFromJson(const char* key, float* c) {
	if (!cfg.contains(key) || !cfg[key].is_array() || cfg[key].size() != 3) return;
	for (int i = 0; i < 3; i++) {
		if (cfg[key][i].is_number()) c[i] = ImClamp(cfg[key][i].get<float>(), 0.0f, 1.0f);
	}
}

// Ajustes de las tablas de modsettings_gatyo.h (se define despues).
void MsStoreAll(json& c);
void MsLoadAll(const json& c);

// Vuelca todas las variables a `cfg` sin escribir a disco.
void storeConfig() {
	cfg["uiLang"] = uiLang;
	cfg["uiTheme"] = uiTheme;
	cfg["uiAccent"] = colorToJson(uiAccent);
	cfg["uiManualBg"] = colorToJson(uiManualBg);
	cfg["uiManualPanel"] = colorToJson(uiManualPanel);
	cfg["uiManualBorder"] = colorToJson(uiManualBorder);
	cfg["uiManualText"] = colorToJson(uiManualText);
	cfg["uiManualMuted"] = colorToJson(uiManualMuted);
	cfg["uiManualSecondary"] = colorToJson(uiManualSecondary);
	cfg["uiManualOff"] = colorToJson(uiManualOff);
	cfg["uiLiquidGlass"] = uiLiquidGlass;
	cfg["uiLiquidStyle"] = uiLiquidStyle;
	cfg["uiLiquidElasticity"] = uiLiquidElasticity;
	cfg["uiLiquidShadow"] = uiLiquidShadow;
	cfg["uiLiquidLightAngle"] = uiLiquidLightAngle;
	cfg["uiLiquidRefractText"] = uiLiquidRefractText;
	cfg["uiLiquidQuality"] = uiLiquidQuality;
	cfg["uiLiquidRefraction"] = uiLiquidRefraction;
	cfg["uiLiquidBevel"] = uiLiquidBevel;
	cfg["uiLiquidDispersion"] = uiLiquidDispersion;
	cfg["uiLiquidRim"] = uiLiquidRim;
	cfg["uiLiquidTint"] = uiLiquidTint;
	cfg["uiLiquidVibrancy"] = uiLiquidVibrancy;
	cfg["uiLiquidContrast"] = uiLiquidContrast;
	cfg["uiLiquidMagnify"] = uiLiquidMagnify;
	cfg["uiLiquidFusion"] = uiLiquidFusion;
	cfg["uiLiquidMouseLight"] = uiLiquidMouseLight;
	cfg["uiLiquidHud"] = uiLiquidHud;
	cfg["uiLiquidCurvature"] = uiLiquidCurvature;
	cfg["uiLiquidBackgroundCurvature"] = uiLiquidBackgroundCurvature;
	cfg["uiLiquidOpacity"] = uiLiquidOpacity;
	cfg["uiLiquidBrightness"] = uiLiquidBrightness;
	cfg["uiLiquidBlurScale"] = uiLiquidBlurScale;
	cfg["uiLiquidControlRadius"] = uiLiquidControlRadius;
	cfg["uiLiquidSurfaceRadius"] = uiLiquidSurfaceRadius;
	cfg["uiLiquidCustomTint"] = uiLiquidCustomTint;
	cfg["uiLiquidBackground"] = uiLiquidBackground;
	cfg["uiLiquidBackgroundLinked"] = uiLiquidBackgroundLinked;
	cfg["uiLiquidBackgroundStyle"] = uiLiquidBackgroundStyle;
	cfg["uiLiquidBackgroundOpacity"] = uiLiquidBackgroundOpacity;
	cfg["uiLiquidBackgroundRefraction"] = uiLiquidBackgroundRefraction;
	cfg["uiLiquidBackgroundBevel"] = uiLiquidBackgroundBevel;
	cfg["uiLiquidBackgroundDispersion"] = uiLiquidBackgroundDispersion;
	cfg["uiLiquidBackgroundRim"] = uiLiquidBackgroundRim;
	cfg["uiLiquidBackgroundTint"] = uiLiquidBackgroundTint;
	cfg["uiLiquidBackgroundVibrancy"] = uiLiquidBackgroundVibrancy;
	cfg["uiLiquidBackgroundContrast"] = uiLiquidBackgroundContrast;
	cfg["uiLiquidBackgroundMagnify"] = uiLiquidBackgroundMagnify;
	cfg["uiLiquidBackgroundBrightness"] = uiLiquidBackgroundBrightness;
	cfg["uiLiquidBackgroundBlur"] = uiLiquidBackgroundBlur;
	cfg["uiLiquidBackgroundRadius"] = uiLiquidBackgroundRadius;
	cfg["uiLiquidBackgroundCustomTint"] = uiLiquidBackgroundCustomTint;
	cfg["uiLiquidTintColor"] = colorToJson(uiLiquidTintColor);
	cfg["uiLiquidBackgroundTintColor"] = colorToJson(uiLiquidBackgroundTintColor);
	cfg["uiGlassOpacity"] = uiGlassOpacity;
	cfg["uiGlassBlur"] = uiGlassBlur;
	cfg["uiScale"] = uiScale;
	cfg["uiAnimations"] = uiAnimations;
	cfg["uiAnimSpeed"] = uiAnimSpeed;
	cfg["uiBgStyle"] = uiBgStyle;
	cfg["uiBgDotsDensity"] = uiBgDotsDensity;
	cfg["uiBgIntensity"] = uiBgIntensity;
	cfg["uiLayout"] = uiLayout;
	cfg["cdWinScale"] = cdWinScale;
	cfg["cdOpacity"] = cdOpacity;
	cfg["cdColorMode"] = cdColorMode;
	cfg["cdColumns"] = cdColumns;
	cfg["cdShowDesc"] = cdShowDesc;
	cfg["cdX"] = cdX;
	cfg["cdY"] = cdY;
	cfg["cgWidthScale"] = cgWidthScale;
	cfg["cgBubbleX"] = cgBubbleX;
	cfg["cgBubbleY"] = cgBubbleY;
	cfg["cgTextScale"] = cgTextScale;
	cfg["cgRowScale"] = cgRowScale;
	cfg["cgHeaderStyle"] = cgHeaderStyle;
	cfg["cgBackdropDim"] = cgBackdropDim;
	{
		json windows = json::array();
		for (int i = 0; i < 11; i++) windows.push_back(json::array({cgWindowX[i], cgWindowY[i], cgWindowCollapsed[i]}));
		cfg["cgWindows"] = windows;
	}
	cfg["uiBgImage"] = uiBgImage;
	cfg["uiBgImageOpacity"] = uiBgImageOpacity;
	cfg["uiBgVideo"] = uiBgVideo;
	cfg["uiBgVideoOpacity"] = uiBgVideoOpacity;
	cfg["uiBgVideoVolume"] = uiBgVideoVolume;
	cfg["uiTooltips"] = uiTooltips;
	cfg["uiSkipIntro"] = uiSkipIntro;
	cfg["uiDiscordShown"] = uiDiscordShown;
	cfg["uiFavorites"] = uiFavorites;
	cfg["notifEnabled"] = notifEnabled;
	cfg["telemetry"] = telemetry;
	cfg["notifDuration"] = notifDuration;
	cfg["notifPosition"] = notifPosition;
	cfg["watermarkStyle"] = watermarkStyle;
	cfg["watermarkVersion"] = watermarkVersion;
	cfg["hudWatermarkX"] = hudWatermarkX;
	cfg["hudWatermarkY"] = hudWatermarkY;
	cfg["hudCoordsDecimals"] = hudCoordsDecimals;
	cfg["hudFpsGraph"] = hudFpsGraph;
	cfg["hudFpsGraphX"] = hudFpsGraphX;
	cfg["hudFpsGraphY"] = hudFpsGraphY;
	cfg["hudFpsGraphSeconds"] = hudFpsGraphSeconds;
	cfg["hudArrayList"] = hudArrayList;
	cfg["hudArrayListX"] = hudArrayListX;
	cfg["hudArrayListY"] = hudArrayListY;
	cfg["visualColorMode"] = visualColorMode;
	cfg["flowColorA"] = colorToJson(flowColorA);
	cfg["flowColorB"] = colorToJson(flowColorB);
	cfg["flowSpeed"] = flowSpeed;
	cfg["espBoxStyle"] = espBoxStyle;
	cfg["espThickness"] = espThickness;
	cfg["espOpacity"] = espOpacity;
	cfg["espDistanceScale"] = espDistanceScale;
	cfg["espHealthGradient"] = espHealthGradient;
	cfg["espPaletteColor"] = espPaletteColor;
	cfg["tracerThickness"] = tracerThickness;
	cfg["tracerGradient"] = tracerGradient;
	cfg["dmgSize"] = dmgSize;
	cfg["dmgDuration"] = dmgDuration;
	cfg["dmgColorMode"] = dmgColorMode;
	cfg["dmgColor"] = colorToJson(dmgColor);
	cfg["targetHud"] = targetHud;
	cfg["targetHudCompare"] = targetHudCompare;
	cfg["targetHudTotems"] = targetHudTotems;
	cfg["targetHudFollow"] = targetHudFollow;
	cfg["targetHudRange"] = targetHudRange;
	cfg["hudTargetX"] = hudTargetX;
	cfg["hudTargetY"] = hudTargetY;
	cfg["itemCounter"] = itemCounter;
	cfg["itemCounterVertical"] = itemCounterVertical;
	cfg["itemCounterHideZero"] = itemCounterHideZero;
	cfg["hudItemsX"] = hudItemsX;
	cfg["hudItemsY"] = hudItemsY;
	cfg["espPops"] = espPops;
	cfg["pearlTracker"] = pearlTracker;
	cfg["pearlPredict"] = pearlPredict;
	cfg["pearlOwner"] = pearlOwner;
	cfg["pearlColor"] = colorToJson(pearlColor);
	cfg["logSpot"] = logSpot;
	cfg["logSpotNotify"] = logSpotNotify;
	cfg["logSpotMinutes"] = logSpotMinutes;
	cfg["logSpotColor"] = colorToJson(logSpotColor);
	cfg["waypoints"] = waypoints;
	cfg["waypointDistance"] = waypointDistance;
	{
		json list = json::array();
		for (const Waypoint& w : waypointList) list.push_back(json::array({w.name, w.x, w.y, w.z, w.color[0], w.color[1], w.color[2]}));
		cfg["waypointList"] = list;
	}
	cfg["hudInfo"] = hudInfo;
	cfg["hudInfoDirection"] = hudInfoDirection;
	cfg["hudInfoBps"] = hudInfoBps;
	cfg["hudInfoX"] = hudInfoX;
	cfg["hudInfoY"] = hudInfoY;
	cfg["sessionHud"] = sessionHud;
	cfg["hudSessionX"] = hudSessionX;
	cfg["hudSessionY"] = hudSessionY;
	cfg["chunkBorders"] = chunkBorders;
	cfg["screenTint"] = screenTint;
	cfg["screenTintColor"] = json::array({screenTintColor[0], screenTintColor[1], screenTintColor[2], screenTintColor[3]});
	cfg["customText"] = customText;
	cfg["customTextValue"] = customTextValue;
	cfg["customTextSize"] = customTextSize;
	cfg["hudTextX"] = hudTextX;
	cfg["hudTextY"] = hudTextY;
	cfg["hudImage"] = hudImage;
	cfg["hudImageScale"] = hudImageScale;
	cfg["hudImageOpacity"] = hudImageOpacity;
	cfg["hudImageX"] = hudImageX;
	cfg["hudImageY"] = hudImageY;
	cfg["holeEsp"] = holeEsp;
	cfg["holeEspFill"] = holeEspFill;
	cfg["holeEspOutline"] = holeEspOutline;
	cfg["holeEspRadiusH"] = holeEspRadiusH;
	cfg["holeEspRadiusV"] = holeEspRadiusV;
	cfg["holeEspDistance"] = holeEspDistance;
	cfg["holeEspHeight"] = holeEspHeight;
	cfg["holeEspOpacity"] = holeEspOpacity;
	cfg["holeBedrockColor"] = colorToJson(holeBedrockColor);
	cfg["holeObsidianColor"] = colorToJson(holeObsidianColor);
	cfg["holeMixedColor"] = colorToJson(holeMixedColor);
	cfg["allEsp"] = allEsp;
	cfg["allEspPlayers"] = allEspPlayers;
	cfg["allEspMobs"] = allEspMobs;
	cfg["allEspItems"] = allEspItems;
	cfg["allEspXp"] = allEspXp;
	cfg["allEspCrystals"] = allEspCrystals;
	cfg["allEspTnt"] = allEspTnt;
	cfg["allEspBoats"] = allEspBoats;
	cfg["allEspMinecarts"] = allEspMinecarts;
	cfg["allEspMode"] = allEspMode;
	cfg["allEspRadius"] = allEspRadius;
	cfg["allEspYRange"] = allEspYRange;
	cfg["allEspBudget"] = allEspBudget;
	cfg["allEspMaxBoxes"] = allEspMaxBoxes;
	cfg["allEspOpacity"] = allEspOpacity;
	cfg["noRender"] = noRender;
	cfg["noRenderEntities"] = noRenderEntities;
	cfg["noRenderBlockEntities"] = noRenderBlockEntities;
	cfg["noRenderParticles"] = noRenderParticles;
	cfg["noRenderWeather"] = noRenderWeather;
	{
		std::lock_guard<std::mutex> lock(g_textMutex);
		cfg["allEspSelected"] = allEspSelected;
		cfg["allEspCustom"] = allEspCustom;
	}

	cfg["espPlatform"] = espPlatform;
	cfg["espHealth"] = espHealth;
	cfg["espDistance"] = espDistance;
	cfg["espLine"] = espLine;
	cfg["espBox"] = espBox;
	cfg["espNametag"] = espNametag;
	cfg["esp"] = esp;
	// v24: switch del KillAura, Timer, Welcomer, HUD de efectos y armadura,
	// estilo de la lista de modulos y apariencia extra
	cfg["offhandInstantPop"] = offhandInstantPop;
	cfg["kaSwitchMode"] = kaSwitchMode;
	cfg["kaRainMode"] = kaRainMode;
	cfg["kaAutoTrident"] = kaAutoTrident;
	cfg["timer"] = timer;
	cfg["timerTps"] = timerTps;
	cfg["timerMode"] = timerMode;
	cfg["timerMaxBalance"] = timerMaxBalance;
	cfg["timerResyncDamage"] = timerResyncDamage;
	cfg["welcomer"] = welcomer;
	cfg["welcomerLeave"] = welcomerLeave;
	cfg["welcomerPublic"] = welcomerPublic;
	cfg["welcomerRandom"] = welcomerRandom;
	cfg["welcomerFriendsOnly"] = welcomerFriendsOnly;
	cfg["welcomerCooldown"] = welcomerCooldown;
	cfg["alAlign"] = alAlign;
	cfg["alSort"] = alSort;
	cfg["alColorMode"] = alColorMode;
	cfg["alBarStyle"] = alBarStyle;
	cfg["alColor"] = colorToJson(alColor);
	cfg["alBgOpacity"] = alBgOpacity;
	cfg["alTextScale"] = alTextScale;
	cfg["alShadow"] = alShadow;
	cfg["alSuffix"] = alSuffix;
	cfg["alLowercase"] = alLowercase;
	cfg["alAnimate"] = alAnimate;
	cfg["alHideVisuals"] = alHideVisuals;
	cfg["alHidden"] = alHidden;
	cfg["effectsHud"] = effectsHud;
	cfg["effectsHudIcons"] = effectsHudIcons;
	cfg["effectsHudColors"] = effectsHudColors;
	cfg["effectsHudVertical"] = effectsHudVertical;
	cfg["effectsHudBlink"] = effectsHudBlink;
	cfg["effectsHudScale"] = effectsHudScale;
	cfg["hudEffectsX"] = hudEffectsX;
	cfg["hudEffectsY"] = hudEffectsY;
	cfg["armorHud"] = armorHud;
	cfg["armorHudVertical"] = armorHudVertical;
	cfg["armorHudDurability"] = armorHudDurability;
	cfg["armorHudHands"] = armorHudHands;
	cfg["armorHudScale"] = armorHudScale;
	cfg["hudArmorX"] = hudArmorX;
	cfg["hudArmorY"] = hudArmorY;
	cfg["uiRounding"] = uiRounding;
	cfg["uiHudShadow"] = uiHudShadow;
	{
		std::lock_guard<std::mutex> lock(g_textMutex);
		cfg["welcomerJoinMessages"] = welcomerJoinMessages;
		cfg["welcomerLeaveMessages"] = welcomerLeaveMessages;
		cfg["watermarkText"] = watermarkText;
	}
	cfg["cfgVersion"] = kConfigVersion;
	PanelAnimStoreConfig();
	cfg["espHealthBar"] = espHealthBar;
	cfg["espHealthColor"] = espHealthColor;
	cfg["espLineMode"] = espLineMode;
	cfg["watermark"] = watermark;
	cfg["watermarkFps"] = watermarkFps;
	cfg["watermarkTps"] = watermarkTps;
	cfg["watermarkCoords"] = watermarkCoords;
	cfg["damageIndicators"] = damageIndicators;
	cfg["noCaveVignette"] = noCaveVignette;
	cfg["noZombievillagers"] = noZombievillagers;
	cfg["noZombiepiglins"] = noZombiepiglins;
	cfg["noWolfs"] = noWolfs;
	cfg["noWanderingtraders"] = noWanderingtraders;
	cfg["noTurtles"] = noTurtles;
	cfg["noTropicalfishes"] = noTropicalfishes;
	cfg["noTadpoles"] = noTadpoles;
	cfg["noStriders"] = noStriders;
	cfg["noSquids"] = noSquids;
	cfg["noSniffers"] = noSniffers;
	cfg["noSheeps"] = noSheeps;
	cfg["noSalmons"] = noSalmons;
	cfg["noRabbits"] = noRabbits;
	cfg["noPufferfishes"] = noPufferfishes;
	cfg["noPiglins"] = noPiglins;
	cfg["noPigs"] = noPigs;
	cfg["noParrots"] = noParrots;
	cfg["noPandas"] = noPandas;
	cfg["noOcelots"] = noOcelots;
	cfg["noLlamas"] = noLlamas;
	cfg["noHappyGhasts"] = noHappyGhasts;
	cfg["noGoats"] = noGoats;
	cfg["noGlowSquids"] = noGlowSquids;
	cfg["noFrogs"] = noFrogs;
	cfg["noFoxes"] = noFoxes;
	cfg["noDolphins"] = noDolphins;
	cfg["noCows"] = noCows;
	cfg["noCopperGolems"] = noCopperGolems;
	cfg["noCods"] = noCods;
	cfg["noChickens"] = noChickens;
	cfg["noCats"] = noCats;
	cfg["noCamels"] = noCamels;
	cfg["noBees"] = noBees;
	cfg["noBats"] = noBats;
	cfg["noAxolotls"] = noAxolotls;
	cfg["noArmadillos"] = noArmadillos;
	cfg["noAllays"] = noAllays;
	cfg["noDonkeys"] = noDonkeys;
	cfg["hurtCheck"] = hurtCheck;
	cfg["antiKnockback"] = antiKnockback;
	cfg["forceCreativeFly"] = forceCreativeFly;
	cfg["xrayBarrel"] = xrayBarrel;
	cfg["xrayObsidian"] = xrayObsidian;
    cfg["xrayDiamond"] = xrayDiamond;
    cfg["xrayIron"] = xrayIron;
    cfg["xrayGold"] = xrayGold;
    cfg["xrayCoal"] = xrayCoal;
    cfg["xrayCopper"] = xrayCopper;
    cfg["xrayLapis"] = xrayLapis;
    cfg["xrayEmerald"] = xrayEmerald;
	cfg["xrayRedstone"] = xrayRedstone;
    cfg["xrayAmethyst"] = xrayAmethyst;
    cfg["xrayNetherite"] = xrayNetherite;
    cfg["xrayQuartz"] = xrayQuartz;
	cfg["noIronGolem"] = noIronGolem;
	cfg["noSnowMan"] = noSnowMan;
	cfg["noVillagers"] = noVillagers;
	cfg["noHorses"] = noHorses;
	cfg["xrayDefault"] = xrayDefault;
	cfg["maxAutoClickTick"] = maxAutoClickTick;
	cfg["autoClicker"] = autoClicker;
	cfg["noJumpDelay"] = noJumpDelay;
	cfg["strafe"] = strafe;
	cfg["damageFly"] = damageFly;
	cfg["emulateNativeAttack"] = emulateNativeAttack;
	cfg["creativeFly"] = creativeFly;
	cfg["useGeyserCooldown"] = useGeyserCooldown;
	cfg["showPaperdoll"] = showPaperdoll;
	cfg["noBlur"] = noBlur;
	cfg["noEmoteCooldown"] = noEmoteCooldown;
	cfg["antiBlind"] = antiBlind;
	cfg["hotkey_numpad_0"] = hotkey_numpad_0;
    cfg["hotkey_numpad_1"] = hotkey_numpad_1;
    cfg["hotkey_numpad_2"] = hotkey_numpad_2;
    cfg["hotkey_numpad_3"] = hotkey_numpad_3;
    cfg["hotkey_numpad_4"] = hotkey_numpad_4;
    cfg["hotkey_numpad_5"] = hotkey_numpad_5;
    cfg["hotkey_numpad_6"] = hotkey_numpad_6;
    cfg["hotkey_numpad_7"] = hotkey_numpad_7;
    cfg["hotkey_numpad_8"] = hotkey_numpad_8;
    cfg["hotkey_numpad_9"] = hotkey_numpad_9;
	cfg["hotkey_Q"] = hotkey_Q;
    cfg["hotkey_W"] = hotkey_W;
    cfg["hotkey_E"] = hotkey_E;
    cfg["hotkey_R"] = hotkey_R;
    cfg["hotkey_T"] = hotkey_T;
    cfg["hotkey_Y"] = hotkey_Y;
    cfg["hotkey_U"] = hotkey_U;
    cfg["hotkey_I"] = hotkey_I;
    cfg["hotkey_O"] = hotkey_O;
    cfg["hotkey_P"] = hotkey_P;
    cfg["hotkey_A"] = hotkey_A;
    cfg["hotkey_S"] = hotkey_S;
    cfg["hotkey_D"] = hotkey_D;
    cfg["hotkey_F"] = hotkey_F;
    cfg["hotkey_G"] = hotkey_G;
    cfg["hotkey_H"] = hotkey_H;
    cfg["hotkey_J"] = hotkey_J;
    cfg["hotkey_K"] = hotkey_K;
    cfg["hotkey_L"] = hotkey_L;
    cfg["hotkey_Z"] = hotkey_Z;
    cfg["hotkey_X"] = hotkey_X;
    cfg["hotkey_C"] = hotkey_C;
    cfg["hotkey_V"] = hotkey_V;
    cfg["hotkey_B"] = hotkey_B;
    cfg["hotkey_N"] = hotkey_N;
    cfg["hotkey_M"] = hotkey_M;
	cfg["panic"] = panic;
	cfg["fogState"] = fogState;
	cfg["botList"] = botList;
	cfg["friendList"] = friendList;
	cfg["hitBoxValue"] = hitBoxValue;
	cfg["hitBox"] = hitBox;
	cfg["derp"] = derp;
	cfg["step"] = step;
	cfg["rotationsRange"] = rotationsRange;
	cfg["antiBot"] = antiBot;
	cfg["playerNear"] = playerNear;
	cfg["offsetTextPlayerNearPosX"] = offsetTextPlayerNearPosX;
	cfg["offsetTextPlayerNearPosY"] = offsetTextPlayerNearPosY;
	cfg["hotkeyVolumeUp"] = hotkeyVolumeUp;
	cfg["hotkeyVolumeDown"] = hotkeyVolumeDown;
	cfg["hotkeyBack"] = hotkeyBack;
	cfg["antiInvis"] = antiInvis;
	cfg["auraType"] = auraType;
	cfg["deathPosition"] = deathPosition;
	cfg["targetLock"] = targetLock;
	cfg["rotations"] = rotations;
	cfg["playerDeathPosX"] = playerDeathPosX;
	cfg["playerDeathPosY"] = playerDeathPosY;
	cfg["playerDeathPosZ"] = playerDeathPosZ;
	cfg["offsetTextPosY"] = offsetTextPosY;
	cfg["offsetTextPosX"] = offsetTextPosX;
	cfg["showPosition"] = showPosition;
	cfg["antiFireball"] = antiFireball;
	cfg["ladderFly"] = ladderFly;
	cfg["maxMobAuraTick"] = maxMobAuraTick;
	cfg["mobAuraRange"] = mobAuraRange;
	cfg["mobAura"] = mobAura;
	cfg["killItems"] = killItems;
	cfg["myMaxPlayers"] = myMaxPlayers;
	cfg["alwaysSprinting"] = alwaysSprinting;
	cfg["maxKillTick"] = maxKillTick;
	cfg["swing"] = swing;
    cfg["killAura"] = killAura;
	cfg["killRange"] = killRange;
    cfg["fullBright"] = fullBright;
    cfg["fogEnable"] = fogEnable;
    cfg["fastDrop"] = fastDrop;
    cfg["iris"] = iris;
    cfg["irisNotify"] = irisSettings.notify;
    cfg["irisAutoOpen"] = irisSettings.autoOpen;
    cfg["irisHideUnknown"] = irisSettings.hideUnknown;
    cfg["irisDropDupes"] = irisSettings.dropDupes;
    cfg["irisClipboardNBT"] = irisSettings.clipboardNBT;
    cfg["irisManualNbt"] = irisManualNbt;
    cfg["irisDebug"] = irisSettings.debug;
    cfg["irisTrigger"] = irisSettings.trigger;
    cfg["irisAmount"] = irisSettings.amount;
    cfg["irisMaxCycles"] = irisSettings.maxCycles;
    cfg["irisCycleDelay"] = irisSettings.cycleDelay;
    cfg["noHurtCam"] = noHurtCam;
    cfg["noCamDist"] = noCamDist;
    cfg["noBoatRotation"] = noBoatRotation;
    cfg["noCamSleep"] = noCamSleep;
    cfg["placeCam"] = placeCam;
    cfg["unlockMarket"] = unlockMarket;
    cfg["noSlowDown"] = noSlowDown;
    cfg["fastFall"] = fastFall;
    cfg["offWaterTrigger"] = offWaterTrigger;
    cfg["offSlowdownTrigger"] = offSlowdownTrigger;
    cfg["noclip"] = noclip;
    cfg["xrayCam"] = xrayCam;
    cfg["look360"] = look360;
    cfg["clickAutoMine"] = clickAutoMine;
    cfg["fastBridge"] = fastBridge;
    cfg["blockReach"] = blockReach;
    cfg["offDrown"] = offDrown;
    cfg["enableFov"] = enableFov;
    cfg["fov"] = fov;
    cfg["speedValue"] = speedValue;
    cfg["waterSpeedValue"] = waterSpeedValue;
    cfg["lavaSpeedValue"] = lavaSpeedValue;
    cfg["jumpValue"] = jumpValue;
    cfg["gravityValue"] = gravityValue;
    cfg["gatoFly"] = gatoFly;
    cfg["bypassFly"] = bypassFly;
    cfg["flyDynamic"] = flyDynamic;
    cfg["flyAntiKick"] = flyAntiKick;
    cfg["flyHSpeed"] = flyHSpeed;
    cfg["flyVSpeed"] = flyVSpeed;
    cfg["flyGlide"] = flyGlide;
    cfg["flyHDynamic"] = flyHDynamic;
    cfg["flyVDynamic"] = flyVDynamic;
    cfg["flyKickInterval"] = flyKickInterval;
    cfg["flyKickAmount"] = flyKickAmount;
    cfg["bfInitialH"] = bfInitialH;
    cfg["bfInitialV"] = bfInitialV;
    cfg["bfInitBypH"] = bfInitBypH;
    cfg["bfInitBypV"] = bfInitBypV;
    cfg["bfFinalH"] = bfFinalH;
    cfg["bfFinalV"] = bfFinalV;
    cfg["bfFinalBypH"] = bfFinalBypH;
    cfg["bfFinalBypV"] = bfFinalBypV;
    cfg["bfGlide"] = bfGlide;
    cfg["bfReleaseDelay"] = bfReleaseDelay;
    cfg["bfDescentSpeed"] = bfDescentSpeed;
    cfg["bfDescentHorizontal"] = bfDescentHorizontal;
    cfg["bfOnlyShift"] = bfOnlyShift;
    cfg["gatoAuraX"] = gatoAuraX;
    cfg["gaxHurttime"] = gaxHurttime;
    cfg["gaxAttackMobs"] = gaxAttackMobs;
    cfg["gaxRandomizeHit"] = gaxRandomizeHit;
    cfg["gaxTargetVisualize"] = gaxTargetVisualize;
    cfg["gaxNoSwing"] = gaxNoSwing;
    cfg["gaxMoveCamera"] = gaxMoveCamera;
    cfg["gaxTargetMode"] = gaxTargetMode;
    cfg["gaxInterval"] = gaxInterval;
    cfg["gaxMultiplier"] = gaxMultiplier;
    cfg["gaxRotationMode"] = gaxRotationMode;
    cfg["gaxHitChance"] = gaxHitChance;
    cfg["gaxRange"] = gaxRange;
    cfg["gaxVertOffset"] = gaxVertOffset;
    cfg["gaxEclipseLead"] = gaxEclipseLead;
    cfg["gaxTvColor"] = json::array({gaxTvColor[0], gaxTvColor[1], gaxTvColor[2], gaxTvColor[3]});
    cfg["gaxSwitchMode"] = gaxSwitchMode;
    cfg["gaxAutoTrident"] = gaxAutoTrident;
    cfg["gaxRainMode"] = gaxRainMode;
    cfg["gaxFastTurbo"] = gaxFastTurbo;
    cfg["gaxFastLockDeg"] = gaxFastLockDeg;
    cfg["gaxAbysmMaxSpeed"] = gaxAbysmMaxSpeed;
    cfg["gaxAbysmHumanize"] = gaxAbysmHumanize;
    cfg["gaxAstralWobble"] = gaxAstralWobble;
    cfg["gaxMindExplore"] = gaxMindExplore;
    cfg["gaxMindLearn"] = gaxMindLearn;
    cfg["gaxMindTiming"] = gaxMindTiming;
    cfg["gaxMindTargeting"] = gaxMindTargeting;
    cfg["gaxMindEdgeSafe"] = gaxMindEdgeSafe;
    cfg["gaxMindMove"] = gaxMindMove;
    cfg["plus999Aura"] = plus999Aura;
    cfg["p9Hurttime"] = p9Hurttime;
    cfg["p9TargetVisualize"] = p9TargetVisualize;
    cfg["p9NoSwing"] = p9NoSwing;
    cfg["p9AutoTrident"] = p9AutoTrident;
    cfg["p9RainMode"] = p9RainMode;
    cfg["p9MoveCamera"] = p9MoveCamera;
    cfg["p9TargetMode"] = p9TargetMode;
    cfg["p9Interval"] = p9Interval;
    cfg["p9Multiplier"] = p9Multiplier;
    cfg["p9RotationMode"] = p9RotationMode;
    cfg["p9SwitchMode"] = p9SwitchMode;
    cfg["p9Range"] = p9Range;
    cfg["p9VertOffset"] = p9VertOffset;
    cfg["p9TvColor"] = json::array({p9TvColor[0], p9TvColor[1], p9TvColor[2], p9TvColor[3]});
    cfg["autoHotbar"] = autoHotbar;
    cfg["autoHotbarDelay"] = autoHotbarDelay;
    cfg["autoHotbarItems"] = std::vector<bool>(autoHotbarItems, autoHotbarItems + IM_ARRAYSIZE(autoHotbarItems));
    cfg["autoHotbarSlots"] = std::vector<int>(autoHotbarSlots, autoHotbarSlots + IM_ARRAYSIZE(autoHotbarSlots));
    cfg["viewModel"] = viewModel;
    cfg["swingSpeed"] = swingSpeed;
    cfg["swingDuration"] = swingDuration;
    for (auto& entry : {std::make_pair("vmMainPos", vmMainPos), std::make_pair("vmMainRot", vmMainRot),
                        std::make_pair("vmMainScale", vmMainScale), std::make_pair("vmOffPos", vmOffPos),
                        std::make_pair("vmOffRot", vmOffRot), std::make_pair("vmOffScale", vmOffScale)}) {
        cfg[entry.first] = json::array({entry.second[0], entry.second[1], entry.second[2]});
    }
    cfg["nametags"] = nametags;
    cfg["ntArmor"] = ntArmor;
    cfg["ntSelf"] = ntSelf;
    cfg["ntDynamic"] = ntDynamic;
    cfg["ntHealth"] = ntHealth;
    cfg["ntColoredNames"] = ntColoredNames;
    cfg["ntMode"] = ntMode;
    cfg["ntOpacity"] = ntOpacity;
    cfg["ntTextSize"] = ntTextSize;
    cfg["ntRectColor"] = json::array({ntRectColor[0], ntRectColor[1], ntRectColor[2], ntRectColor[3]});
    cfg["shulkerPreview"] = shulkerPreview;
    cfg["spTint"] = spTint;
    cfg["spPosition"] = spPosition;
    cfg["spOpacity"] = spOpacity;
    cfg["spScale"] = spScale;
    cfg["customFov"] = customFov;
    cfg["customFovValue"] = customFovValue;

    // Suite de cristales
    cfg["autoCrystal"] = autoCrystal;
    cfg["acPriority"] = acPriority;
    cfg["acWhileEating"] = acWhileEating;
    cfg["acBreak"] = acBreak;
    cfg["acInhibit"] = acInhibit;
    cfg["acBreakDelay"] = acBreakDelay;
    cfg["acBreakRange"] = acBreakRange;
    cfg["acMultitask"] = acMultitask;
    cfg["acBuildSpeed"] = acBuildSpeed;
    cfg["acPlace"] = acPlace;
    cfg["acPlaceDelay"] = acPlaceDelay;
    cfg["acPlaceRange"] = acPlaceRange;
    cfg["acPacketPlace"] = acPacketPlace;
    cfg["acPacketAttack"] = acPacketAttack;
    cfg["acProximity"] = acProximity;
    cfg["acEnemyDamage"] = acEnemyDamage;
    cfg["acSelfDamage"] = acSelfDamage;
    cfg["acSwitch"] = acSwitch;
    cfg["acAlternate"] = acAlternate;
    cfg["acMultiPlace"] = acMultiPlace;
    cfg["acIDPredict"] = acIDPredict;
    cfg["acIDDelay"] = acIDDelay;
    cfg["acKASync"] = acKASync;
    cfg["acPostDelay"] = acPostDelay;
    cfg["acRotate"] = acRotate;
    cfg["acSelf"] = acSelf;
    cfg["acRender"] = acRender;
    cfg["acSlide"] = acSlide;
    cfg["acSlideSpeed"] = acSlideSpeed;
    cfg["acDamageText"] = acDamageText;
    cfg["acFade"] = acFade;
    cfg["acFadeDuration"] = acFadeDuration;
    cfg["acFlat"] = acFlat;
    cfg["acFillColor"] = json::array({acFillColor[0], acFillColor[1], acFillColor[2], acFillColor[3]});
    cfg["acLineColor"] = json::array({acLineColor[0], acLineColor[1], acLineColor[2], acLineColor[3]});
    cfg["acTextColor"] = json::array({acTextColor[0], acTextColor[1], acTextColor[2], acTextColor[3]});

    cfg["autoCrystalX"] = autoCrystalX;
    cfg["acxPlace"] = acxPlace;
    cfg["acxPacketPlace"] = acxPacketPlace;
    cfg["acxBreak"] = acxBreak;
    cfg["acxPlaceDelay"] = acxPlaceDelay;
    cfg["acxBreakDelay"] = acxBreakDelay;
    cfg["acxEatStop"] = acxEatStop;
    cfg["acxSync"] = acxSync;
    cfg["acxSyncDelay"] = acxSyncDelay;
    cfg["acxTargetRange"] = acxTargetRange;
    cfg["acxPlaceRange"] = acxPlaceRange;
    cfg["acxBreakRange"] = acxBreakRange;
    cfg["acxProximity"] = acxProximity;
    cfg["acxEnemyDamage"] = acxEnemyDamage;
    cfg["acxSelfDamage"] = acxSelfDamage;
    cfg["acxMinDamage"] = acxMinDamage;
    cfg["acxPriority"] = acxPriority;
    cfg["acxPhase"] = acxPhase;
    cfg["acxMultitask"] = acxMultitask;
    cfg["acxJava"] = acxJava;
    cfg["acxRotate"] = acxRotate;
    cfg["acxTerrain"] = acxTerrain;
    cfg["acxPacketTerrain"] = acxPacketTerrain;
    cfg["acxAirPlace"] = acxAirPlace;
    cfg["acxBlocksPerTick"] = acxBlocksPerTick;
    cfg["acxTerrainProx"] = acxTerrainProx;
    cfg["acxTerrainDelay"] = acxTerrainDelay;
    cfg["acxSwitch"] = acxSwitch;
    cfg["acxAlternate"] = acxAlternate;
    cfg["acxPlaceCount"] = acxPlaceCount;
    cfg["acxSpread"] = acxSpread;
    cfg["acxWasteAmount"] = acxWasteAmount;
    cfg["acxSelf"] = acxSelf;
    cfg["acxIDPredict"] = acxIDPredict;
    cfg["acxIDDelay"] = acxIDDelay;
    cfg["acxIDPackets"] = acxIDPackets;
    cfg["acxIDDamage"] = acxIDDamage;
    cfg["acxDynamic"] = acxDynamic;
    cfg["acxPredictTicks"] = acxPredictTicks;
    cfg["acxVelWeight"] = acxVelWeight;
    cfg["acxIntercept"] = acxIntercept;
    cfg["acxRender"] = acxRender;
    cfg["acxLerp"] = acxLerp;
    cfg["acxSpeed"] = acxSpeed;
    cfg["acxDamageText"] = acxDamageText;
    cfg["acxFade"] = acxFade;
    cfg["acxFadeDuration"] = acxFadeDuration;
    cfg["acxFlat"] = acxFlat;
    cfg["acxFillColor"] = json::array({acxFillColor[0], acxFillColor[1], acxFillColor[2], acxFillColor[3]});
    cfg["acxLineColor"] = json::array({acxLineColor[0], acxLineColor[1], acxLineColor[2], acxLineColor[3]});
    cfg["acxTextColor"] = json::array({acxTextColor[0], acxTextColor[1], acxTextColor[2], acxTextColor[3]});

    cfg["crystalPlacer"] = crystalPlacer;
    cfg["crystalHelper"] = crystalHelper;

    cfg["antiCrystal"] = antiCrystal;
    cfg["antiCrystalReduceY"] = antiCrystalReduceY;
    cfg["antiCrystalReduceXZ"] = antiCrystalReduceXZ;
    cfg["antiCrystalHorizontal"] = antiCrystalHorizontal;
    cfg["antiCrystalMotionSpoof"] = antiCrystalMotionSpoof;
    cfg["antiCrystalFeetOnly"] = antiCrystalFeetOnly;

    cfg["selfTrap"] = selfTrap;
    cfg["selfTrapHeight"] = selfTrapHeight;
    cfg["selfTrapThickness"] = selfTrapThickness;
    cfg["selfTrapNetherite"] = selfTrapNetherite;
    cfg["selfTrapRoof"] = selfTrapRoof;
    cfg["selfTrapCorners"] = selfTrapCorners;
    cfg["selfTrapBlocksPerTick"] = selfTrapBlocksPerTick;
    cfg["selfTrapSwitch"] = selfTrapSwitch;
    cfg["surround"] = surround;
    cfg["surroundBlocksPerTick"] = surroundBlocksPerTick;
    cfg["surroundDelay"] = surroundDelay;
    cfg["surroundFloor"] = surroundFloor;
    cfg["surroundSupport"] = surroundSupport;
    cfg["surroundCorners"] = surroundCorners;
    cfg["surroundNetherite"] = surroundNetherite;
    cfg["surroundEatStop"] = surroundEatStop;
    cfg["surroundJumpDisable"] = surroundJumpDisable;
    cfg["surroundCenter"] = surroundCenter;
    cfg["surroundBreakCrystals"] = surroundBreakCrystals;
    cfg["surroundRotate"] = surroundRotate;
    cfg["surroundSwitch"] = surroundSwitch;
    cfg["surroundRender"] = surroundRender;
    cfg["surroundFade"] = surroundFade;
    cfg["surroundFillColor"] = json::array({surroundFillColor[0], surroundFillColor[1], surroundFillColor[2], surroundFillColor[3]});
    cfg["surroundLineColor"] = json::array({surroundLineColor[0], surroundLineColor[1], surroundLineColor[2], surroundLineColor[3]});
    cfg["platform"] = platform;
    cfg["platformRadius"] = platformRadius;
    cfg["platformBlocksPerTick"] = platformBlocksPerTick;
    cfg["platformDelay"] = platformDelay;
    cfg["platformSupport"] = platformSupport;
    cfg["platformProximity"] = platformProximity;
    cfg["packetMine"] = packetMine;
    cfg["pmType"] = pmType;
    cfg["pmSpeed"] = pmSpeed;
    cfg["pmRange"] = pmRange;
    cfg["pmSwitch"] = pmSwitch;
    cfg["pmDelay"] = pmDelay;
    cfg["pmContinueReset"] = pmContinueReset;
    cfg["pmContinueDelay"] = pmContinueDelay;
    cfg["pmRetryDelay"] = pmRetryDelay;
    cfg["pmMultitask"] = pmMultitask;
    cfg["pmRender"] = pmRender;
    cfg["autoTrap"] = autoTrap;
    cfg["autoTrapRange"] = autoTrapRange;
    cfg["autoTrapTargets"] = autoTrapTargets;
    cfg["autoTrapBlocksPerTick"] = autoTrapBlocksPerTick;
    cfg["autoTrapDelay"] = autoTrapDelay;
    cfg["autoTrapHeight"] = autoTrapHeight;
    cfg["autoTrapRoof"] = autoTrapRoof;
    cfg["autoTrapFloor"] = autoTrapFloor;
    cfg["autoTrapCorners"] = autoTrapCorners;
    cfg["autoTrapSupport"] = autoTrapSupport;
    cfg["autoTrapNetherite"] = autoTrapNetherite;
    cfg["autoTrapEatStop"] = autoTrapEatStop;
    cfg["autoTrapRotate"] = autoTrapRotate;
    cfg["autoTrapSwitch"] = autoTrapSwitch;
    cfg["autoTrapRender"] = autoTrapRender;
    cfg["autoTrapFade"] = autoTrapFade;
    cfg["autoTrapFillColor"] = json::array({autoTrapFillColor[0], autoTrapFillColor[1], autoTrapFillColor[2], autoTrapFillColor[3]});
    cfg["autoTrapLineColor"] = json::array({autoTrapLineColor[0], autoTrapLineColor[1], autoTrapLineColor[2], autoTrapLineColor[3]});
    cfg["autoAnchor"] = autoAnchor;
    cfg["aaTargetRange"] = aaTargetRange;
    cfg["aaPlaceRange"] = aaPlaceRange;
    cfg["aaProximity"] = aaProximity;
    cfg["aaEnemyDamage"] = aaEnemyDamage;
    cfg["aaSelfDamage"] = aaSelfDamage;
    cfg["aaPriority"] = aaPriority;
    cfg["aaDelay"] = aaDelay;
    cfg["aaSwitch"] = aaSwitch;
    cfg["aaEatStop"] = aaEatStop;
    cfg["aaRotate"] = aaRotate;
    cfg["aaRender"] = aaRender;
    cfg["aaFade"] = aaFade;
    cfg["autoBed"] = autoBed;
    cfg["abTargetRange"] = abTargetRange;
    cfg["abPlaceRange"] = abPlaceRange;
    cfg["abProximity"] = abProximity;
    cfg["abEnemyDamage"] = abEnemyDamage;
    cfg["abSelfDamage"] = abSelfDamage;
    cfg["abPriority"] = abPriority;
    cfg["abDelay"] = abDelay;
    cfg["abSwitch"] = abSwitch;
    cfg["abEatStop"] = abEatStop;
    cfg["abRotate"] = abRotate;
    cfg["abRender"] = abRender;
    cfg["abFade"] = abFade;
    cfg["autoCity"] = autoCity;
    cfg["ctRange"] = ctRange;
    cfg["ctReach"] = ctReach;
    cfg["ctMode"] = ctMode;
    cfg["ctEnclosed"] = ctEnclosed;
    cfg["ctBurrow"] = ctBurrow;
    cfg["ctEnemyDamage"] = ctEnemyDamage;
    cfg["ctSelfDamage"] = ctSelfDamage;
    cfg["ctPlaceAt"] = ctPlaceAt;
    cfg["ctHit"] = ctHit;
    cfg["ctSwitch"] = ctSwitch;
    cfg["ctEatStop"] = ctEatStop;
    cfg["ctRender"] = ctRender;
    cfg["blastFillColor"] = json::array({blastFillColor[0], blastFillColor[1], blastFillColor[2], blastFillColor[3]});
    cfg["blastLineColor"] = json::array({blastLineColor[0], blastLineColor[1], blastLineColor[2], blastLineColor[3]});
    cfg["fxSlide"] = fxSlide;
    cfg["fxSlideSpeed"] = fxSlideSpeed;
    cfg["fxText"] = fxText;
    cfg["fxPulse"] = fxPulse;
    cfg["fxShaded"] = fxShaded;
    cfg["fxShockwave"] = fxShockwave;
    cfg["fxTextColor"] = json::array({fxTextColor[0], fxTextColor[1], fxTextColor[2], fxTextColor[3]});
    cfg["pmStartColor"] = json::array({pmStartColor[0], pmStartColor[1], pmStartColor[2], pmStartColor[3]});
    cfg["pmEndColor"] = json::array({pmEndColor[0], pmEndColor[1], pmEndColor[2], pmEndColor[3]});

    cfg["crystalChams"] = crystalChams;
    cfg["crystalChamsRotateSpeed"] = crystalChamsRotateSpeed;
    cfg["crystalChamsBobSpeed"] = crystalChamsBobSpeed;
    cfg["crystalChamsBobAmount"] = crystalChamsBobAmount;
    cfg["crystalChamsScale"] = crystalChamsScale;
    cfg["crystalChamsFancy"] = crystalChamsFancy;
    cfg["crystalChamsFade"] = crystalChamsFade;
    cfg["crystalChamsFadeDuration"] = crystalChamsFadeDuration;
    cfg["crystalChamsFillColor"] = json::array({crystalChamsFillColor[0], crystalChamsFillColor[1], crystalChamsFillColor[2], crystalChamsFillColor[3]});
    cfg["crystalChamsLineColor"] = json::array({crystalChamsLineColor[0], crystalChamsLineColor[1], crystalChamsLineColor[2], crystalChamsLineColor[3]});

    cfg["charms"] = charms;
    cfg["charmsPop"] = charmsPop;
    cfg["charmsDeath"] = charmsDeath;
    cfg["charmsHit"] = charmsHit;
    cfg["charmsSelf"] = charmsSelf;
    cfg["charmsFriends"] = charmsFriends;
    cfg["charmsRainbow"] = charmsRainbow;
    cfg["charmsPopDuration"] = charmsPopDuration;
    cfg["charmsPopRise"] = charmsPopRise;
    cfg["charmsPopExpand"] = charmsPopExpand;
    cfg["charmsPopGlow"] = charmsPopGlow;
    cfg["charmsDeathMode"] = charmsDeathMode;
    cfg["charmsDeathDuration"] = charmsDeathDuration;
    cfg["charmsDeathSize"] = charmsDeathSize;
    cfg["charmsHitMode"] = charmsHitMode;
    cfg["charmsHitCount"] = charmsHitCount;
    cfg["charmsHitSize"] = charmsHitSize;
    cfg["charmsHitSpeed"] = charmsHitSpeed;
    cfg["charmsHitDuration"] = charmsHitDuration;
    cfg["charmsHitDamageOnly"] = charmsHitDamageOnly;
    cfg["charmsHitMobs"] = charmsHitMobs;
    for (auto& entry : {std::make_pair("charmsPopFill", charmsPopFill), std::make_pair("charmsPopLine", charmsPopLine),
                        std::make_pair("charmsDeathColor", charmsDeathColor), std::make_pair("charmsHitColor", charmsHitColor)}) {
        cfg[entry.first] = json::array({entry.second[0], entry.second[1], entry.second[2], entry.second[3]});
    }

    cfg["flyLookControl"] = flyLookControl;
    cfg["offhand"] = offhand;
    cfg["offhandSmart"] = offhandSmart;
    cfg["offhandSurroundOnly"] = offhandSurroundOnly;
    cfg["offhandItem"] = offhandItem;
    cfg["offhandDelay"] = offhandDelay;
    cfg["offhandSwapTotem"] = offhandSwapTotem;
    cfg["offhandSwapShield"] = offhandSwapShield;
    cfg["offhandDebug"] = offhandDebug;
    cfg["chatModule"] = chatModule;
    cfg["chatGreenText"] = chatGreenText;
    cfg["chatClientSuffix"] = chatClientSuffix;
    cfg["chatFancy"] = chatFancy;
    cfg["chatFakeName"] = chatFakeName;
    cfg["chatPrefixTag"] = chatPrefixTag;
    cfg["chatPrefixUpper"] = chatPrefixUpper;
    cfg["chatPrefixLower"] = chatPrefixLower;
    cfg["chatPrefixNums"] = chatPrefixNums;
    cfg["chatSuffixTag"] = chatSuffixTag;
    cfg["chatSuffixUpper"] = chatSuffixUpper;
    cfg["chatSuffixLower"] = chatSuffixLower;
    cfg["chatSuffixNums"] = chatSuffixNums;
    cfg["chatPrefixLength"] = chatPrefixLength;
    cfg["chatSuffixLength"] = chatSuffixLength;
    cfg["chatFakeNameValue"] = chatFakeNameValue;
    cfg["chatClientName"] = chatClientName;
    cfg["chatCustomBefore"] = chatCustomBefore;
    cfg["chatCustomAfter"] = chatCustomAfter;
    cfg["chatCustomRandom"] = chatCustomRandom;
    cfg["chatBeforePhrases"] = chatBeforePhrases;
    cfg["chatAfterPhrases"] = chatAfterPhrases;
    cfg["popCounter"] = popCounter;
    cfg["popCountSelf"] = popCountSelf;
    cfg["popCountFriends"] = popCountFriends;
    cfg["popSendPop"] = popSendPop;
    cfg["popSendDeath"] = popSendDeath;
    cfg["popRandomMessage"] = popRandomMessage;
    cfg["popMessages"] = popMessages;
    cfg["popDeathMessages"] = popDeathMessages;
    cfg["quickCommands"] = quickCommands;
    {
        json buttons = json::array();
        for (const ScreenButton& b : screenButtons) {
            json entry = json::array({b.module, b.x, b.y});
            // el estilo va como 4to elemento solo si se cambio: los botones sin
            // personalizar se siguen leyendo en builds anteriores
            if (!b.DefaultStyle()) {
                json style = json::object();
                style["label"] = b.label;
                style["scale"] = b.scale;
                style["opacity"] = b.opacity;
                style["shape"] = b.shape;
                style["customColor"] = b.customColor;
                style["color"] = json::array({b.color[0], b.color[1], b.color[2]});
                entry.push_back(style);
            }
            buttons.push_back(entry);
        }
        cfg["screenButtons"] = buttons;
    }
    cfg["screenButtonScale"] = screenButtonScale;
    cfg["screenButtonOpacity"] = screenButtonOpacity;
    cfg["screenButtonsLocked"] = screenButtonsLocked;
    cfg["fontSize"] = fontSize;
    cfg["osmtBoost"] = osmtBoost;
    cfg["enableRainbow"] = enableRainbow;
    cfg["enableRainbowWall"] = enableRainbowWall;
    cfg["xrayCaves"] = xrayCaves;
    cfg["chamsint"] = chamsint;
    cfg["inWallColor.x"] = inWallColor.x;
    cfg["inWallColor.y"] = inWallColor.y;
    cfg["inWallColor.z"] = inWallColor.z;
    cfg["visibleColor.x"] = visibleColor.x;
    cfg["visibleColor.y"] = visibleColor.y;
    cfg["visibleColor.z"] = visibleColor.z;
	MsStoreAll(cfg);  // modulos con tabla de ajustes (modsettings_gatyo.h)
}

void saveConfig(std::string path) {
	storeConfig();
	writeFile(path, cfg.dump());
}

// Lee de `cfg` hacia las variables. Las claves ausentes dejan el valor actual,
// asi que tambien sirve para aplicar un json parcial (reset por seccion).
void applyConfig() {
	uiLang = cfg.value("uiLang", uiLang);
	uiTheme = ImClamp(cfg.value("uiTheme", uiTheme), 0, 6);
	colorFromJson("uiAccent", uiAccent);
	colorFromJson("uiManualBg", uiManualBg);
	colorFromJson("uiManualPanel", uiManualPanel);
	colorFromJson("uiManualBorder", uiManualBorder);
	colorFromJson("uiManualText", uiManualText);
	colorFromJson("uiManualMuted", uiManualMuted);
	colorFromJson("uiManualSecondary", uiManualSecondary);
	colorFromJson("uiManualOff", uiManualOff);
	uiLiquidGlass = cfg.value("uiLiquidGlass", uiLiquidGlass);
	uiLiquidStyle = ImClamp(cfg.value("uiLiquidStyle", uiLiquidStyle), 0, 2);
	uiLiquidElasticity = ImClamp(cfg.value("uiLiquidElasticity", uiLiquidElasticity), 0.0f, 2.0f);
	uiLiquidShadow = ImClamp(cfg.value("uiLiquidShadow", uiLiquidShadow), 0.0f, 3.0f);
	uiLiquidLightAngle = ImClamp(cfg.value("uiLiquidLightAngle", uiLiquidLightAngle), 0.0f, 360.0f);
	uiLiquidRefractText = cfg.value("uiLiquidRefractText", uiLiquidRefractText);
	uiLiquidQuality = ImClamp(cfg.value("uiLiquidQuality", uiLiquidQuality), 0, 2);
	uiLiquidRefraction = ImClamp(cfg.value("uiLiquidRefraction", uiLiquidRefraction), 0.0f, 2.0f);
	uiLiquidBevel = ImClamp(cfg.value("uiLiquidBevel", uiLiquidBevel), 2.0f, 40.0f);
	uiLiquidDispersion = ImClamp(cfg.value("uiLiquidDispersion", uiLiquidDispersion), 0.0f, 1.0f);
	uiLiquidRim = ImClamp(cfg.value("uiLiquidRim", uiLiquidRim), 0.0f, 2.0f);
	uiLiquidTint = ImClamp(cfg.value("uiLiquidTint", uiLiquidTint), 0.0f, 1.0f);
	uiLiquidVibrancy = ImClamp(cfg.value("uiLiquidVibrancy", uiLiquidVibrancy), 0.0f, 1.0f);
	uiLiquidContrast = ImClamp(cfg.value("uiLiquidContrast", uiLiquidContrast), 0.0f, 1.0f);
	uiLiquidMagnify = ImClamp(cfg.value("uiLiquidMagnify", uiLiquidMagnify), 0.0f, 0.3f);
	uiLiquidFusion = ImClamp(cfg.value("uiLiquidFusion", uiLiquidFusion), 0.0f, 32.0f);
	uiLiquidMouseLight = cfg.value("uiLiquidMouseLight", uiLiquidMouseLight);
	uiLiquidHud = cfg.value("uiLiquidHud", uiLiquidHud);
	uiLiquidCurvature = ImClamp(cfg.value("uiLiquidCurvature", uiLiquidCurvature), 0.0f, 1.0f);
	uiLiquidBackgroundCurvature = ImClamp(cfg.value("uiLiquidBackgroundCurvature", uiLiquidBackgroundCurvature), 0.0f, 1.0f);
	uiLiquidOpacity = ImClamp(cfg.value("uiLiquidOpacity", uiLiquidOpacity), 0.0f, 1.0f);
	uiLiquidBrightness = ImClamp(cfg.value("uiLiquidBrightness", uiLiquidBrightness), 0.4f, 2.0f);
	uiLiquidBlurScale = ImClamp(cfg.value("uiLiquidBlurScale", uiLiquidBlurScale), 0.0f, 3.0f);
	uiLiquidControlRadius = ImClamp(cfg.value("uiLiquidControlRadius", uiLiquidControlRadius), 0.0f, 32.0f);
	uiLiquidSurfaceRadius = ImClamp(cfg.value("uiLiquidSurfaceRadius", uiLiquidSurfaceRadius), 0.0f, 48.0f);
	uiLiquidCustomTint = cfg.value("uiLiquidCustomTint", uiLiquidCustomTint);
	uiLiquidBackground = cfg.value("uiLiquidBackground", uiLiquidBackground);
	uiLiquidBackgroundLinked = cfg.value("uiLiquidBackgroundLinked", uiLiquidBackgroundLinked);
	uiLiquidBackgroundStyle = ImClamp(cfg.value("uiLiquidBackgroundStyle", uiLiquidBackgroundStyle), 0, 2);
	uiLiquidBackgroundOpacity = ImClamp(cfg.value("uiLiquidBackgroundOpacity", uiLiquidBackgroundOpacity), 0.0f, 1.0f);
	uiLiquidBackgroundRefraction = ImClamp(cfg.value("uiLiquidBackgroundRefraction", uiLiquidBackgroundRefraction), 0.0f, 3.0f);
	uiLiquidBackgroundBevel = ImClamp(cfg.value("uiLiquidBackgroundBevel", uiLiquidBackgroundBevel), 2.0f, 80.0f);
	uiLiquidBackgroundDispersion = ImClamp(cfg.value("uiLiquidBackgroundDispersion", uiLiquidBackgroundDispersion), 0.0f, 1.0f);
	uiLiquidBackgroundRim = ImClamp(cfg.value("uiLiquidBackgroundRim", uiLiquidBackgroundRim), 0.0f, 2.0f);
	uiLiquidBackgroundTint = ImClamp(cfg.value("uiLiquidBackgroundTint", uiLiquidBackgroundTint), 0.0f, 1.0f);
	uiLiquidBackgroundVibrancy = ImClamp(cfg.value("uiLiquidBackgroundVibrancy", uiLiquidBackgroundVibrancy), 0.0f, 1.0f);
	uiLiquidBackgroundContrast = ImClamp(cfg.value("uiLiquidBackgroundContrast", uiLiquidBackgroundContrast), 0.0f, 1.0f);
	uiLiquidBackgroundMagnify = ImClamp(cfg.value("uiLiquidBackgroundMagnify", uiLiquidBackgroundMagnify), 0.0f, 0.3f);
	uiLiquidBackgroundBrightness = ImClamp(cfg.value("uiLiquidBackgroundBrightness", uiLiquidBackgroundBrightness), 0.4f, 2.0f);
	uiLiquidBackgroundBlur = ImClamp(cfg.value("uiLiquidBackgroundBlur", uiLiquidBackgroundBlur), 0.0f, 60.0f);
	uiLiquidBackgroundRadius = ImClamp(cfg.value("uiLiquidBackgroundRadius", uiLiquidBackgroundRadius), 0.0f, 64.0f);
	uiLiquidBackgroundCustomTint = cfg.value("uiLiquidBackgroundCustomTint", uiLiquidBackgroundCustomTint);
	colorFromJson("uiLiquidTintColor", uiLiquidTintColor);
	colorFromJson("uiLiquidBackgroundTintColor", uiLiquidBackgroundTintColor);
	uiGlassOpacity = ImClamp(cfg.value("uiGlassOpacity", uiGlassOpacity), 0.3f, 1.0f);
	uiGlassBlur = cfg.value("uiGlassBlur", uiGlassBlur);
	uiScale = ImClamp(cfg.value("uiScale", uiScale), 0.8f, 1.4f);
	uiAnimations = cfg.value("uiAnimations", uiAnimations);
	uiAnimSpeed = cfg.value("uiAnimSpeed", uiAnimSpeed);
	PanelAnimApplyConfig();
	uiBgStyle = ImClamp(cfg.value("uiBgStyle", uiBgStyle), 0, 7);
	uiBgDotsDensity = cfg.value("uiBgDotsDensity", uiBgDotsDensity);
	uiBgIntensity = cfg.value("uiBgIntensity", uiBgIntensity);
	uiLayout = ImClamp(cfg.value("uiLayout", uiLayout), 0, 2);
	cdWinScale = ImClamp(cfg.value("cdWinScale", cdWinScale), 0.6f, 1.0f);
	cdOpacity = ImClamp(cfg.value("cdOpacity", cdOpacity), 0.3f, 1.0f);
	cdColorMode = ImClamp(cfg.value("cdColorMode", cdColorMode), 0, 1);
	cdColumns = ImClamp(cfg.value("cdColumns", cdColumns), 0, 2);
	cdShowDesc = cfg.value("cdShowDesc", cdShowDesc);
	cdX = cfg.value("cdX", cdX);
	cdY = cfg.value("cdY", cdY);
	cgWidthScale = ImClamp(cfg.value("cgWidthScale", cgWidthScale), 0.6f, 1.6f);
	cgBubbleX = cfg.value("cgBubbleX", cgBubbleX);
	cgBubbleY = cfg.value("cgBubbleY", cgBubbleY);
	cgTextScale = ImClamp(cfg.value("cgTextScale", cgTextScale), 0.8f, 1.4f);
	cgRowScale = ImClamp(cfg.value("cgRowScale", cgRowScale), 0.8f, 1.6f);
	cgHeaderStyle = ImClamp(cfg.value("cgHeaderStyle", cgHeaderStyle), 0, 2);
	cgBackdropDim = ImClamp(cfg.value("cgBackdropDim", cgBackdropDim), 0.0f, 0.85f);
	if (cfg.contains("cgWindows") && cfg["cgWindows"].is_array()) {
		const json& windows = cfg["cgWindows"];
		for (int i = 0; i < 11 && i < (int)windows.size(); i++) {
			const json& w = windows[i];
			if (!w.is_array() || w.size() != 3) continue;
			if (w[0].is_number()) cgWindowX[i] = w[0].get<float>();
			if (w[1].is_number()) cgWindowY[i] = w[1].get<float>();
			if (w[2].is_boolean()) cgWindowCollapsed[i] = w[2].get<bool>();
		}
	}
	uiBgImage = cfg.value("uiBgImage", uiBgImage);
	uiBgImageOpacity = cfg.value("uiBgImageOpacity", uiBgImageOpacity);
	uiBgVideo = cfg.value("uiBgVideo", uiBgVideo);
	uiBgVideoOpacity = cfg.value("uiBgVideoOpacity", uiBgVideoOpacity);
	uiBgVideoVolume = cfg.value("uiBgVideoVolume", uiBgVideoVolume);
	uiTooltips = cfg.value("uiTooltips", uiTooltips);
	uiSkipIntro = cfg.value("uiSkipIntro", uiSkipIntro);
	uiDiscordShown = cfg.value("uiDiscordShown", uiDiscordShown);
	uiFavorites = cfg.value("uiFavorites", uiFavorites);
	notifEnabled = cfg.value("notifEnabled", notifEnabled);
	telemetry = cfg.value("telemetry", telemetry);
	notifDuration = cfg.value("notifDuration", notifDuration);
	notifPosition = cfg.value("notifPosition", notifPosition);
	watermarkStyle = cfg.value("watermarkStyle", watermarkStyle);
	watermarkVersion = cfg.value("watermarkVersion", watermarkVersion);
	hudWatermarkX = cfg.value("hudWatermarkX", hudWatermarkX);
	hudWatermarkY = cfg.value("hudWatermarkY", hudWatermarkY);
	hudCoordsDecimals = cfg.value("hudCoordsDecimals", hudCoordsDecimals);
	hudFpsGraph = cfg.value("hudFpsGraph", hudFpsGraph);
	hudFpsGraphX = cfg.value("hudFpsGraphX", hudFpsGraphX);
	hudFpsGraphY = cfg.value("hudFpsGraphY", hudFpsGraphY);
	hudFpsGraphSeconds = cfg.value("hudFpsGraphSeconds", hudFpsGraphSeconds);
	hudArrayList = cfg.value("hudArrayList", hudArrayList);
	hudArrayListX = cfg.value("hudArrayListX", hudArrayListX);
	hudArrayListY = cfg.value("hudArrayListY", hudArrayListY);
	visualColorMode = cfg.value("visualColorMode", visualColorMode);
	colorFromJson("flowColorA", flowColorA);
	colorFromJson("flowColorB", flowColorB);
	flowSpeed = cfg.value("flowSpeed", flowSpeed);
	espBoxStyle = cfg.value("espBoxStyle", espBoxStyle);
	espThickness = cfg.value("espThickness", espThickness);
	espOpacity = cfg.value("espOpacity", espOpacity);
	espDistanceScale = cfg.value("espDistanceScale", espDistanceScale);
	espHealthGradient = cfg.value("espHealthGradient", espHealthGradient);
	espPaletteColor = cfg.value("espPaletteColor", espPaletteColor);
	tracerThickness = cfg.value("tracerThickness", tracerThickness);
	tracerGradient = cfg.value("tracerGradient", tracerGradient);
	dmgSize = cfg.value("dmgSize", dmgSize);
	dmgDuration = cfg.value("dmgDuration", dmgDuration);
	dmgColorMode = cfg.value("dmgColorMode", dmgColorMode);
	colorFromJson("dmgColor", dmgColor);
	targetHud = cfg.value("targetHud", targetHud);
	targetHudCompare = cfg.value("targetHudCompare", targetHudCompare);
	targetHudTotems = cfg.value("targetHudTotems", targetHudTotems);
	targetHudFollow = cfg.value("targetHudFollow", targetHudFollow);
	targetHudRange = ImClamp(cfg.value("targetHudRange", targetHudRange), 3.0f, 30.0f);
	hudTargetX = cfg.value("hudTargetX", hudTargetX);
	hudTargetY = cfg.value("hudTargetY", hudTargetY);
	itemCounter = cfg.value("itemCounter", itemCounter);
	itemCounterVertical = cfg.value("itemCounterVertical", itemCounterVertical);
	itemCounterHideZero = cfg.value("itemCounterHideZero", itemCounterHideZero);
	hudItemsX = cfg.value("hudItemsX", hudItemsX);
	hudItemsY = cfg.value("hudItemsY", hudItemsY);
	espPops = cfg.value("espPops", espPops);
	pearlTracker = cfg.value("pearlTracker", pearlTracker);
	pearlPredict = cfg.value("pearlPredict", pearlPredict);
	pearlOwner = cfg.value("pearlOwner", pearlOwner);
	colorFromJson("pearlColor", pearlColor);
	logSpot = cfg.value("logSpot", logSpot);
	logSpotNotify = cfg.value("logSpotNotify", logSpotNotify);
	logSpotMinutes = ImClamp(cfg.value("logSpotMinutes", logSpotMinutes), 1, 60);
	colorFromJson("logSpotColor", logSpotColor);
	waypoints = cfg.value("waypoints", waypoints);
	waypointDistance = cfg.value("waypointDistance", waypointDistance);
	if (cfg.contains("waypointList") && cfg["waypointList"].is_array()) {
		waypointList.clear();
		for (const json& w : cfg["waypointList"]) {
			if (!w.is_array() || w.size() != 7 || !w[0].is_string()) continue;
			bool numbers = true;
			for (int i = 1; i < 7; i++) numbers = numbers && w[i].is_number();
			if (!numbers) continue;
			Waypoint point;
			point.name = w[0].get<std::string>();
			point.x = w[1].get<float>();
			point.y = w[2].get<float>();
			point.z = w[3].get<float>();
			for (int i = 0; i < 3; i++) point.color[i] = ImClamp(w[4 + i].get<float>(), 0.0f, 1.0f);
			waypointList.push_back(point);
		}
	}
	hudInfo = cfg.value("hudInfo", hudInfo);
	hudInfoDirection = cfg.value("hudInfoDirection", hudInfoDirection);
	hudInfoBps = cfg.value("hudInfoBps", hudInfoBps);
	hudInfoX = cfg.value("hudInfoX", hudInfoX);
	hudInfoY = cfg.value("hudInfoY", hudInfoY);
	sessionHud = cfg.value("sessionHud", sessionHud);
	hudSessionX = cfg.value("hudSessionX", hudSessionX);
	hudSessionY = cfg.value("hudSessionY", hudSessionY);
	chunkBorders = cfg.value("chunkBorders", chunkBorders);
	screenTint = cfg.value("screenTint", screenTint);
	if (cfg.contains("screenTintColor") && cfg["screenTintColor"].is_array() && cfg["screenTintColor"].size() == 4) {
		for (int i = 0; i < 4; i++) {
			if (cfg["screenTintColor"][i].is_number()) screenTintColor[i] = ImClamp(cfg["screenTintColor"][i].get<float>(), 0.0f, 1.0f);
		}
	}
	customText = cfg.value("customText", customText);
	if (cfg.contains("customTextValue") && cfg["customTextValue"].is_string()) customTextValue = cfg["customTextValue"].get<std::string>();
	customTextSize = ImClamp(cfg.value("customTextSize", customTextSize), 0.5f, 3.0f);
	hudTextX = cfg.value("hudTextX", hudTextX);
	hudTextY = cfg.value("hudTextY", hudTextY);
	hudImage = cfg.value("hudImage", hudImage);
	hudImageScale = ImClamp(cfg.value("hudImageScale", hudImageScale), 0.1f, 4.0f);
	hudImageOpacity = ImClamp(cfg.value("hudImageOpacity", hudImageOpacity), 0.05f, 1.0f);
	hudImageX = cfg.value("hudImageX", hudImageX);
	hudImageY = cfg.value("hudImageY", hudImageY);
	holeEsp = cfg.value("holeEsp", holeEsp);
	holeEspFill = cfg.value("holeEspFill", holeEspFill);
	holeEspOutline = cfg.value("holeEspOutline", holeEspOutline);
	holeEspRadiusH = ImClamp(cfg.value("holeEspRadiusH", holeEspRadiusH), 1, 20);
	holeEspRadiusV = ImClamp(cfg.value("holeEspRadiusV", holeEspRadiusV), 1, 10);
	holeEspDistance = ImClamp(cfg.value("holeEspDistance", holeEspDistance), 10, 100);
	holeEspHeight = ImClamp(cfg.value("holeEspHeight", holeEspHeight), 0.05f, 1.0f);
	holeEspOpacity = ImClamp(cfg.value("holeEspOpacity", holeEspOpacity), 0.05f, 1.0f);
	colorFromJson("holeBedrockColor", holeBedrockColor);
	colorFromJson("holeObsidianColor", holeObsidianColor);
	colorFromJson("holeMixedColor", holeMixedColor);
	allEsp = cfg.value("allEsp", allEsp);
	allEspPlayers = cfg.value("allEspPlayers", allEspPlayers);
	allEspMobs = cfg.value("allEspMobs", allEspMobs);
	allEspItems = cfg.value("allEspItems", allEspItems);
	allEspXp = cfg.value("allEspXp", allEspXp);
	allEspCrystals = cfg.value("allEspCrystals", allEspCrystals);
	allEspTnt = cfg.value("allEspTnt", allEspTnt);
	allEspBoats = cfg.value("allEspBoats", allEspBoats);
	allEspMinecarts = cfg.value("allEspMinecarts", allEspMinecarts);
	allEspMode = ImClamp(cfg.value("allEspMode", allEspMode), 0, 2);
	allEspRadius = ImClamp(cfg.value("allEspRadius", allEspRadius), 16, 128);
	allEspYRange = ImClamp(cfg.value("allEspYRange", allEspYRange), 8, 128);
	allEspBudget = ImClamp(cfg.value("allEspBudget", allEspBudget), 1024, 32768);
	allEspMaxBoxes = ImClamp(cfg.value("allEspMaxBoxes", allEspMaxBoxes), 50, 2000);
	allEspOpacity = ImClamp(cfg.value("allEspOpacity", allEspOpacity), 0.0f, 1.0f);
	noRender = cfg.value("noRender", noRender);
	noRenderEntities = cfg.value("noRenderEntities", noRenderEntities);
	noRenderBlockEntities = cfg.value("noRenderBlockEntities", noRenderBlockEntities);
	noRenderParticles = cfg.value("noRenderParticles", noRenderParticles);
	noRenderWeather = cfg.value("noRenderWeather", noRenderWeather);
	{
		std::lock_guard<std::mutex> lock(g_textMutex);
		if (cfg.contains("allEspSelected") && cfg["allEspSelected"].is_array()) {
			allEspSelected.clear();
			for (const json& id : cfg["allEspSelected"]) {
				if (id.is_string()) allEspSelected.push_back(id.get<std::string>());
			}
		}
		if (cfg.contains("allEspCustom") && cfg["allEspCustom"].is_string()) allEspCustom = cfg["allEspCustom"].get<std::string>();
	}

	espPlatform = cfg.value("espPlatform", espPlatform);
	espHealth = cfg.value("espHealth", espHealth);
	espDistance = cfg.value("espDistance", espDistance);
	espLine = cfg.value("espLine", espLine);
	espBox = cfg.value("espBox", espBox);
	espNametag = cfg.value("espNametag", espNametag);
	esp = cfg.value("esp", esp);
	espHealthBar = cfg.value("espHealthBar", espHealthBar);
	espHealthColor = cfg.value("espHealthColor", espHealthColor);
	espLineMode = cfg.value("espLineMode", espLineMode);
	watermark = cfg.value("watermark", watermark);
	watermarkFps = cfg.value("watermarkFps", watermarkFps);
	watermarkTps = cfg.value("watermarkTps", watermarkTps);
	watermarkCoords = cfg.value("watermarkCoords", watermarkCoords);
	damageIndicators = cfg.value("damageIndicators", damageIndicators);
	noCaveVignette = cfg.value("noCaveVignette", noCaveVignette);
	noZombievillagers = cfg.value("noZombievillagers", noZombievillagers);
	noZombiepiglins = cfg.value("noZombiepiglins", noZombiepiglins);
	noWolfs = cfg.value("noWolfs", noWolfs);
	noWanderingtraders = cfg.value("noWanderingtraders", noWanderingtraders);
	noTurtles = cfg.value("noTurtles", noTurtles);
	noTropicalfishes = cfg.value("noTropicalfishes", noTropicalfishes);
	noTadpoles = cfg.value("noTadpoles", noTadpoles);
	noStriders = cfg.value("noStriders", noStriders);
	noSquids = cfg.value("noSquids", noSquids);
	noSniffers = cfg.value("noSniffers", noSniffers);
	noSheeps = cfg.value("noSheeps", noSheeps);
	noSalmons = cfg.value("noSalmons", noSalmons);
	noRabbits = cfg.value("noRabbits", noRabbits);
	noPufferfishes = cfg.value("noPufferfishes", noPufferfishes);
	noPiglins = cfg.value("noPiglins", noPiglins);
	noPigs = cfg.value("noPigs", noPigs);
	noParrots = cfg.value("noParrots", noParrots);
	noPandas = cfg.value("noPandas", noPandas);
	noOcelots = cfg.value("noOcelots", noOcelots);
	noLlamas = cfg.value("noLlamas", noLlamas);
	noHappyGhasts = cfg.value("noHappyGhasts", noHappyGhasts);
	noGoats = cfg.value("noGoats", noGoats);
	noGlowSquids = cfg.value("noGlowSquids", noGlowSquids);
	noFrogs = cfg.value("noFrogs", noFrogs);
	noFoxes = cfg.value("noFoxes", noFoxes);
	noDolphins = cfg.value("noDolphins", noDolphins);
	noCows = cfg.value("noCows", noCows);
	noCopperGolems = cfg.value("noCopperGolems", noCopperGolems);
	noCods = cfg.value("noCods", noCods);
	noChickens = cfg.value("noChickens", noChickens);
	noCats = cfg.value("noCats", noCats);
	noCamels = cfg.value("noCamels", noCamels);
	noBees = cfg.value("noBees", noBees);
	noBats = cfg.value("noBats", noBats);
	noAxolotls = cfg.value("noAxolotls", noAxolotls);
	noArmadillos = cfg.value("noArmadillos", noArmadillos);
	noAllays = cfg.value("noAllays", noAllays);
	noDonkeys = cfg.value("noDonkeys", noDonkeys);
	hurtCheck = cfg.value("hurtCheck", hurtCheck);
	antiKnockback = cfg.value("antiKnockback", antiKnockback);
	forceCreativeFly = cfg.value("forceCreativeFly", forceCreativeFly);
	xrayBarrel = cfg.value("xrayBarrel", xrayBarrel);
    xrayObsidian = cfg.value("xrayObsidian", xrayObsidian);
	xrayDiamond = cfg.value("xrayDiamond", xrayDiamond);
    xrayIron = cfg.value("xrayIron", xrayIron);
    xrayGold = cfg.value("xrayGold", xrayGold);
    xrayCoal = cfg.value("xrayCoal", xrayCoal);
    xrayCopper = cfg.value("xrayCopper", xrayCopper);
    xrayLapis = cfg.value("xrayLapis", xrayLapis);
    xrayEmerald = cfg.value("xrayEmerald", xrayEmerald);
    xrayRedstone = cfg.value("xrayRedstone", xrayRedstone);
    xrayAmethyst = cfg.value("xrayAmethyst", xrayAmethyst);
    xrayNetherite = cfg.value("xrayNetherite", xrayNetherite);
    xrayQuartz = cfg.value("xrayQuartz", xrayQuartz);
	noIronGolem = cfg.value("noIronGolem", noIronGolem);
	noSnowMan = cfg.value("noSnowMan", noSnowMan);
	noVillagers = cfg.value("noVillagers", noVillagers);
	noHorses = cfg.value("noHorses", noHorses);
	xrayDefault = cfg.value("xrayDefault", xrayDefault);
	maxAutoClickTick = cfg.value("maxAutoClickTick", maxAutoClickTick);
	autoClicker = cfg.value("autoClicker", autoClicker);
	noJumpDelay = cfg.value("noJumpDelay", noJumpDelay);
	strafe = cfg.value("strafe", strafe);
	damageFly = cfg.value("damageFly", damageFly);
	emulateNativeAttack = cfg.value("emulateNativeAttack", emulateNativeAttack);
	creativeFly = cfg.value("creativeFly", creativeFly);
	useGeyserCooldown = cfg.value("useGeyserCooldown", useGeyserCooldown);
	showPaperdoll = cfg.value("showPaperdoll", showPaperdoll);
	noBlur = cfg.value("noBlur", noBlur);
	noEmoteCooldown = cfg.value("noEmoteCooldown", noEmoteCooldown);
	antiBlind = cfg.value("antiBlind", antiBlind);
	hotkey_numpad_0 = cfg.value("hotkey_numpad_0", hotkey_numpad_0);
    hotkey_numpad_1 = cfg.value("hotkey_numpad_1", hotkey_numpad_1);
    hotkey_numpad_2 = cfg.value("hotkey_numpad_2", hotkey_numpad_2);
    hotkey_numpad_3 = cfg.value("hotkey_numpad_3", hotkey_numpad_3);
    hotkey_numpad_4 = cfg.value("hotkey_numpad_4", hotkey_numpad_4);
    hotkey_numpad_5 = cfg.value("hotkey_numpad_5", hotkey_numpad_5);
    hotkey_numpad_6 = cfg.value("hotkey_numpad_6", hotkey_numpad_6);
    hotkey_numpad_7 = cfg.value("hotkey_numpad_7", hotkey_numpad_7);
    hotkey_numpad_8 = cfg.value("hotkey_numpad_8", hotkey_numpad_8);
    hotkey_numpad_9 = cfg.value("hotkey_numpad_9", hotkey_numpad_9);
	hotkey_Q = cfg.value("hotkey_Q", hotkey_Q);
    hotkey_W = cfg.value("hotkey_W", hotkey_W);
    hotkey_E = cfg.value("hotkey_E", hotkey_E);
    hotkey_R = cfg.value("hotkey_R", hotkey_R);
    hotkey_T = cfg.value("hotkey_T", hotkey_T);
    hotkey_Y = cfg.value("hotkey_Y", hotkey_Y);
    hotkey_U = cfg.value("hotkey_U", hotkey_U);
    hotkey_I = cfg.value("hotkey_I", hotkey_I);
    hotkey_O = cfg.value("hotkey_O", hotkey_O);
    hotkey_P = cfg.value("hotkey_P", hotkey_P);
    hotkey_A = cfg.value("hotkey_A", hotkey_A);
    hotkey_S = cfg.value("hotkey_S", hotkey_S);
    hotkey_D = cfg.value("hotkey_D", hotkey_D);
    hotkey_F = cfg.value("hotkey_F", hotkey_F);
    hotkey_G = cfg.value("hotkey_G", hotkey_G);
    hotkey_H = cfg.value("hotkey_H", hotkey_H);
    hotkey_J = cfg.value("hotkey_J", hotkey_J);
    hotkey_K = cfg.value("hotkey_K", hotkey_K);
    hotkey_L = cfg.value("hotkey_L", hotkey_L);
    hotkey_Z = cfg.value("hotkey_Z", hotkey_Z);
    hotkey_X = cfg.value("hotkey_X", hotkey_X);
    hotkey_C = cfg.value("hotkey_C", hotkey_C);
    hotkey_V = cfg.value("hotkey_V", hotkey_V);
    hotkey_B = cfg.value("hotkey_B", hotkey_B);
    hotkey_N = cfg.value("hotkey_N", hotkey_N);
    hotkey_M = cfg.value("hotkey_M", hotkey_M);
	panic = cfg.value("panic", panic);
	fogState = cfg.value("fogState", fogState);
	botList = cfg.value("botList", botList);
	friendList = cfg.value("friendList", friendList);
	hitBoxValue = cfg.value("hitBoxValue", hitBoxValue);
	hitBox = cfg.value("hitBox", hitBox);
	derp = cfg.value("derp", derp);
	step = cfg.value("step", step);
	rotationsRange = cfg.value("rotationsRange", rotationsRange);
	antiBot = cfg.value("antiBot", antiBot);
	playerNear = cfg.value("playerNear", playerNear);
	offsetTextPlayerNearPosX = cfg.value("offsetTextPlayerNearPosX", offsetTextPlayerNearPosX);
	offsetTextPlayerNearPosY = cfg.value("offsetTextPlayerNearPosY", offsetTextPlayerNearPosY);
	hotkeyVolumeUp = cfg.value("hotkeyVolumeUp", hotkeyVolumeUp);
	hotkeyVolumeDown = cfg.value("hotkeyVolumeDown", hotkeyVolumeDown);
	hotkeyBack = cfg.value("hotkeyBack", hotkeyBack);
	antiInvis = cfg.value("antiInvis", antiInvis);
	auraType = cfg.value("auraType", auraType);
	deathPosition = cfg.value("deathPosition", deathPosition);
	targetLock = cfg.value("targetLock", targetLock);
	rotations = cfg.value("rotations", rotations);
	playerDeathPosX = cfg.value("playerDeathPosX", playerDeathPosX);
	playerDeathPosY = cfg.value("playerDeathPosY", playerDeathPosY);
	playerDeathPosZ = cfg.value("playerDeathPosZ", playerDeathPosZ);
	offsetTextPosY = cfg.value("offsetTextPosY", offsetTextPosY);
	offsetTextPosX = cfg.value("offsetTextPosX", offsetTextPosX);
	showPosition = cfg.value("showPosition", showPosition);
	antiFireball = cfg.value("antiFireball", antiFireball);
	ladderFly = cfg.value("ladderFly", ladderFly);
	maxMobAuraTick = cfg.value("maxMobAuraTick", maxMobAuraTick);
	mobAuraRange = cfg.value("mobAuraRange", mobAuraRange);
	mobAura = cfg.value("mobAura", mobAura);
	killItems = cfg.value("killItems", killItems);
	myMaxPlayers = cfg.value("myMaxPlayers", myMaxPlayers);
	alwaysSprinting = cfg.value("alwaysSprinting", alwaysSprinting);
	maxKillTick = cfg.value("maxKillTick", maxKillTick);
	swing = cfg.value("swing", swing);
    killAura = cfg.value("killAura", killAura);
	killRange = cfg.value("killRange", killRange);
    fullBright = cfg.value("fullBright", fullBright);
    fogEnable = cfg.value("fogEnable", fogEnable);
    fastDrop = cfg.value("fastDrop", fastDrop);
    iris = cfg.value("iris", iris);
    irisSettings.notify = cfg.value("irisNotify", irisSettings.notify);
    irisSettings.autoOpen = cfg.value("irisAutoOpen", irisSettings.autoOpen);
    irisSettings.hideUnknown = cfg.value("irisHideUnknown", irisSettings.hideUnknown);
    irisSettings.dropDupes = cfg.value("irisDropDupes", irisSettings.dropDupes);
    irisSettings.clipboardNBT = cfg.value("irisClipboardNBT", irisSettings.clipboardNBT);
    irisManualNbt = cfg.value("irisManualNbt", irisManualNbt);
    irisSettings.debug = cfg.value("irisDebug", irisSettings.debug);
    irisSettings.trigger = cfg.value("irisTrigger", irisSettings.trigger);
    irisSettings.amount = cfg.value("irisAmount", irisSettings.amount);
    irisSettings.maxCycles = cfg.value("irisMaxCycles", irisSettings.maxCycles);
    irisSettings.cycleDelay = cfg.value("irisCycleDelay", irisSettings.cycleDelay);
    irisSettings.clamp();
    noHurtCam = cfg.value("noHurtCam", noHurtCam);
    noCamDist = cfg.value("noCamDist", noCamDist);
    noBoatRotation = cfg.value("noBoatRotation", noBoatRotation);
    noCamSleep = cfg.value("noCamSleep", noCamSleep);
    placeCam = cfg.value("placeCam", placeCam);
    unlockMarket = cfg.value("unlockMarket", unlockMarket);
    noSlowDown = cfg.value("noSlowDown", noSlowDown);
    fastFall = cfg.value("fastFall", fastFall);
    offWaterTrigger = cfg.value("offWaterTrigger", offWaterTrigger);
    offSlowdownTrigger = cfg.value("offSlowdownTrigger", offSlowdownTrigger);
    noclip = cfg.value("noclip", noclip);
    xrayCam = cfg.value("xrayCam", xrayCam);
    look360 = cfg.value("look360", look360);
    clickAutoMine = cfg.value("clickAutoMine", clickAutoMine);
    fastBridge = cfg.value("fastBridge", fastBridge);
    blockReach = cfg.value("blockReach", blockReach);
    offDrown = cfg.value("offDrown", offDrown);
    enableFov = cfg.value("enableFov", enableFov);
    fov = cfg.value("fov", fov);
    speedValue = cfg.value("speedValue", speedValue);
    waterSpeedValue = cfg.value("waterSpeedValue", waterSpeedValue);
    lavaSpeedValue = cfg.value("lavaSpeedValue", lavaSpeedValue);
    jumpValue = cfg.value("jumpValue", jumpValue);
    gravityValue = cfg.value("gravityValue", gravityValue);
    gatoFly = cfg.value("gatoFly", gatoFly);
    bypassFly = cfg.value("bypassFly", bypassFly);
    flyDynamic = cfg.value("flyDynamic", flyDynamic);
    flyAntiKick = cfg.value("flyAntiKick", flyAntiKick);
    flyHSpeed = ImClamp(cfg.value("flyHSpeed", flyHSpeed), 0.2f, 3.0f);
    flyVSpeed = ImClamp(cfg.value("flyVSpeed", flyVSpeed), 0.2f, 3.0f);
    flyGlide = ImClamp(cfg.value("flyGlide", flyGlide), -0.15f, 0.0f);
    flyHDynamic = ImClamp(cfg.value("flyHDynamic", flyHDynamic), 0.5f, 2.0f);
    flyVDynamic = ImClamp(cfg.value("flyVDynamic", flyVDynamic), 0.5f, 2.0f);
    flyKickInterval = ImClamp(cfg.value("flyKickInterval", flyKickInterval), 0.5f, 3.0f);
    flyKickAmount = ImClamp(cfg.value("flyKickAmount", flyKickAmount), 0.01f, 0.3f);
    bfInitialH = ImClamp(cfg.value("bfInitialH", bfInitialH), 0.1f, 3.0f);
    bfInitialV = ImClamp(cfg.value("bfInitialV", bfInitialV), 0.1f, 3.0f);
    bfInitBypH = ImClamp(cfg.value("bfInitBypH", bfInitBypH), 0.1f, 3.0f);
    bfInitBypV = ImClamp(cfg.value("bfInitBypV", bfInitBypV), 0.1f, 3.0f);
    bfFinalH = ImClamp(cfg.value("bfFinalH", bfFinalH), 0.1f, 3.0f);
    bfFinalV = ImClamp(cfg.value("bfFinalV", bfFinalV), 0.1f, 3.0f);
    bfFinalBypH = ImClamp(cfg.value("bfFinalBypH", bfFinalBypH), 0.1f, 3.0f);
    bfFinalBypV = ImClamp(cfg.value("bfFinalBypV", bfFinalBypV), 0.1f, 3.0f);
    bfGlide = ImClamp(cfg.value("bfGlide", bfGlide), -0.2f, 0.2f);
    bfReleaseDelay = ImClamp(cfg.value("bfReleaseDelay", bfReleaseDelay), 0.0f, 0.5f);
    bfDescentSpeed = ImClamp(cfg.value("bfDescentSpeed", bfDescentSpeed), 0.1f, 5.0f);
    bfDescentHorizontal = ImClamp(cfg.value("bfDescentHorizontal", bfDescentHorizontal), 0.0f, 3.0f);
    bfOnlyShift = ImClamp(cfg.value("bfOnlyShift", bfOnlyShift), 0.0f, 5.0f);
    gatoAuraX = cfg.value("gatoAuraX", gatoAuraX);
    gaxHurttime = cfg.value("gaxHurttime", gaxHurttime);
    gaxAttackMobs = cfg.value("gaxAttackMobs", gaxAttackMobs);
    gaxRandomizeHit = cfg.value("gaxRandomizeHit", gaxRandomizeHit);
    gaxTargetVisualize = cfg.value("gaxTargetVisualize", gaxTargetVisualize);
    gaxNoSwing = cfg.value("gaxNoSwing", gaxNoSwing);
    gaxMoveCamera = cfg.value("gaxMoveCamera", gaxMoveCamera);
    gaxTargetMode = ImClamp(cfg.value("gaxTargetMode", gaxTargetMode), 0, 1);
    gaxInterval = ImClamp(cfg.value("gaxInterval", gaxInterval), 0, 20);
    gaxMultiplier = ImClamp(cfg.value("gaxMultiplier", gaxMultiplier), 1, 20);
    gaxRotationMode = ImClamp(cfg.value("gaxRotationMode", gaxRotationMode), 0, 23);  // GAX_ROT_COUNT - 1
    gaxHitChance = ImClamp(cfg.value("gaxHitChance", gaxHitChance), 1, 100);
    gaxRange = ImClamp(cfg.value("gaxRange", gaxRange), 2.0f, 150.0f);
    gaxVertOffset = ImClamp(cfg.value("gaxVertOffset", gaxVertOffset), -1.0f, 1.0f);
    gaxEclipseLead = ImClamp(cfg.value("gaxEclipseLead", gaxEclipseLead), 0.0f, 4.0f);
    if (cfg.contains("gaxTvColor") && cfg["gaxTvColor"].is_array() && cfg["gaxTvColor"].size() == 4) {
        for (int i = 0; i < 4; i++) {
            if (cfg["gaxTvColor"][i].is_number()) gaxTvColor[i] = ImClamp(cfg["gaxTvColor"][i].get<float>(), 0.0f, 1.0f);
        }
    }
    gaxSwitchMode = ImClamp(cfg.value("gaxSwitchMode", gaxSwitchMode), 0, 2);
    gaxAutoTrident = cfg.value("gaxAutoTrident", gaxAutoTrident);
    gaxRainMode = cfg.value("gaxRainMode", gaxRainMode);
    gaxFastTurbo = ImClamp(cfg.value("gaxFastTurbo", gaxFastTurbo), 0.1f, 2.0f);
    gaxFastLockDeg = ImClamp(cfg.value("gaxFastLockDeg", gaxFastLockDeg), 0.0f, 15.0f);
    gaxAbysmMaxSpeed = ImClamp(cfg.value("gaxAbysmMaxSpeed", gaxAbysmMaxSpeed), 5.0f, 180.0f);
    gaxAbysmHumanize = ImClamp(cfg.value("gaxAbysmHumanize", gaxAbysmHumanize), 0.0f, 5.0f);
    gaxAstralWobble = cfg.value("gaxAstralWobble", gaxAstralWobble);
    gaxMindExplore = ImClamp(cfg.value("gaxMindExplore", gaxMindExplore), 0.0f, 30.0f);
    gaxMindLearn = cfg.value("gaxMindLearn", gaxMindLearn);
    gaxMindTiming = cfg.value("gaxMindTiming", gaxMindTiming);
    gaxMindTargeting = cfg.value("gaxMindTargeting", gaxMindTargeting);
    gaxMindEdgeSafe = cfg.value("gaxMindEdgeSafe", gaxMindEdgeSafe);
    gaxMindMove = ImClamp(cfg.value("gaxMindMove", gaxMindMove), 0, 2);
    plus999Aura = cfg.value("plus999Aura", plus999Aura);
    p9Hurttime = cfg.value("p9Hurttime", p9Hurttime);
    p9TargetVisualize = cfg.value("p9TargetVisualize", p9TargetVisualize);
    p9NoSwing = cfg.value("p9NoSwing", p9NoSwing);
    p9AutoTrident = cfg.value("p9AutoTrident", p9AutoTrident);
    p9RainMode = cfg.value("p9RainMode", p9RainMode);
    p9MoveCamera = cfg.value("p9MoveCamera", p9MoveCamera);
    p9TargetMode = ImClamp(cfg.value("p9TargetMode", p9TargetMode), 0, 1);
    p9Interval = ImClamp(cfg.value("p9Interval", p9Interval), 0, 20);
    p9Multiplier = ImClamp(cfg.value("p9Multiplier", p9Multiplier), 1, 20);
    p9RotationMode = ImClamp(cfg.value("p9RotationMode", p9RotationMode), 0, 11);
    p9SwitchMode = ImClamp(cfg.value("p9SwitchMode", p9SwitchMode), 0, 2);
    p9Range = ImClamp(cfg.value("p9Range", p9Range), 2.0f, 150.0f);
    p9VertOffset = ImClamp(cfg.value("p9VertOffset", p9VertOffset), -1.0f, 1.0f);
    autoHotbar = cfg.value("autoHotbar", autoHotbar);
    autoHotbarDelay = ImClamp(cfg.value("autoHotbarDelay", autoHotbarDelay), 0, 20);
    if (cfg.contains("autoHotbarItems") && cfg["autoHotbarItems"].is_array()) {
        for (int i = 0; i < IM_ARRAYSIZE(autoHotbarItems) && i < (int)cfg["autoHotbarItems"].size(); i++) {
            if (cfg["autoHotbarItems"][i].is_boolean()) autoHotbarItems[i] = cfg["autoHotbarItems"][i].get<bool>();
        }
    }
    if (cfg.contains("autoHotbarSlots") && cfg["autoHotbarSlots"].is_array()) {
        for (int i = 0; i < IM_ARRAYSIZE(autoHotbarSlots) && i < (int)cfg["autoHotbarSlots"].size(); i++) {
            if (cfg["autoHotbarSlots"][i].is_number()) autoHotbarSlots[i] = ImClamp(cfg["autoHotbarSlots"][i].get<int>(), 1, 9);
        }
    }
    viewModel = cfg.value("viewModel", viewModel);
    swingSpeed = cfg.value("swingSpeed", swingSpeed);
    swingDuration = ImClamp(cfg.value("swingDuration", swingDuration), 1, 70);
    {
        // posicion -2..2, giro -180..180, escala -1..2 (negativa = espejada, como en PC)
        struct VmKey { const char* key; float* v; float lo, hi; };
        const VmKey keys[] = {
            {"vmMainPos", vmMainPos, -2.0f, 2.0f}, {"vmMainRot", vmMainRot, -180.0f, 180.0f}, {"vmMainScale", vmMainScale, -1.0f, 2.0f},
            {"vmOffPos", vmOffPos, -2.0f, 2.0f}, {"vmOffRot", vmOffRot, -180.0f, 180.0f}, {"vmOffScale", vmOffScale, -1.0f, 2.0f},
        };
        for (const VmKey& k : keys) {
            if (!cfg.contains(k.key) || !cfg[k.key].is_array() || cfg[k.key].size() != 3) continue;
            for (int i = 0; i < 3; i++) {
                if (cfg[k.key][i].is_number()) k.v[i] = ImClamp(cfg[k.key][i].get<float>(), k.lo, k.hi);
            }
        }
    }
    nametags = cfg.value("nametags", nametags);
    ntArmor = cfg.value("ntArmor", ntArmor);
    ntSelf = cfg.value("ntSelf", ntSelf);
    ntDynamic = cfg.value("ntDynamic", ntDynamic);
    ntHealth = cfg.value("ntHealth", ntHealth);
    ntColoredNames = cfg.value("ntColoredNames", ntColoredNames);
    ntMode = ImClamp(cfg.value("ntMode", ntMode), 0, 2);
    ntOpacity = ImClamp(cfg.value("ntOpacity", ntOpacity), 0, 255);
    ntTextSize = ImClamp(cfg.value("ntTextSize", ntTextSize), 0.5f, 2.0f);
    for (auto& entry : {std::make_pair("p9TvColor", p9TvColor), std::make_pair("ntRectColor", ntRectColor)}) {
        if (cfg.contains(entry.first) && cfg[entry.first].is_array() && cfg[entry.first].size() == 4) {
            for (int i = 0; i < 4; i++) {
                if (cfg[entry.first][i].is_number()) entry.second[i] = ImClamp(cfg[entry.first][i].get<float>(), 0.0f, 1.0f);
            }
        }
    }
    shulkerPreview = cfg.value("shulkerPreview", shulkerPreview);
    spTint = cfg.value("spTint", spTint);
    spPosition = ImClamp(cfg.value("spPosition", spPosition), 0, 4);
    spOpacity = ImClamp(cfg.value("spOpacity", spOpacity), 0, 255);
    spScale = ImClamp(cfg.value("spScale", spScale), 0.5f, 2.0f);
    customFov = cfg.value("customFov", customFov);
    customFovValue = ImClamp(cfg.value("customFovValue", customFovValue), 1.0f, 359.0f);

    // Suite de cristales: AutoCrystal
    autoCrystal = cfg.value("autoCrystal", autoCrystal);
    acPriority = ImClamp(cfg.value("acPriority", acPriority), 0, 1);
    acWhileEating = cfg.value("acWhileEating", acWhileEating);
    acBreak = cfg.value("acBreak", acBreak);
    acInhibit = cfg.value("acInhibit", acInhibit);
    acBreakDelay = ImClamp(cfg.value("acBreakDelay", acBreakDelay), 0, 20);
    acBreakRange = ImClamp(cfg.value("acBreakRange", acBreakRange), 0.5f, 12.0f);
    acMultitask = cfg.value("acMultitask", acMultitask);
    acBuildSpeed = ImClamp(cfg.value("acBuildSpeed", acBuildSpeed), 1, 3);
    acPlace = cfg.value("acPlace", acPlace);
    acPlaceDelay = ImClamp(cfg.value("acPlaceDelay", acPlaceDelay), 0, 20);
    acPlaceRange = ImClamp(cfg.value("acPlaceRange", acPlaceRange), 0.5f, 12.0f);
    acPacketPlace = cfg.value("acPacketPlace", acPacketPlace);
    acPacketAttack = cfg.value("acPacketAttack", acPacketAttack);
    acProximity = ImClamp(cfg.value("acProximity", acProximity), 0.0f, 12.0f);
    acEnemyDamage = ImClamp(cfg.value("acEnemyDamage", acEnemyDamage), 0.0f, 20.0f);
    acSelfDamage = ImClamp(cfg.value("acSelfDamage", acSelfDamage), 0.0f, 20.0f);
    acSwitch = ImClamp(cfg.value("acSwitch", acSwitch), 0, 3);
    acAlternate = cfg.value("acAlternate", acAlternate);
    acMultiPlace = ImClamp(cfg.value("acMultiPlace", acMultiPlace), 1, 5);
    acIDPredict = cfg.value("acIDPredict", acIDPredict);
    acIDDelay = ImClamp(cfg.value("acIDDelay", acIDDelay), 0, 20);
    acKASync = cfg.value("acKASync", acKASync);
    acPostDelay = ImClamp(cfg.value("acPostDelay", acPostDelay), 0, 20);
    acRotate = cfg.value("acRotate", acRotate);
    acSelf = cfg.value("acSelf", acSelf);
    acRender = cfg.value("acRender", acRender);
    acSlide = cfg.value("acSlide", acSlide);
    acSlideSpeed = ImClamp(cfg.value("acSlideSpeed", acSlideSpeed), 1.0f, 8.0f);
    acDamageText = cfg.value("acDamageText", acDamageText);
    acFade = cfg.value("acFade", acFade);
    acFadeDuration = ImClamp(cfg.value("acFadeDuration", acFadeDuration), 1, 40);
    acFlat = cfg.value("acFlat", acFlat);
    if (cfg.contains("acFillColor") && cfg["acFillColor"].is_array() && cfg["acFillColor"].size() == 4) {
        for (int i = 0; i < 4; i++) {
            if (cfg["acFillColor"][i].is_number()) acFillColor[i] = ImClamp(cfg["acFillColor"][i].get<float>(), 0.0f, 1.0f);
        }
    }
    if (cfg.contains("acLineColor") && cfg["acLineColor"].is_array() && cfg["acLineColor"].size() == 4) {
        for (int i = 0; i < 4; i++) {
            if (cfg["acLineColor"][i].is_number()) acLineColor[i] = ImClamp(cfg["acLineColor"][i].get<float>(), 0.0f, 1.0f);
        }
    }
    if (cfg.contains("acTextColor") && cfg["acTextColor"].is_array() && cfg["acTextColor"].size() == 4) {
        for (int i = 0; i < 4; i++) {
            if (cfg["acTextColor"][i].is_number()) acTextColor[i] = ImClamp(cfg["acTextColor"][i].get<float>(), 0.0f, 1.0f);
        }
    }

    // AutoCrystalX
    autoCrystalX = cfg.value("autoCrystalX", autoCrystalX);
    acxPlace = cfg.value("acxPlace", acxPlace);
    acxPacketPlace = cfg.value("acxPacketPlace", acxPacketPlace);
    acxBreak = cfg.value("acxBreak", acxBreak);
    acxPlaceDelay = ImClamp(cfg.value("acxPlaceDelay", acxPlaceDelay), 0, 20);
    acxBreakDelay = ImClamp(cfg.value("acxBreakDelay", acxBreakDelay), 0, 20);
    acxEatStop = cfg.value("acxEatStop", acxEatStop);
    acxSync = cfg.value("acxSync", acxSync);
    acxSyncDelay = ImClamp(cfg.value("acxSyncDelay", acxSyncDelay), 0, 20);
    acxTargetRange = ImClamp(cfg.value("acxTargetRange", acxTargetRange), 1.0f, 48.0f);
    acxPlaceRange = ImClamp(cfg.value("acxPlaceRange", acxPlaceRange), 0.5f, 12.0f);
    acxBreakRange = ImClamp(cfg.value("acxBreakRange", acxBreakRange), 0.5f, 12.0f);
    acxProximity = ImClamp(cfg.value("acxProximity", acxProximity), 0.0f, 48.0f);
    acxEnemyDamage = ImClamp(cfg.value("acxEnemyDamage", acxEnemyDamage), 0.0f, 20.0f);
    acxSelfDamage = ImClamp(cfg.value("acxSelfDamage", acxSelfDamage), 0.0f, 20.0f);
    acxMinDamage = ImClamp(cfg.value("acxMinDamage", acxMinDamage), 0.0f, 20.0f);
    acxPriority = ImClamp(cfg.value("acxPriority", acxPriority), 0, 1);
    acxPhase = cfg.value("acxPhase", acxPhase);
    acxMultitask = cfg.value("acxMultitask", acxMultitask);
    acxJava = cfg.value("acxJava", acxJava);
    acxRotate = cfg.value("acxRotate", acxRotate);
    acxTerrain = cfg.value("acxTerrain", acxTerrain);
    acxPacketTerrain = cfg.value("acxPacketTerrain", acxPacketTerrain);
    acxAirPlace = cfg.value("acxAirPlace", acxAirPlace);
    acxBlocksPerTick = ImClamp(cfg.value("acxBlocksPerTick", acxBlocksPerTick), 1, 4);
    acxTerrainProx = ImClamp(cfg.value("acxTerrainProx", acxTerrainProx), 0.5f, 10.0f);
    acxTerrainDelay = ImClamp(cfg.value("acxTerrainDelay", acxTerrainDelay), 0, 10);
    acxSwitch = ImClamp(cfg.value("acxSwitch", acxSwitch), 0, 3);
    acxAlternate = cfg.value("acxAlternate", acxAlternate);
    acxPlaceCount = ImClamp(cfg.value("acxPlaceCount", acxPlaceCount), 1, 6);
    acxSpread = cfg.value("acxSpread", acxSpread);
    acxWasteAmount = ImClamp(cfg.value("acxWasteAmount", acxWasteAmount), 0.0f, 10.0f);
    acxSelf = cfg.value("acxSelf", acxSelf);
    acxIDPredict = cfg.value("acxIDPredict", acxIDPredict);
    acxIDDelay = ImClamp(cfg.value("acxIDDelay", acxIDDelay), 0, 20);
    acxIDPackets = ImClamp(cfg.value("acxIDPackets", acxIDPackets), 1, 20);
    acxIDDamage = ImClamp(cfg.value("acxIDDamage", acxIDDamage), 0.0f, 20.0f);
    acxDynamic = cfg.value("acxDynamic", acxDynamic);
    acxPredictTicks = ImClamp(cfg.value("acxPredictTicks", acxPredictTicks), 0, 10);
    acxVelWeight = ImClamp(cfg.value("acxVelWeight", acxVelWeight), 0.01f, 1.0f);
    acxIntercept = ImClamp(cfg.value("acxIntercept", acxIntercept), 0.0f, 2.0f);
    acxRender = cfg.value("acxRender", acxRender);
    acxLerp = cfg.value("acxLerp", acxLerp);
    acxSpeed = ImClamp(cfg.value("acxSpeed", acxSpeed), 1.0f, 30.0f);
    acxDamageText = cfg.value("acxDamageText", acxDamageText);
    acxFade = cfg.value("acxFade", acxFade);
    acxFadeDuration = ImClamp(cfg.value("acxFadeDuration", acxFadeDuration), 1, 40);
    acxFlat = cfg.value("acxFlat", acxFlat);
    if (cfg.contains("acxFillColor") && cfg["acxFillColor"].is_array() && cfg["acxFillColor"].size() == 4) {
        for (int i = 0; i < 4; i++) {
            if (cfg["acxFillColor"][i].is_number()) acxFillColor[i] = ImClamp(cfg["acxFillColor"][i].get<float>(), 0.0f, 1.0f);
        }
    }
    if (cfg.contains("acxLineColor") && cfg["acxLineColor"].is_array() && cfg["acxLineColor"].size() == 4) {
        for (int i = 0; i < 4; i++) {
            if (cfg["acxLineColor"][i].is_number()) acxLineColor[i] = ImClamp(cfg["acxLineColor"][i].get<float>(), 0.0f, 1.0f);
        }
    }
    if (cfg.contains("acxTextColor") && cfg["acxTextColor"].is_array() && cfg["acxTextColor"].size() == 4) {
        for (int i = 0; i < 4; i++) {
            if (cfg["acxTextColor"][i].is_number()) acxTextColor[i] = ImClamp(cfg["acxTextColor"][i].get<float>(), 0.0f, 1.0f);
        }
    }

    // CrystalPlacer y CrystalHelper
    crystalPlacer = cfg.value("crystalPlacer", crystalPlacer);
    crystalHelper = cfg.value("crystalHelper", crystalHelper);

    // AntiCrystal
    antiCrystal = cfg.value("antiCrystal", antiCrystal);
    antiCrystalReduceY = ImClamp(cfg.value("antiCrystalReduceY", antiCrystalReduceY), -1.0f, 1.0f);
    antiCrystalReduceXZ = ImClamp(cfg.value("antiCrystalReduceXZ", antiCrystalReduceXZ), 0.0f, 2.0f);
    antiCrystalHorizontal = ImClamp(cfg.value("antiCrystalHorizontal", antiCrystalHorizontal), 0, 1);
    antiCrystalMotionSpoof = cfg.value("antiCrystalMotionSpoof", antiCrystalMotionSpoof);
    antiCrystalFeetOnly = cfg.value("antiCrystalFeetOnly", antiCrystalFeetOnly);

    // SelfTrap
    selfTrap = cfg.value("selfTrap", selfTrap);
    selfTrapHeight = ImClamp(cfg.value("selfTrapHeight", selfTrapHeight), 1, 6);
    selfTrapThickness = ImClamp(cfg.value("selfTrapThickness", selfTrapThickness), 1, 3);
    selfTrapNetherite = cfg.value("selfTrapNetherite", selfTrapNetherite);
    selfTrapRoof = cfg.value("selfTrapRoof", selfTrapRoof);
    selfTrapCorners = cfg.value("selfTrapCorners", selfTrapCorners);
    selfTrapBlocksPerTick = ImClamp(cfg.value("selfTrapBlocksPerTick", selfTrapBlocksPerTick), 1, 10);
    selfTrapSwitch = ImClamp(cfg.value("selfTrapSwitch", selfTrapSwitch), 0, 3);
    // Surround y Platform
    surround = cfg.value("surround", surround);
    surroundBlocksPerTick = ImClamp(cfg.value("surroundBlocksPerTick", surroundBlocksPerTick), 1, 10);
    surroundDelay = ImClamp(cfg.value("surroundDelay", surroundDelay), 0, 10);
    surroundFloor = cfg.value("surroundFloor", surroundFloor);
    surroundSupport = cfg.value("surroundSupport", surroundSupport);
    surroundCorners = cfg.value("surroundCorners", surroundCorners);
    surroundNetherite = cfg.value("surroundNetherite", surroundNetherite);
    surroundEatStop = cfg.value("surroundEatStop", surroundEatStop);
    surroundJumpDisable = cfg.value("surroundJumpDisable", surroundJumpDisable);
    surroundCenter = cfg.value("surroundCenter", surroundCenter);
    surroundBreakCrystals = cfg.value("surroundBreakCrystals", surroundBreakCrystals);
    surroundRotate = cfg.value("surroundRotate", surroundRotate);
    surroundSwitch = ImClamp(cfg.value("surroundSwitch", surroundSwitch), 0, 3);
    surroundRender = cfg.value("surroundRender", surroundRender);
    surroundFade = cfg.value("surroundFade", surroundFade);
    for (auto& entry : {std::make_pair("surroundFillColor", surroundFillColor), std::make_pair("surroundLineColor", surroundLineColor)}) {
        if (!cfg.contains(entry.first) || !cfg[entry.first].is_array() || cfg[entry.first].size() != 4) continue;
        for (int i = 0; i < 4; i++) {
            if (cfg[entry.first][i].is_number()) entry.second[i] = ImClamp(cfg[entry.first][i].get<float>(), 0.0f, 1.0f);
        }
    }
    platform = cfg.value("platform", platform);
    platformRadius = ImClamp(cfg.value("platformRadius", platformRadius), 0, 4);
    platformBlocksPerTick = ImClamp(cfg.value("platformBlocksPerTick", platformBlocksPerTick), 1, 25);
    platformDelay = ImClamp(cfg.value("platformDelay", platformDelay), 0, 20);
    platformSupport = cfg.value("platformSupport", platformSupport);
    platformProximity = ImClamp(cfg.value("platformProximity", platformProximity), 1, 6);

    // PacketMine, AutoTrap, AutoAnchor, AutoBed y AutoCity
    packetMine = cfg.value("packetMine", packetMine);
    pmType = ImClamp(cfg.value("pmType", pmType), 0, 3);
    pmSpeed = ImClamp(cfg.value("pmSpeed", pmSpeed), 0.1f, 2.0f);
    pmRange = ImClamp(cfg.value("pmRange", pmRange), 1.0f, 12.0f);
    pmSwitch = ImClamp(cfg.value("pmSwitch", pmSwitch), 0, 3);
    pmDelay = ImClamp(cfg.value("pmDelay", pmDelay), 0, 15);
    pmContinueReset = ImClamp(cfg.value("pmContinueReset", pmContinueReset), 0.0f, 1.0f);
    pmContinueDelay = ImClamp(cfg.value("pmContinueDelay", pmContinueDelay), 0, 10);
    pmRetryDelay = ImClamp(cfg.value("pmRetryDelay", pmRetryDelay), 1, 10);
    pmMultitask = ImClamp(cfg.value("pmMultitask", pmMultitask), 0, 2);
    pmRender = cfg.value("pmRender", pmRender);
    autoTrap = cfg.value("autoTrap", autoTrap);
    autoTrapRange = ImClamp(cfg.value("autoTrapRange", autoTrapRange), 1.0f, 12.0f);
    autoTrapTargets = ImClamp(cfg.value("autoTrapTargets", autoTrapTargets), 1, 5);
    autoTrapBlocksPerTick = ImClamp(cfg.value("autoTrapBlocksPerTick", autoTrapBlocksPerTick), 1, 10);
    autoTrapDelay = ImClamp(cfg.value("autoTrapDelay", autoTrapDelay), 0, 10);
    autoTrapHeight = ImClamp(cfg.value("autoTrapHeight", autoTrapHeight), 1, 4);
    autoTrapRoof = cfg.value("autoTrapRoof", autoTrapRoof);
    autoTrapFloor = cfg.value("autoTrapFloor", autoTrapFloor);
    autoTrapCorners = cfg.value("autoTrapCorners", autoTrapCorners);
    autoTrapSupport = cfg.value("autoTrapSupport", autoTrapSupport);
    autoTrapNetherite = cfg.value("autoTrapNetherite", autoTrapNetherite);
    autoTrapEatStop = cfg.value("autoTrapEatStop", autoTrapEatStop);
    autoTrapRotate = cfg.value("autoTrapRotate", autoTrapRotate);
    autoTrapSwitch = ImClamp(cfg.value("autoTrapSwitch", autoTrapSwitch), 0, 3);
    autoTrapRender = cfg.value("autoTrapRender", autoTrapRender);
    autoTrapFade = cfg.value("autoTrapFade", autoTrapFade);
    autoAnchor = cfg.value("autoAnchor", autoAnchor);
    aaTargetRange = ImClamp(cfg.value("aaTargetRange", aaTargetRange), 1.0f, 24.0f);
    aaPlaceRange = ImClamp(cfg.value("aaPlaceRange", aaPlaceRange), 1.0f, 8.0f);
    aaProximity = ImClamp(cfg.value("aaProximity", aaProximity), 1, 5);
    aaEnemyDamage = ImClamp(cfg.value("aaEnemyDamage", aaEnemyDamage), 0.0f, 100.0f);
    aaSelfDamage = ImClamp(cfg.value("aaSelfDamage", aaSelfDamage), 0.0f, 100.0f);
    aaPriority = ImClamp(cfg.value("aaPriority", aaPriority), 0, 1);
    aaDelay = ImClamp(cfg.value("aaDelay", aaDelay), 0, 10);
    aaSwitch = ImClamp(cfg.value("aaSwitch", aaSwitch), 0, 3);
    aaEatStop = cfg.value("aaEatStop", aaEatStop);
    aaRotate = cfg.value("aaRotate", aaRotate);
    aaRender = cfg.value("aaRender", aaRender);
    aaFade = cfg.value("aaFade", aaFade);
    autoBed = cfg.value("autoBed", autoBed);
    abTargetRange = ImClamp(cfg.value("abTargetRange", abTargetRange), 1.0f, 24.0f);
    abPlaceRange = ImClamp(cfg.value("abPlaceRange", abPlaceRange), 1.0f, 8.0f);
    abProximity = ImClamp(cfg.value("abProximity", abProximity), 1, 5);
    abEnemyDamage = ImClamp(cfg.value("abEnemyDamage", abEnemyDamage), 0.0f, 100.0f);
    abSelfDamage = ImClamp(cfg.value("abSelfDamage", abSelfDamage), 0.0f, 100.0f);
    abPriority = ImClamp(cfg.value("abPriority", abPriority), 0, 1);
    abDelay = ImClamp(cfg.value("abDelay", abDelay), 0, 10);
    abSwitch = ImClamp(cfg.value("abSwitch", abSwitch), 0, 3);
    abEatStop = cfg.value("abEatStop", abEatStop);
    abRotate = cfg.value("abRotate", abRotate);
    abRender = cfg.value("abRender", abRender);
    abFade = cfg.value("abFade", abFade);
    autoCity = cfg.value("autoCity", autoCity);
    ctRange = ImClamp(cfg.value("ctRange", ctRange), 1.0f, 12.0f);
    ctReach = ImClamp(cfg.value("ctReach", ctReach), 1.0f, 8.0f);
    ctMode = ImClamp(cfg.value("ctMode", ctMode), 0, 3);
    ctEnclosed = cfg.value("ctEnclosed", ctEnclosed);
    ctBurrow = cfg.value("ctBurrow", ctBurrow);
    ctEnemyDamage = ImClamp(cfg.value("ctEnemyDamage", ctEnemyDamage), 0.0f, 100.0f);
    ctSelfDamage = ImClamp(cfg.value("ctSelfDamage", ctSelfDamage), 0.0f, 100.0f);
    ctPlaceAt = ImClamp(cfg.value("ctPlaceAt", ctPlaceAt), 0, 100);
    ctHit = cfg.value("ctHit", ctHit);
    ctSwitch = ImClamp(cfg.value("ctSwitch", ctSwitch), 0, 3);
    ctEatStop = cfg.value("ctEatStop", ctEatStop);
    ctRender = cfg.value("ctRender", ctRender);
    fxSlide = cfg.value("fxSlide", fxSlide);
    fxSlideSpeed = ImClamp(cfg.value("fxSlideSpeed", fxSlideSpeed), 1.0f, 30.0f);
    fxText = cfg.value("fxText", fxText);
    fxPulse = cfg.value("fxPulse", fxPulse);
    fxShaded = cfg.value("fxShaded", fxShaded);
    fxShockwave = cfg.value("fxShockwave", fxShockwave);
    for (auto& entry : {std::make_pair("autoTrapFillColor", autoTrapFillColor), std::make_pair("autoTrapLineColor", autoTrapLineColor),
                        std::make_pair("blastFillColor", blastFillColor), std::make_pair("blastLineColor", blastLineColor),
                        std::make_pair("fxTextColor", fxTextColor), std::make_pair("pmStartColor", pmStartColor),
                        std::make_pair("pmEndColor", pmEndColor)}) {
        if (!cfg.contains(entry.first) || !cfg[entry.first].is_array() || cfg[entry.first].size() != 4) continue;
        for (int i = 0; i < 4; i++) {
            if (cfg[entry.first][i].is_number()) entry.second[i] = ImClamp(cfg[entry.first][i].get<float>(), 0.0f, 1.0f);
        }
    }

    // CrystalChams
    crystalChams = cfg.value("crystalChams", crystalChams);
    crystalChamsRotateSpeed = ImClamp(cfg.value("crystalChamsRotateSpeed", crystalChamsRotateSpeed), 0.0f, 10.0f);
    crystalChamsBobSpeed = ImClamp(cfg.value("crystalChamsBobSpeed", crystalChamsBobSpeed), 0.0f, 10.0f);
    crystalChamsBobAmount = ImClamp(cfg.value("crystalChamsBobAmount", crystalChamsBobAmount), 0.0f, 1.0f);
    crystalChamsScale = ImClamp(cfg.value("crystalChamsScale", crystalChamsScale), 0.1f, 3.0f);
    crystalChamsFancy = cfg.value("crystalChamsFancy", crystalChamsFancy);
    crystalChamsFade = cfg.value("crystalChamsFade", crystalChamsFade);
    crystalChamsFadeDuration = ImClamp(cfg.value("crystalChamsFadeDuration", crystalChamsFadeDuration), 1, 40);
    if (cfg.contains("crystalChamsFillColor") && cfg["crystalChamsFillColor"].is_array() && cfg["crystalChamsFillColor"].size() == 4) {
        for (int i = 0; i < 4; i++) {
            if (cfg["crystalChamsFillColor"][i].is_number()) crystalChamsFillColor[i] = ImClamp(cfg["crystalChamsFillColor"][i].get<float>(), 0.0f, 1.0f);
        }
    }
    if (cfg.contains("crystalChamsLineColor") && cfg["crystalChamsLineColor"].is_array() && cfg["crystalChamsLineColor"].size() == 4) {
        for (int i = 0; i < 4; i++) {
            if (cfg["crystalChamsLineColor"][i].is_number()) crystalChamsLineColor[i] = ImClamp(cfg["crystalChamsLineColor"][i].get<float>(), 0.0f, 1.0f);
        }
    }

    // Charms
    charms = cfg.value("charms", charms);
    charmsPop = cfg.value("charmsPop", charmsPop);
    charmsDeath = cfg.value("charmsDeath", charmsDeath);
    charmsHit = cfg.value("charmsHit", charmsHit);
    charmsSelf = cfg.value("charmsSelf", charmsSelf);
    charmsFriends = cfg.value("charmsFriends", charmsFriends);
    charmsRainbow = cfg.value("charmsRainbow", charmsRainbow);
    charmsPopDuration = ImClamp(cfg.value("charmsPopDuration", charmsPopDuration), 0.3f, 5.0f);
    charmsPopRise = ImClamp(cfg.value("charmsPopRise", charmsPopRise), 0.0f, 3.0f);
    charmsPopExpand = ImClamp(cfg.value("charmsPopExpand", charmsPopExpand), 0.0f, 1.0f);
    charmsPopGlow = cfg.value("charmsPopGlow", charmsPopGlow);
    charmsDeathMode = ImClamp(cfg.value("charmsDeathMode", charmsDeathMode), 0, 4);
    charmsDeathDuration = ImClamp(cfg.value("charmsDeathDuration", charmsDeathDuration), 0.5f, 5.0f);
    charmsDeathSize = ImClamp(cfg.value("charmsDeathSize", charmsDeathSize), 0.3f, 3.0f);
    charmsHitMode = ImClamp(cfg.value("charmsHitMode", charmsHitMode), 0, 2);
    charmsHitCount = ImClamp(cfg.value("charmsHitCount", charmsHitCount), 1, 40);
    charmsHitSize = ImClamp(cfg.value("charmsHitSize", charmsHitSize), 0.03f, 0.3f);
    charmsHitSpeed = ImClamp(cfg.value("charmsHitSpeed", charmsHitSpeed), 0.2f, 3.0f);
    charmsHitDuration = ImClamp(cfg.value("charmsHitDuration", charmsHitDuration), 0.2f, 2.0f);
    charmsHitDamageOnly = cfg.value("charmsHitDamageOnly", charmsHitDamageOnly);
    charmsHitMobs = cfg.value("charmsHitMobs", charmsHitMobs);
    for (auto& entry : {std::make_pair("charmsPopFill", charmsPopFill), std::make_pair("charmsPopLine", charmsPopLine),
                        std::make_pair("charmsDeathColor", charmsDeathColor), std::make_pair("charmsHitColor", charmsHitColor)}) {
        if (!cfg.contains(entry.first) || !cfg[entry.first].is_array() || cfg[entry.first].size() != 4) continue;
        for (int i = 0; i < 4; i++) {
            if (cfg[entry.first][i].is_number()) entry.second[i] = ImClamp(cfg[entry.first][i].get<float>(), 0.0f, 1.0f);
        }
    }

    flyLookControl = cfg.value("flyLookControl", flyLookControl);
    offhand = cfg.value("offhand", offhand);
    offhandSmart = cfg.value("offhandSmart", offhandSmart);
    offhandSurroundOnly = cfg.value("offhandSurroundOnly", offhandSurroundOnly);
    offhandItem = ImClamp(cfg.value("offhandItem", offhandItem), 0, 1);
    offhandDelay = ImClamp(cfg.value("offhandDelay", offhandDelay), 0, 20);
    offhandSwapTotem = ImClamp(cfg.value("offhandSwapTotem", offhandSwapTotem), 0.0f, 20.0f);
    offhandSwapShield = ImClamp(cfg.value("offhandSwapShield", offhandSwapShield), 0.0f, 20.0f);
    offhandDebug = cfg.value("offhandDebug", offhandDebug);
    chatModule = cfg.value("chatModule", chatModule);
    chatGreenText = cfg.value("chatGreenText", chatGreenText);
    chatClientSuffix = cfg.value("chatClientSuffix", chatClientSuffix);
    chatFancy = cfg.value("chatFancy", chatFancy);
    chatFakeName = cfg.value("chatFakeName", chatFakeName);
    chatPrefixTag = cfg.value("chatPrefixTag", chatPrefixTag);
    chatPrefixUpper = cfg.value("chatPrefixUpper", chatPrefixUpper);
    chatPrefixLower = cfg.value("chatPrefixLower", chatPrefixLower);
    chatPrefixNums = cfg.value("chatPrefixNums", chatPrefixNums);
    chatSuffixTag = cfg.value("chatSuffixTag", chatSuffixTag);
    chatSuffixUpper = cfg.value("chatSuffixUpper", chatSuffixUpper);
    chatSuffixLower = cfg.value("chatSuffixLower", chatSuffixLower);
    chatSuffixNums = cfg.value("chatSuffixNums", chatSuffixNums);
    chatPrefixLength = ImClamp(cfg.value("chatPrefixLength", chatPrefixLength), 1, 32);
    chatSuffixLength = ImClamp(cfg.value("chatSuffixLength", chatSuffixLength), 1, 32);
    if (cfg.contains("chatFakeNameValue") && cfg["chatFakeNameValue"].is_string()) chatFakeNameValue = cfg["chatFakeNameValue"].get<std::string>();
    if (cfg.contains("chatClientName") && cfg["chatClientName"].is_string()) chatClientName = cfg["chatClientName"].get<std::string>();
    chatCustomBefore = cfg.value("chatCustomBefore", chatCustomBefore);
    chatCustomAfter = cfg.value("chatCustomAfter", chatCustomAfter);
    chatCustomRandom = cfg.value("chatCustomRandom", chatCustomRandom);
    popCounter = cfg.value("popCounter", popCounter);
    popCountSelf = cfg.value("popCountSelf", popCountSelf);
    popCountFriends = cfg.value("popCountFriends", popCountFriends);
    popSendPop = cfg.value("popSendPop", popSendPop);
    popSendDeath = cfg.value("popSendDeath", popSendDeath);
    popRandomMessage = cfg.value("popRandomMessage", popRandomMessage);
    {
        // listas de texto: se ignoran las entradas que no son texto
        auto readList = [](const char* key, std::vector<std::string>& list) {
            if (!cfg.contains(key) || !cfg[key].is_array()) return;
            list.clear();
            for (const json& item : cfg[key]) {
                if (item.is_string()) list.push_back(item.get<std::string>());
            }
        };
        readList("popMessages", popMessages);
        readList("popDeathMessages", popDeathMessages);
        readList("quickCommands", quickCommands);
        readList("chatBeforePhrases", chatBeforePhrases);
        readList("chatAfterPhrases", chatAfterPhrases);
    }
    if (cfg.contains("screenButtons") && cfg["screenButtons"].is_array()) {
        screenButtons.clear();
        for (const json& b : cfg["screenButtons"]) {
            if (!b.is_array() || b.size() < 3 || !b[0].is_string() || !b[1].is_number() || !b[2].is_number()) continue;
            ScreenButton button;
            button.module = b[0].get<std::string>();
            button.x = b[1].get<float>();
            button.y = b[2].get<float>();
            if (b.size() >= 4 && b[3].is_object()) {
                const json& st = b[3];
                if (st.contains("label") && st["label"].is_string()) button.label = st["label"].get<std::string>();
                if (st.contains("scale") && st["scale"].is_number()) button.scale = ImClamp(st["scale"].get<float>(), 0.5f, 2.5f);
                if (st.contains("opacity") && st["opacity"].is_number()) button.opacity = ImClamp(st["opacity"].get<float>(), 0.2f, 1.0f);
                if (st.contains("shape") && st["shape"].is_number_integer()) button.shape = ImClamp(st["shape"].get<int>(), 0, SB_SHAPE_COUNT - 1);
                if (st.contains("customColor") && st["customColor"].is_boolean()) button.customColor = st["customColor"].get<bool>();
                if (st.contains("color") && st["color"].is_array() && st["color"].size() == 3) {
                    for (int c = 0; c < 3; c++) {
                        if (st["color"][c].is_number()) button.color[c] = ImSaturate(st["color"][c].get<float>());
                    }
                }
            }
            screenButtons.push_back(button);
        }
    }
    screenButtonScale = ImClamp(cfg.value("screenButtonScale", screenButtonScale), 0.6f, 2.0f);
    screenButtonOpacity = ImClamp(cfg.value("screenButtonOpacity", screenButtonOpacity), 0.2f, 1.0f);
    screenButtonsLocked = cfg.value("screenButtonsLocked", screenButtonsLocked);
    fontSize = cfg.value("fontSize", fontSize);
    osmtBoost = cfg.value("osmtBoost", osmtBoost);
    enableRainbow = cfg.value("enableRainbow", enableRainbow);
    enableRainbowWall = cfg.value("enableRainbowWall", enableRainbowWall);
    xrayCaves = cfg.value("xrayCaves", xrayCaves);
    chamsint = cfg.value("chamsint", chamsint);
    inWallColor.x = cfg.value("inWallColor.x", inWallColor.x);
    inWallColor.y = cfg.value("inWallColor.y", inWallColor.y);
    inWallColor.z = cfg.value("inWallColor.z", inWallColor.z);
    visibleColor.x = cfg.value("visibleColor.x", visibleColor.x);
    visibleColor.y = cfg.value("visibleColor.y", visibleColor.y);
    visibleColor.z = cfg.value("visibleColor.z", visibleColor.z);

	// v24
	offhandInstantPop = cfg.value("offhandInstantPop", offhandInstantPop);
	kaSwitchMode = ImClamp(cfg.value("kaSwitchMode", kaSwitchMode), 0, 2);
	kaRainMode = cfg.value("kaRainMode", kaRainMode);
	kaAutoTrident = cfg.value("kaAutoTrident", kaAutoTrident);
	timer = cfg.value("timer", timer);
	timerTps = ImClamp(cfg.value("timerTps", timerTps), 1, 60);
	timerMode = ImClamp(cfg.value("timerMode", timerMode), 0, 1);
	timerMaxBalance = ImClamp(cfg.value("timerMaxBalance", timerMaxBalance), 1, 40);
	timerResyncDamage = cfg.value("timerResyncDamage", timerResyncDamage);
	welcomer = cfg.value("welcomer", welcomer);
	welcomerLeave = cfg.value("welcomerLeave", welcomerLeave);
	welcomerPublic = cfg.value("welcomerPublic", welcomerPublic);
	welcomerRandom = cfg.value("welcomerRandom", welcomerRandom);
	welcomerFriendsOnly = cfg.value("welcomerFriendsOnly", welcomerFriendsOnly);
	welcomerCooldown = ImClamp(cfg.value("welcomerCooldown", welcomerCooldown), 1, 60);
	alAlign = ImClamp(cfg.value("alAlign", alAlign), 0, 2);
	alSort = ImClamp(cfg.value("alSort", alSort), 0, 2);
	alColorMode = ImClamp(cfg.value("alColorMode", alColorMode), 0, 2);
	alBarStyle = ImClamp(cfg.value("alBarStyle", alBarStyle), 0, 3);
	colorFromJson("alColor", alColor);
	alBgOpacity = ImClamp(cfg.value("alBgOpacity", alBgOpacity), 0.0f, 1.0f);
	alTextScale = ImClamp(cfg.value("alTextScale", alTextScale), 0.6f, 1.8f);
	alShadow = cfg.value("alShadow", alShadow);
	alSuffix = cfg.value("alSuffix", alSuffix);
	alLowercase = cfg.value("alLowercase", alLowercase);
	alAnimate = cfg.value("alAnimate", alAnimate);
	alHideVisuals = cfg.value("alHideVisuals", alHideVisuals);
	alHidden = cfg.value("alHidden", alHidden);
	effectsHud = cfg.value("effectsHud", effectsHud);
	effectsHudIcons = cfg.value("effectsHudIcons", effectsHudIcons);
	effectsHudColors = cfg.value("effectsHudColors", effectsHudColors);
	effectsHudVertical = cfg.value("effectsHudVertical", effectsHudVertical);
	effectsHudBlink = cfg.value("effectsHudBlink", effectsHudBlink);
	effectsHudScale = ImClamp(cfg.value("effectsHudScale", effectsHudScale), 0.5f, 2.5f);
	hudEffectsX = cfg.value("hudEffectsX", hudEffectsX);
	hudEffectsY = cfg.value("hudEffectsY", hudEffectsY);
	armorHud = cfg.value("armorHud", armorHud);
	armorHudVertical = cfg.value("armorHudVertical", armorHudVertical);
	armorHudDurability = cfg.value("armorHudDurability", armorHudDurability);
	armorHudHands = cfg.value("armorHudHands", armorHudHands);
	armorHudScale = ImClamp(cfg.value("armorHudScale", armorHudScale), 0.5f, 2.5f);
	hudArmorX = cfg.value("hudArmorX", hudArmorX);
	hudArmorY = cfg.value("hudArmorY", hudArmorY);
	uiRounding = ImClamp(cfg.value("uiRounding", uiRounding), 0.0f, 16.0f);
	uiHudShadow = cfg.value("uiHudShadow", uiHudShadow);
	{
		std::lock_guard<std::mutex> lock(g_textMutex);
		auto readList = [](const char* key, std::vector<std::string>& out) {
			if (!cfg.contains(key) || !cfg[key].is_array()) return;
			out.clear();
			for (const json& item : cfg[key]) {
				if (item.is_string()) out.push_back(item.get<std::string>());
			}
		};
		readList("welcomerJoinMessages", welcomerJoinMessages);
		readList("welcomerLeaveMessages", welcomerLeaveMessages);
		if (cfg.contains("watermarkText") && cfg["watermarkText"].is_string()) watermarkText = cfg["watermarkText"].get<std::string>();
	}
	MsLoadAll(cfg);  // modulos con tabla de ajustes (modsettings_gatyo.h)
}

// Valores por defecto de todas las claves, capturados al arrancar antes de
// leer cualquier config. Los usan el reset y las migraciones.
json g_defaultCfg;

void captureDefaultConfig() {
	storeConfig();
	g_defaultCfg = cfg;
}

// Aplica los defaults solo de las claves indicadas.
void applyDefaults(const char* const* keys, int count) {
	json partial = json::object();
	for (int i = 0; i < count; i++) {
		if (g_defaultCfg.contains(keys[i])) partial[keys[i]] = g_defaultCfg[keys[i]];
	}
	cfg = partial;
	applyConfig();
}

// Claves nuevas de la version 4 (Gatyo).
static const char* const kConfigKeysV4[] = {
	"uiLang", "uiTheme", "uiAccent", "uiManualBg", "uiManualPanel", "uiManualBorder", "uiManualText",
	"uiManualMuted", "uiManualSecondary", "uiManualOff", "uiGlassOpacity", "uiGlassBlur", "uiScale",
	"uiAnimations", "uiAnimSpeed", "uiBgDotsDensity", "uiBgImage", "uiBgImageOpacity",
	"uiTooltips", "uiSkipIntro", "uiFavorites", "notifEnabled", "notifDuration", "notifPosition",
	"watermarkStyle", "watermarkVersion", "hudWatermarkX", "hudWatermarkY", "hudCoordsDecimals",
	"hudFpsGraph", "hudFpsGraphX", "hudFpsGraphY", "hudFpsGraphSeconds", "hudArrayList",
	"hudArrayListX", "hudArrayListY", "visualColorMode", "flowColorA", "flowColorB", "flowSpeed",
	"espBoxStyle", "espThickness", "espOpacity", "espDistanceScale", "espHealthGradient",
	"espPaletteColor", "tracerThickness", "tracerGradient", "dmgSize", "dmgDuration", "dmgColorMode",
	"dmgColor",
};

// Claves nuevas de la version 5 (fondos y ClickGUI).
static const char* const kConfigKeysV5[] = {
	"uiBgStyle", "uiBgIntensity", "uiLayout", "cgWidthScale", "cgBubbleX", "cgBubbleY", "cgWindows",
};

// Claves nuevas de la version 6 (ajustes de apariencia del ClickGUI).
static const char* const kConfigKeysV6[] = {
	"cgTextScale", "cgRowScale", "cgHeaderStyle", "cgBackdropDim",
};

// Version 7: el ancho de ventanas del ClickGUI paso de unidades fijas (que no
// hacian efecto) a un multiplicador del ancho automatico.
static const char* const kConfigKeysV7[] = {"cgWidthScale"};

// Version 8: Fly y BypassFly de GatoClient.
static const char* const kConfigKeysV8[] = {
	"gatoFly", "bypassFly", "flyDynamic", "flyAntiKick", "flyHSpeed", "flyVSpeed", "flyGlide", "flyHDynamic",
	"flyVDynamic", "flyKickInterval", "flyKickAmount", "bfInitialH", "bfInitialV", "bfInitBypH", "bfInitBypV",
	"bfFinalH", "bfFinalV", "bfFinalBypH", "bfFinalBypV", "bfGlide", "bfReleaseDelay", "bfDescentSpeed",
	"bfDescentHorizontal", "bfOnlyShift",
};

// Version 9: GatoAuraX y FOV sin limite de GatoClient.
static const char* const kConfigKeysV9[] = {
	"gatoAuraX", "gaxHurttime", "gaxAttackMobs", "gaxRandomizeHit", "gaxTargetVisualize", "gaxNoSwing",
	"gaxMoveCamera", "gaxTargetMode", "gaxInterval", "gaxMultiplier", "gaxRotationMode", "gaxHitChance",
	"gaxRange", "gaxVertOffset", "gaxEclipseLead", "gaxTvColor", "customFov", "customFovValue",
};

// Version 10: subir/bajar el vuelo con botones (mirar pasa a ser opcional) y Offhand.
static const char* const kConfigKeysV10[] = {
	"flyLookControl", "offhand", "offhandSmart", "offhandSurroundOnly", "offhandItem", "offhandDelay",
	"offhandSwapTotem", "offhandSwapShield",
};

// Version 11: modulo Chat y botones en pantalla.
static const char* const kConfigKeysV11[] = {
	"chatModule", "chatGreenText", "chatClientSuffix", "chatFancy", "chatFakeName", "chatPrefixTag",
	"chatPrefixUpper", "chatPrefixLower", "chatPrefixNums", "chatSuffixTag", "chatSuffixUpper",
	"chatSuffixLower", "chatSuffixNums", "chatPrefixLength", "chatSuffixLength", "chatFakeNameValue",
	"chatClientName", "screenButtons", "screenButtonScale", "screenButtonOpacity", "screenButtonsLocked",
};

// Version 13: visuales portados de GatoClient (TargetHUD, ItemCounter, PearlTracker, LogSpot,
// Waypoints, info, sesion, bordes de chunk, tinte, texto e imagen).
static const char* const kConfigKeysV13[] = {
	"targetHud", "targetHudCompare", "targetHudTotems", "targetHudFollow", "targetHudRange", "hudTargetX", "hudTargetY",
	"itemCounter", "itemCounterVertical", "itemCounterHideZero", "hudItemsX", "hudItemsY", "espPops",
	"pearlTracker", "pearlPredict", "pearlOwner", "pearlColor", "logSpot", "logSpotNotify", "logSpotMinutes",
	"logSpotColor", "waypoints", "waypointDistance", "waypointList", "hudInfo", "hudInfoDirection", "hudInfoBps",
	"hudInfoX", "hudInfoY", "sessionHud", "hudSessionX", "hudSessionY", "chunkBorders", "screenTint",
	"screenTintColor", "customText", "customTextValue", "customTextSize", "hudTextX", "hudTextY", "hudImage",
	"hudImageScale", "hudImageOpacity", "hudImageX", "hudImageY",
};

// Version 14: la suite de cristales completa (AutoCrystal, AutoCrystalX,
// CrystalPlacer, CrystalHelper, AntiCrystal, CrystalChams) entra con sus
// defaults en configs viejas.
static const char* const kConfigKeysV14[] = {
	"autoCrystal", "acPriority", "acWhileEating", "acBreak", "acInhibit", "acBreakDelay", "acBreakRange",
	"acMultitask", "acBuildSpeed", "acPlace", "acPlaceDelay", "acPlaceRange", "acPacketPlace", "acPacketAttack",
	"acProximity", "acEnemyDamage", "acSelfDamage", "acSwitch", "acAlternate", "acMultiPlace", "acIDPredict",
	"acIDDelay", "acKASync", "acPostDelay", "acRotate", "acSelf", "acRender", "acSlide", "acSlideSpeed",
	"acDamageText", "acFade", "acFadeDuration", "acFlat", "acFillColor", "acLineColor", "acTextColor",
	"autoCrystalX", "acxPlace", "acxPacketPlace", "acxBreak", "acxPlaceDelay", "acxBreakDelay", "acxEatStop",
	"acxSync", "acxSyncDelay", "acxTargetRange", "acxPlaceRange", "acxBreakRange", "acxProximity",
	"acxEnemyDamage", "acxSelfDamage", "acxMinDamage", "acxPriority", "acxPhase", "acxMultitask", "acxJava",
	"acxRotate", "acxTerrain", "acxPacketTerrain", "acxAirPlace", "acxBlocksPerTick", "acxTerrainProx",
	"acxTerrainDelay", "acxSwitch", "acxAlternate", "acxPlaceCount", "acxSpread", "acxWasteAmount", "acxSelf", "acxIDPredict", "acxIDDelay", "acxIDPackets", "acxIDDamage",
	"acxDynamic", "acxPredictTicks", "acxVelWeight", "acxIntercept", "acxRender", "acxLerp", "acxSpeed",
	"acxDamageText", "acxFade", "acxFadeDuration", "acxFlat", "acxFillColor", "acxLineColor", "acxTextColor",
	"crystalPlacer", "crystalHelper",
	"antiCrystal", "antiCrystalReduceY", "antiCrystalReduceXZ", "antiCrystalHorizontal", "antiCrystalMotionSpoof",
	"antiCrystalFeetOnly",
	"crystalChams", "crystalChamsRotateSpeed", "crystalChamsBobSpeed", "crystalChamsBobAmount", "crystalChamsScale",
	"crystalChamsFancy", "crystalChamsFade", "crystalChamsFadeDuration", "crystalChamsFillColor",
	"crystalChamsLineColor",
};

// Version 15: HoleESP, AllESP y NoRender de GatoClient.
static const char* const kConfigKeysV15[] = {
	"holeEsp", "holeEspFill", "holeEspOutline", "holeEspRadiusH", "holeEspRadiusV", "holeEspDistance",
	"holeEspHeight", "holeEspOpacity", "holeBedrockColor", "holeObsidianColor", "holeMixedColor",
	"allEsp", "allEspPlayers", "allEspMobs", "allEspItems", "allEspXp", "allEspCrystals", "allEspTnt",
	"allEspBoats", "allEspMinecarts", "allEspMode", "allEspRadius", "allEspYRange", "allEspBudget",
	"allEspMaxBoxes", "allEspOpacity", "allEspSelected", "allEspCustom",
	"noRender", "noRenderEntities", "noRenderBlockEntities", "noRenderParticles", "noRenderWeather",
};

// Version 16: SelfTrap.
static const char* const kConfigKeysV16[] = {
	"selfTrap", "selfTrapHeight", "selfTrapThickness", "selfTrapNetherite", "selfTrapRoof", "selfTrapCorners",
	"selfTrapBlocksPerTick", "selfTrapSwitch",
};

// Version 17: Surround y Platform.
static const char* const kConfigKeysV17[] = {
	"surround", "surroundBlocksPerTick", "surroundDelay", "surroundFloor", "surroundSupport", "surroundCorners",
	"surroundNetherite", "surroundEatStop", "surroundJumpDisable", "surroundCenter", "surroundBreakCrystals",
	"surroundRotate", "surroundSwitch", "surroundRender", "surroundFade", "surroundFillColor", "surroundLineColor",
	"platform", "platformRadius", "platformBlocksPerTick", "platformDelay", "platformSupport", "platformProximity",
};

// Version 18: PacketMine, AutoTrap, AutoAnchor, AutoBed y AutoCity.
static const char* const kConfigKeysV18[] = {
	"packetMine", "pmType", "pmSpeed", "pmRange", "pmSwitch", "pmDelay", "pmContinueReset", "pmContinueDelay",
	"pmRetryDelay", "pmMultitask", "pmRender",
	"autoTrap", "autoTrapRange", "autoTrapTargets", "autoTrapBlocksPerTick", "autoTrapDelay", "autoTrapHeight",
	"autoTrapRoof", "autoTrapFloor", "autoTrapCorners", "autoTrapSupport", "autoTrapNetherite", "autoTrapEatStop",
	"autoTrapRotate", "autoTrapSwitch", "autoTrapRender", "autoTrapFade", "autoTrapFillColor", "autoTrapLineColor",
	"autoAnchor", "aaTargetRange", "aaPlaceRange", "aaProximity", "aaEnemyDamage", "aaSelfDamage", "aaPriority",
	"aaDelay", "aaSwitch", "aaEatStop", "aaRotate", "aaRender", "aaFade",
	"autoBed", "abTargetRange", "abPlaceRange", "abProximity", "abEnemyDamage", "abSelfDamage", "abPriority",
	"abDelay", "abSwitch", "abEatStop", "abRotate", "abRender", "abFade",
	"autoCity", "ctRange", "ctReach", "ctMode", "ctEnclosed", "ctBurrow", "ctEnemyDamage", "ctSelfDamage",
	"ctPlaceAt", "ctHit", "ctSwitch", "ctEatStop", "ctRender", "blastFillColor", "blastLineColor",
};

// Version 19: estilo del render de los cinco.
static const char* const kConfigKeysV19[] = {
	"fxSlide", "fxSlideSpeed", "fxText", "fxPulse", "fxShaded", "fxShockwave", "fxTextColor", "pmStartColor", "pmEndColor",
};

// Version 20: Charms (pop, muerte y golpe).
static const char* const kConfigKeysV20[] = {
	"charms", "charmsPop", "charmsDeath", "charmsHit", "charmsSelf", "charmsFriends", "charmsRainbow",
	"charmsPopDuration", "charmsPopRise", "charmsPopExpand", "charmsPopGlow", "charmsPopFill", "charmsPopLine",
	"charmsDeathMode", "charmsDeathDuration", "charmsDeathSize", "charmsDeathColor",
	"charmsHitMode", "charmsHitCount", "charmsHitSize", "charmsHitSpeed", "charmsHitDuration",
	"charmsHitDamageOnly", "charmsHitMobs", "charmsHitColor",
};

// Version 21: +999 Aura, Switch y tridente de GatoAuraX, AutoHotbar, Nametags
// y las frases propias del Chat.
static const char* const kConfigKeysV21[] = {
	"gaxSwitchMode", "gaxAutoTrident", "gaxRainMode",
	"plus999Aura", "p9Hurttime", "p9TargetVisualize", "p9NoSwing", "p9AutoTrident", "p9RainMode", "p9MoveCamera",
	"p9TargetMode", "p9Interval", "p9Multiplier", "p9RotationMode", "p9SwitchMode", "p9Range", "p9VertOffset", "p9TvColor",
	"autoHotbar", "autoHotbarDelay", "autoHotbarItems", "autoHotbarSlots",
	"nametags", "ntArmor", "ntSelf", "ntDynamic", "ntHealth", "ntColoredNames", "ntMode", "ntOpacity", "ntTextSize",
	"ntRectColor",
	"chatCustomBefore", "chatCustomAfter", "chatCustomRandom", "chatBeforePhrases", "chatAfterPhrases",
};

// Version 22: ViewModel y SwingSpeed.
static const char* const kConfigKeysV22[] = {
	"viewModel", "swingSpeed", "swingDuration", "vmMainPos", "vmMainRot", "vmMainScale", "vmOffPos", "vmOffRot", "vmOffScale",
};

// Version 23: ShulkerPreview.
static const char* const kConfigKeysV23[] = {
	"shulkerPreview", "spTint", "spPosition", "spOpacity", "spScale",
};

// Version 24: switch del KillAura, Offhand instantaneo, Timer, Welcomer, HUD de
// efectos y de armadura, estilo de la lista de modulos y apariencia extra.
static const char* const kConfigKeysV24[] = {
	"offhandInstantPop", "kaSwitchMode", "kaRainMode", "kaAutoTrident",
	"timer", "timerTps", "timerMode", "timerMaxBalance", "timerResyncDamage",
	"welcomer", "welcomerLeave", "welcomerPublic", "welcomerRandom", "welcomerFriendsOnly", "welcomerCooldown",
	"welcomerJoinMessages", "welcomerLeaveMessages",
	"alAlign", "alSort", "alColorMode", "alBarStyle", "alColor", "alBgOpacity", "alTextScale", "alShadow",
	"alSuffix", "alLowercase", "alAnimate", "alHideVisuals", "watermarkText",
	"effectsHud", "effectsHudIcons", "effectsHudColors", "effectsHudVertical", "effectsHudBlink", "effectsHudScale",
	"hudEffectsX", "hudEffectsY", "armorHud", "armorHudVertical", "armorHudDurability", "armorHudHands",
	"armorHudScale", "hudArmorX", "hudArmorY", "uiRounding", "uiHudShadow",
};

// Version 25: ajustes de las rots rapidas de Abysm en GatoAuraX.
static const char* const kConfigKeysV25[] = {
	"gaxFastTurbo", "gaxFastLockDeg", "gaxAbysmMaxSpeed", "gaxAbysmHumanize", "gaxAstralWobble",
};

// Version 26: optional Apple material; older profiles start with it disabled.
static const char* const kConfigKeysV26[] = {
    "uiLiquidGlass", "uiLiquidQuality", "uiLiquidRefraction", "uiLiquidBevel", "uiLiquidDispersion", "uiLiquidRim", "uiLiquidTint", "uiLiquidVibrancy", "uiLiquidContrast", "uiLiquidMagnify", "uiLiquidFusion", "uiLiquidMouseLight", "uiLiquidHud", "uiLiquidStyle", "uiLiquidElasticity", "uiLiquidShadow", "uiLiquidLightAngle", "uiLiquidRefractText",
};

// Version 27: GUI background optics and additional material customization.
static const char* const kConfigKeysV27[] = {
    "uiLiquidOpacity", "uiLiquidBrightness", "uiLiquidBlurScale", "uiLiquidControlRadius", "uiLiquidSurfaceRadius", "uiLiquidCustomTint", "uiLiquidBackground", "uiLiquidBackgroundLinked", "uiLiquidBackgroundStyle", "uiLiquidBackgroundOpacity", "uiLiquidBackgroundRefraction", "uiLiquidBackgroundBevel", "uiLiquidBackgroundDispersion", "uiLiquidBackgroundRim", "uiLiquidBackgroundTint", "uiLiquidBackgroundVibrancy", "uiLiquidBackgroundContrast", "uiLiquidBackgroundMagnify", "uiLiquidBackgroundBrightness", "uiLiquidBackgroundBlur", "uiLiquidBackgroundRadius", "uiLiquidBackgroundCustomTint", "uiLiquidTintColor", "uiLiquidBackgroundTintColor",
};

// Version 28: broad optical curvature for large glass surfaces.
static const char* const kConfigKeysV28[] = {"uiLiquidCurvature", "uiLiquidBackgroundCurvature"};

// Version 29: la Mente de GatoAuraX.
static const char* const kConfigKeysV29[] = {
	"gaxMindExplore", "gaxMindLearn", "gaxMindTiming", "gaxMindTargeting", "gaxMindEdgeSafe", "gaxMindMove",
};

bool loadConfig(std::string path){
    json incoming;
    if (!GatyoConfig::parse(readFile(path), g_defaultCfg, incoming)) return false;
    storeConfig();
    json previous = cfg;
    // Cargar siempre desde defaults: las claves ausentes no heredan modulos
    // ni ventanas del perfil que se habia cargado antes.
    cfg = g_defaultCfg;
    cfg.update(incoming);
    int version = incoming.value("cfgVersion", 0);
    auto applyMissingDefaults = [&](const char* const* keys, int count) {
        json partial = json::object();
        for (int i = 0; i < count; ++i) {
            if (!incoming.contains(keys[i]) && g_defaultCfg.contains(keys[i])) partial[keys[i]] = g_defaultCfg[keys[i]];
        }
        cfg = partial;
        applyConfig();
    };
    try {
    applyConfig();

    // migracion: configs viejas no conocian estas features
    if (version < 3) {
        if (!incoming.contains("watermark")) watermark = true;
        if (!incoming.contains("watermarkFps")) watermarkFps = true;
        if (!incoming.contains("watermarkTps")) watermarkTps = true;
        if (!incoming.contains("watermarkCoords")) watermarkCoords = true;
        if (!incoming.contains("damageIndicators")) damageIndicators = true;
        if (!incoming.contains("espHealthBar")) espHealthBar = true;
    }
    // v4: identidad Gatyo. Los ajustes nuevos arrancan en sus defaults una sola vez.
    if (version < 4) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV4, IM_ARRAYSIZE(kConfigKeysV4));
        cfg = loaded;
    }
    // v5: el toggle de puntos se volvio un selector de fondos; se respeta lo
    // que el usuario tenia (puntos encendidos o apagados).
    if (version < 5) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV5, IM_ARRAYSIZE(kConfigKeysV5));
        if (loaded.contains("uiBgDots") && loaded["uiBgDots"].is_boolean()) uiBgStyle = loaded["uiBgDots"].get<bool>() ? 1 : 0;
        cfg = loaded;
    }
    // v6: ajustes de tamaño y colores del ClickGUI.
    if (version < 6) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV6, IM_ARRAYSIZE(kConfigKeysV6));
        cfg = loaded;
    }
    if (version < 7) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV7, IM_ARRAYSIZE(kConfigKeysV7));
        cfg = loaded;
    }
    if (version < 8) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV8, IM_ARRAYSIZE(kConfigKeysV8));
        cfg = loaded;
    }
    if (version < 9) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV9, IM_ARRAYSIZE(kConfigKeysV9));
        cfg = loaded;
    }
    if (version < 10) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV10, IM_ARRAYSIZE(kConfigKeysV10));
        cfg = loaded;
    }
    if (version < 11) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV11, IM_ARRAYSIZE(kConfigKeysV11));
        cfg = loaded;
    }
    // v12: el Chat viene con el nombre del cliente (Gatyo) y una etiqueta al
    // azar despues del mensaje; las configs de la v11 los tenian apagados.
    if (version < 12) {
        json loaded = cfg;
        static const char* const keys[] = {"chatClientSuffix", "chatSuffixTag"};
        applyMissingDefaults(keys, IM_ARRAYSIZE(keys));
        if (chatClientName.empty()) chatClientName = "Savage";
        cfg = loaded;
    }
    if (version < 13) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV13, IM_ARRAYSIZE(kConfigKeysV13));
        cfg = loaded;
    }
    // v14: la suite de cristales entra completa; lo que el usuario traiga de
    // una config de la 14 se respeta igual.
    if (version < 14) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV14, IM_ARRAYSIZE(kConfigKeysV14));
        cfg = loaded;
    }
    if (version < 15) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV15, IM_ARRAYSIZE(kConfigKeysV15));
        cfg = loaded;
    }
    if (version < 16) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV16, IM_ARRAYSIZE(kConfigKeysV16));
        cfg = loaded;
    }
    if (version < 17) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV17, IM_ARRAYSIZE(kConfigKeysV17));
        cfg = loaded;
    }
    if (version < 18) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV18, IM_ARRAYSIZE(kConfigKeysV18));
        cfg = loaded;
    }
    if (version < 19) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV19, IM_ARRAYSIZE(kConfigKeysV19));
        cfg = loaded;
    }
    if (version < 20) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV20, IM_ARRAYSIZE(kConfigKeysV20));
        cfg = loaded;
    }
    if (version < 21) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV21, IM_ARRAYSIZE(kConfigKeysV21));
        cfg = loaded;
    }
    if (version < 22) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV22, IM_ARRAYSIZE(kConfigKeysV22));
        cfg = loaded;
    }
    if (version < 23) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV23, IM_ARRAYSIZE(kConfigKeysV23));
        cfg = loaded;
    }
    if (version < 24) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV24, IM_ARRAYSIZE(kConfigKeysV24));
        cfg = loaded;
    }
    if (version < 25) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV25, IM_ARRAYSIZE(kConfigKeysV25));
        cfg = loaded;
    }
    if (version < 26) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV26, IM_ARRAYSIZE(kConfigKeysV26));
        cfg = loaded;
    }
    if (version < 27) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV27, IM_ARRAYSIZE(kConfigKeysV27));
        cfg = loaded;
        if (!incoming.contains("uiLiquidBackgroundOpacity")) uiLiquidBackgroundOpacity=uiGlassOpacity;
    }
    if (version < 28) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV28, IM_ARRAYSIZE(kConfigKeysV28));
        cfg = loaded;
    }
    if (version < 29) {
        json loaded = cfg;
        applyMissingDefaults(kConfigKeysV29, IM_ARRAYSIZE(kConfigKeysV29));
        cfg = loaded;
    }
    // v30: interfaz sencilla por tarjetas y posicion automatica del nuevo boton cuadrado.
    if (version < 30) {
        uiLayout = 2;
        cgBubbleX = cgBubbleY = -1.0f;
    }
    storeConfig();
    } catch (const json::exception&) {
        cfg = previous;
        applyConfig();
        return false;
    }
    return true;
}
