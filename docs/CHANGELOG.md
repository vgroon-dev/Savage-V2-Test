# Changelog

## Build 97 → 172 (resumen desde el push anterior)

Push anterior: `9c4e77f`, Build 96 (2026-10-28). 45 archivos modificados y 49 nuevos. La config pasa de la v25 a la v29. El build 172 está instalado en el teléfono, pero casi nada está probado en juego (ver *Estado de pruebas*). El detalle de cada build está debajo.

### Nuevos
- **Shaders** (Visuales → Efectos, port del Shaders de Miu): máscara de jugadores y cristales compuesta antes de la UI. 12 rellenos (Sólido, Imagen, Humo azul, Degradado, Arcoíris, Holograma, Galaxia, Fuego, Escudo hexagonal, Brillo interno, Aurora, Cromo) y 9 contornos (Sólido, Arcoíris, Degradado, Neón, Hormigas, Eléctrico, Fuego, Doble, Cometa), más Pulso, Barrido de luz y Brillo exterior. Cubre tus manos, los ítems en la mano de los demás y la interfaz (joystick, botones, hotbar). Trae diagnóstico de un frame a logcat y respaldo al shader simple si el GPU no compila el de estilos.
- **Vista «Tarjetas»** del menú (Ajustes → Diseño del menú): una ventana con cabecera, buscador, barra de categorías con contador de activos y módulos en tarjetas de 1 o 2 columnas con favoritos. Los sliders no cambian con un toque suelto: se arrastran en horizontal o se escriben con doble toque.
- **AnchorAura → Motor Directo**, **AutoSand**, **AutoAnvil → Modo Rival** y **AutoBowRelease**: port de Asteroid. El Motor Directo manda las ItemUseTransaction armadas a mano, sin predicción del cliente.
- **Offhand → Motor**: Original, Modelo del servidor (por defecto), Directo (reenvío estilo Miu) y Doble. Suma tótem en la mano principal, prioridad del inventario sobre la hotbar, pausa de AutoHotbar mientras repone, y registro de tfails (logcat `GatyoOffhand`, `gatyo/offhand_tfails.txt`, chat y reporte en el menú).
- **Iris**: port del Iris de Gato Client (encantadora y afiladora, ciclos, recuperación y retirada de excedentes). Panel en Otros y ClickGUI, comandos `.iris`, perfiles y NBT por portapapeles. Ver [IRIS.md](IRIS.md).
- **AutoMapart y AutoMapart Studio**: imagen → mapart (CIEDE2000/RGB, dithering, 63 materiales, hasta 4×4 mapas). Constructor por franjas con caminata A*, colocación por lotes, base automática, alineación con la cuadrícula de mapas, hotbar automática y viajes a cofres, barriles y shulkers. El proyecto se guarda solo (`automapart.json` v2). Ver [AUTOMAPART.md](AUTOMAPART.md).
- **Liquid Glass** (Apariencia, opcional): shader de cristal de GatoClient en panel, ClickGUI, HUD, avisos y botones en pantalla. Fondo de la GUI refractado con perfil propio y pestañas *Controles y ventanas*, *Fondo de la GUI* y *Luz y movimiento*. Ver [LIQUID_GLASS.md](LIQUID_GLASS.md).
- **GatoAuraX, modo «Mente»**: aprende de cada rival qué rotación usar (entre 12 modos), cuándo pegar, a quién y cómo moverse, y lo guarda en `gax_mind.json`.
- **Visuales → Efectos**: Color del brillo de encantamientos, Anillo de objetivo, Anillos en el suelo y Flechas hacia jugadores fuera de pantalla.
- **Video de fondo** del panel: MP4/WebM/MKV/3GP/MOV de hasta 512 MB, con opacidad y volumen. Se pausa con el menú cerrado.
- **Animaciones al abrir y cerrar** el panel y el ClickGUI: 15 efectos, con curva y duración propias para abrir y para cerrar.
- **ArrayList**: se puede elegir qué módulos salen en la lista.
- **Botones en pantalla**: texto, tamaño, opacidad, forma y color propios para cada botón.

### Reescritos
- **PistonCrystal**: port completo del PistonAura de Miu (3 alturas × 4 direcciones, pistón corrido, apoyos de obsidiana, Chain, ID Predict, ciclo de redstone). El yaw del pistón tiene prioridad sobre las rotaciones de los demás módulos.
- **AutoAnchor**: AnchorAura de Miu, con una segunda revisión (daño, detonador, validación antes de mandar, Hole Support).
- **AutoBed**: BedAuraRewrite de Miu, con Terrain.

### Modificados
- **Efectos con profundidad** (build 163): el Anillo de objetivo y los Anillos en el suelo se dibujan en la pasada del mundo y quedan tapados por jugadores y bloques. Opciones nuevas para apagar la profundidad de cada uno.
- **Ambience**: el color de la niebla ahora también tiñe el cielo detrás del horizonte (hook de `getBrightnessDependentFogColor`, como en PC).
- **Skybox**: Girar cielo, Brillo, Saturación y las vueltas se aplican al instante en el shader. Solo Fuente, Imagen y Calidad regeneran el cielo, al soltar el control, con menos hilos y subiendo una cara por frame.
- **Configs**: se validan antes de cargar, se restauran si la carga falla y se cargan siempre sobre los valores por defecto, así las claves ausentes no heredan nada del perfil anterior. Las migraciones respetan los ajustes que ya estaban guardados.
- **Imágenes de HUD y fondo**: siempre en RGBA, decodificadas con Android y con un límite de 16 megapíxeles.

### Corregidos
- **Salto y gravedad sin módulos** (build 172): el hook de la fuerza de salto devolvía 0.42 fijo y nunca llamaba a la original; ahora la llama y solo suma el extra de *Salto*. Con la gravedad por defecto el hook ya no reescribe la velocidad vertical. Si el salto o el texto del juego siguen raros, la config guardada todavía tiene los valores cambiados: hay que volver a poner a mano Gravedad -0.08, Salto 1 y Tamaño del texto del juego 5.
- **Tarjetas**: un toque justo después de cerrar la ventana ya no cae en un slider o un interruptor, y un slider que no se dibujó al soltar el dedo ya no escribe su valor viejo (también en el ClickGUI).
- **And64InlineHook**: los ADRP/ADR/LDR literal hacia atrás se decodificaban sin signo y apuntaban 4 GB más arriba. Afectaba a cualquier hook con esas instrucciones al principio de la función; con Ambience apagado, dejaba la niebla negra.
- **Nametags**: con jugadores cerca, el cielo y la niebla salían de colores. El hook de `setupFog` pisaba su argumento float.
- **PopCounter**: tus pops ya no se cuentan al rival cuando el sonido de tu tótem cae cerca de él (knockback, strafe, ping alto). También se corrigieron la deduplicación entre sonido y evento, los pops rápidos y las atribuciones ambiguas.
- **Offhand**: confirma el stack de origen, reintenta según la latencia y se recupera después de consumir el tótem.
- **Switch Normal** (KillAura, GatoAuraX, +999 Aura): vuelve al slot anterior, también con los ataques nativos.
- **Chat automático**: los mensajes esperan en cola (hasta 128, separados 250 ms) si todavía no hay jugador.
- **Skybox**: el VAO/VBO del terreno se conserva desde el primer frame. Es una causa posible del SIGSEGV en Mali, sin confirmar.
- **Overlay en Mali-G52**: el backend de ImGui sube los buffers con `glBufferData`. Es una causa posible del SIGABRT del TECNO, sin confirmar; ver [FIX_CRASH_MALI_OVERLAY.md](FIX_CRASH_MALI_OVERLAY.md).
- **Iris y GatyoNet**: los hooks de vtable se instalan con permisos de datos RW (en Android salía `hooks 0/63`).

### Sin cambios netos
- **BypassFly** y **Noclip** quedan como en el Build 96. Los cambios de BypassFly de los builds 99 y 105 se revirtieron en el 150, porque el recorte por colisión congelaba al jugador con Noclip.

### Estado de pruebas
- **Probado en juego**: Shaders sobre los cuerpos y la interfaz (b165-b169; el corte a mitad del cuerpo y los cuadros de Fuego y Galaxia se arreglaron en b170-b171, sin probar todavía); el color de niebla de Ambience (b151); Color del brillo, Anillos en el suelo y Flechas (b148); Liquid Glass en los controles; y AutoMapart trayendo bloques del cofre (b136).
- **Problemas conocidos**:
  - **Anillo de objetivo**: crasheó en el build 148 y no se encontró la causa. El build 149 solo arregló que temblara lejos del origen del mundo.
  - **AutoMapart**: después del build 138, los shulkers se siguen registrando con coordenadas equivocadas.
  - `tools/test_regressions.py`: los stubs de fly y skybox están desactualizados y no compilan.
- **Sin probar en juego**: todo lo demás.

## Salto vanilla y sliders de Tarjetas a prueba de toques — 2026-11-06 (build 172)

- **Salto raro sin módulos**: el hook de la fuerza de salto (`JumpHack`, 0x9D8D7F0) devolvía 0.42 fijo y nunca llamaba a la original, ni siquiera en pánico. La original devuelve 0.2 con su bandera y le pregunta al JumpControl del mob si lo tiene. Ahora llama a la original y solo suma el extra de *Salto* cuando no está en 1.
- **Gravedad**: con la gravedad por defecto (-0.08) y sin FastFall, el hook ya no reescribe la velocidad vertical de todos los mobs cada tick (la cuenta en double no devolvía el valor exacto).
- **Tarjetas, sliders**: un toque suelto ya no cambia el valor; se mueven arrastrando en horizontal o con doble toque (teclado numérico). Los ajustes de página *Gravedad* (Movimiento) y *Tamaño del texto del juego* (Visuales) se aplican siempre, sin módulo, y un toque en su fila los cambiaba: el salto flotaba y el texto de Minecraft cambiaba de tamaño.
- **Tarjetas, cierre**: mientras la ventana se cierra animada no recibe toques. Antes un toque justo después de cerrar (el botón de saltar queda debajo) caía en un slider o un interruptor.
- **Sliders guardados** (ClickGUI y Tarjetas): un toque cuyo slider no se dibujó al soltar el dedo ya no escribe su valor viejo cuando el slider vuelve a aparecer.
- Sin probar en el teléfono.

## Shaders: fuego y galaxia sin cuadros, de cerca y cromo nuevo — 2026-11-06 (build 171)

- **Fuego y Galaxia en cuadros**: el tiempo de los efectos sale del reloj desde que se prendió el teléfono (hasta 3600 s), así que el ruido llegaba a coordenadas de decenas de miles. El hash `fract(p * 345.45)` ahí solo daba unos pocos valores distintos y el ruido salía en celdas escalonadas. Ahora es un hash entero (PCG) de los bits del float, igual de bueno con cualquier coordenada, y el tiempo de los estilos se repite cada 1000 s en vez de 3600. También mejora el Humo azul.
- **Fuego y Galaxia uniformes**: con la opacidad por defecto (0.8) tapan la piel por completo; antes se transparentaban los cuadros de la skin y las caras del modelo.
- **De cerca**: el patrón tiene un tope de tamaño (60 % del alto de la pantalla) y deja de agrandarse. Si la caja del jugador cruza la cámara, usa toda la pantalla; antes sus píxeles tomaban la caja de otro jugador lejano y el patrón se deformaba.
- **Cromo**: ya no usa normales del borde ni de la textura, que en la piel real daban manchas y dientes en las muescas de la silueta. Ahora es un cielo reflejado en bandas que siguen el alto del modelo, con una ondulación lenta, la luz de cada cara suavizada y un brillo en la silueta.
- `tools/shaders_gallery.sh`: `GALLERY_T` para renderizar con el tiempo grande del teléfono y una hoja de primeros planos (1.5, 0.9 y 0.55 bloques).

## Shaders: sin corte a mitad del cuerpo, Hormigas y Eléctrico más visibles — 2026-11-06 (build 170)

En el teléfono el origen del modelo de un jugador (`u_model[0]`) no está en los pies sino unos 1.4 bloques más arriba (T.y = -0.21 para un jugador a la altura de la cámara, igual que tu brazo en primera persona). La build 169 suponía los pies:

- **Corte en la mitad del cuerpo**: la caja de cada jugador (la que ancla degradados y patrones) quedaba del pecho para arriba, y abajo de ella el efecto pasaba a coordenadas de pantalla. Ahora la caja va de los pies (entre el tick anterior y el actual) a la altura del objetivo, centrada en T solo en horizontal. Además, un píxel fuera de todas las cajas usa la más cercana, así el patrón no se corta nunca dentro de un modelo.
- **Recorte de la composición**: también salía de T y podía dejar afuera la parte baja de las piernas. Ahora cubre el cuerpo entero desde los pies, más el dibujo mismo.
- **Hormigas**: rayas más gruesas, hueco más oscuro que la raya y un borde oscuro alrededor, para que se vean sobre cualquier fondo.
- **Eléctrico**: halo del segundo color pegado a la silueta, rayos más gruesos, más arcos y destellos.
- `tools/test_shaders.sh` [10]: modelo con el origen como en el teléfono; el recorte llega a los pies, la caja cubre de los pies a la cabeza y el degradado no salta entre filas. La galería usa el mismo origen.

## Shaders: estilos de contorno y de relleno — 2026-11-06 (build 169)

- **Relleno** (antes *Modo visual*) suma 9 estilos a Sólido, Imagen y Humo azul: Degradado, Arcoíris, Holograma (líneas, banda que sube, parpadeo y cortes), Galaxia (nebulosas y estrellas que titilan), Fuego (lenguas que suben, brasas y chispas), Escudo hexagonal (celdas que se encienden con una onda), Brillo interno, Aurora y Cromo (refleja un cielo con las normales del borde y de la piel). Cada uno tiene sus colores; la opacidad, la velocidad, la densidad del patrón y el *Relieve* (luz y piel del modelo mezcladas en el relleno) son comunes.
- **Estilo del contorno**: Sólido, Arcoíris, Degradado, Neón, Hormigas, Eléctrico, Fuego (llamas que suben desde el modelo), Doble y Cometa, con segundo color y velocidad.
- Los degradados y patrones van pegados a cada jugador: la composición recibe la caja en pantalla de cada objetivo (hasta 8), así que siguen al modelo y escalan con su tamaño. El *Barrido de luz* ahora baja por cada modelo y no por toda la pantalla.
- El contorno se calcula con la distancia a la silueta (anillos de muestras interpolados): borde suave del grosor exacto, sin los huecos del contorno anterior en partes finas.
- **Mapa de bloques** de 16 px: antes de componer se marca qué zonas tienen modelo cerca. El resto de la pantalla se descarta con una lectura, y la capa de mano e interfaz (pantalla completa) no paga los estilos donde no hay nada.
- Si el GPU no acepta el shader con estilos, se usa el de la build 168 y la línea de estado lo dice.
- `tools/test_shaders.sh`: [8] cada relleno y cada contorno con y sin mapa de bloques dan la misma imagen, sin errores GL y con el estado GL igual (también la unidad de textura 1); [9] respaldo al shader simple. `tools/shaders_gallery.sh` renderiza todos los estilos sobre dos Steves y arma hojas PNG.

## Shaders: ítems en la mano y HUD completo — 2026-11-06 (build 168)

Datos del diagnóstico de un frame en el teléfono: la mano usa el mismo FOV que el mundo (0.966). El ítem en primera persona se dibuja con un programa sin marcas de ítem (solo `u_model`), opaco, a 1.07 bloques de la cámara. El HUD también usa programas con `HudOpacity` sin `u_model`.

- **Ítem en tu mano**: entran los modelos sin marcas (con `u_model` y perspectiva, opacos, sin ser terreno) que están entre 0.3 y 1.5 bloques de la cámara.
- **Ítems en la mano de los demás**: esos mismos modelos entran cuando caen sobre un objetivo, con el margen de los ítems.
- **Interfaz**: suma los elementos del HUD sin posición (`HudOpacity` en ortográfica). Ya no depende de la cámara. Si se detecta pero la opción está apagada, la línea de estado lo avisa.
- `tools/test_shaders.sh`: ítem en la mano con el mismo FOV, transparente, lejos y en la mano del rival; HUD sin `u_model`.

## Shaders: interfaz y diagnóstico — 2026-11-06 (build 167)

- **Interfaz** (opción nueva, encendida): el joystick, los botones y los íconos de la hotbar con el mismo efecto. En el build 166 salía por accidente: esos dibujos usan materiales de ítem con posición 0 y se tomaban por la mano. Ahora se reconocen por su proyección ortográfica, y la opción los activa o desactiva.
- **Tus manos**: además de lo que queda pegado a la cámara, entra todo lo que se dibuja con el FOV de la mano, que es distinto al del mundo. Incluye los programas que se contaban como «mundo», sin tocar el terreno ni nada que use el FOV del mundo. La mano y la interfaz se componen juntas en una sola capa.
- **Diagnóstico de un frame** (botón en Visuales → Efectos → Shaders, y una vez solo a los 8 s): manda a logcat cada dibujo del frame en orden, con su tipo, banderas de material, posición, proyección y FOV.
- `tools/test_shaders.sh` suma la vista de la mano con otro FOV, un programa de mundo con el FOV de la mano, la interfaz con y sin la opción, y el diagnóstico.

## Shaders: manos — 2026-11-06 (build 166)

- **Tus manos** (opción nueva, encendida): en primera persona, tu brazo y lo que tienes en la mano llevan el mismo efecto que los demás. Se componen después del mundo y antes de la interfaz. Reemplaza a «Ítem en la mano».
- **Lo que sostienen los demás**: los bloques en la mano (materiales MeshFallback) y los ítems con su propio modelo (tótem, escudo) entran con el modelo del jugador. Los ítems instanciados (matriz en `i_data1..3`) se ubican con una copia del buffer de instancias (hooks de `glBufferSubData`/`glBufferData`) y entran desde el segundo frame en que aparece el buffer.
- La línea de estado muestra las manos por segundo. logcat registra los dibujos que quedan cerca de un objetivo sin entrar (`shaders: cerca pero afuera`).
- `tools/test_shaders.sh` suma bloque en la mano, ítem instanciado y orden mundo → mano → UI.

## Shaders (port del Shaders de Miu) — 2026-11-06 (builds 164-165)

Módulo nuevo en **Visuales → Efectos** (y en el ClickGUI): los efectos del módulo Shaders de `Miu(1).dll` («Player and crystal visual effects») sobre los modelos de jugadores y cristales.

- **Modo visual**: Contorno, Sólido, Imagen (el modelo con su piel, también detrás de paredes) y Humo azul. Cada uno tiene su color, opacidad y grosor de contorno.
- **Efectos**: Pulso (opacidad mínima y máxima, velocidad), Barrido de luz (una franja que baja por el modelo) y Brillo exterior (color, intensidad y radio).
- **Objetivos**: jugadores, cristales, tu jugador en tercera persona y el ítem en la mano en primera persona. *A través de paredes* apagado usa la profundidad del juego.
- Cómo funciona: cada dibujo del juego sobre un objetivo se repite en una máscara (reconocido por `u_model[0]` contra los pies del objetivo, publicados en cada tick). La máscara se compone antes de la UI con el shader de Miu, pasado de HLSL a GLSL ES 3.00. Todo el estado GL se guarda y se devuelve.
- La línea de estado muestra los objetivos, los dibujos marcados y las capas compuestas por segundo, y dónde se compuso. Si algo no coincide, logcat lo indica (`Gatyo` / `shaders:`).
- Prueba en el host: `bash tools/test_shaders.sh` (EGL de Mesa + ASan/UBSan). Cubre la copia a la máscara, la composición, el modo con profundidad, los disparos y que el estado GL quede igual. Falta probarlo en el juego.

## AnchorAura Directo, AutoSand, AutoAnvil Rival y AutoBowRelease (port de Asteroid) — 2026-11-06 (builds 160-162)

Port fiel de cuatro módulos del código de TheNewAsteroid (`asteroid/` en el repo), en `directauras_gatyo.h` y `cpvp_combat_gatyo.h`. Compilado en el 160. El 161 suma el Offhand final y el 162 la vista Tarjetas; el APK que hay que instalar es el del 162. No está instalado ni probado en juego.

- **AnchorAura → Motor Directo** (selector *Motor*, Calculado sigue siendo el port de Miu). Toma al rival más cercano dentro de Place Range (o a vos con Self Test) y la primera de 6 celdas fijas junto a su cabeza que se pueda construir. En el mismo tick manda tres ItemUseTransaction armadas a mano y sin predicción del cliente: coloca el anchor contra un vecino, hace clic con glowstone y después con el anchor. Luego espera Place Delay. El render es una caja que crece y se achica.
- **AutoSand** (nuevo) y **AutoAnvil → Modo Rival**: arena o yunque sobre la cabeza del rival (cabeza, encima o los costados de la cabeza) por `buildBlock`. Tienen Pause, Support (pilar de obsidiana en x+1; como en el original, solo rellena si el pilar ya tiene algún bloque), Bed (segundo bloque en x+1) y Once.
- **AutoBowRelease** (nuevo): mientras mantenés el arco, lo suelta a los Delay ticks y lo vuelve a usar. En el celular no hay "clic derecho apretado": el mantener sale de los hooks de `baseUseItem` y `releaseUsingItem`.
- Offsets nuevos (IDA): ItemUseInventoryTransaction (vtable `0x103EDDE8`, 224 bytes, descriptor `0xCCD0F5C`), runtime ID del bloque en `Block+0x12C`, `Player::getItemUseDuration` `0xCE0AF1C`, `BlockType::canBeBuiltOver` (slot 98 de la vtable). El slot 12 del GameMode (`0xCCC4438`) es `baseUseItem`.
- Diferencias con el original: se descartan las dos celdas sin inicializar del AnchorAura, que apuntaban a la posición 0,0,0 del mundo. Los módulos respetan Pánico y el menú.

## Animaciones al abrir y cerrar el panel — 2026-11-06 (build 157)

- 15 efectos: Fundido, Zoom, Emerger (sale del punto tocado), Deslizar, Volteo 3D, Giro 3D, Persiana, Barrido de luz, Iris, Disolver, Pixelar, Glitch RGB, Onda, Remolino y Ninguno.
- **Panel**: el cuerpo se anima y la barra de título queda quieta; se pliega cuando termina el efecto. Si se toca a mitad del cierre, se revierte sin saltos.
- **ClickGUI**: las ventanas salen en cascada desde la burbuja y vuelven a ella al cerrar; después la burbuja aparece con un rebote.
- Ajustes separados para abrir y cerrar: efecto, curva y duración. Están en Apariencia, debajo de *Velocidad de animación*, y en el ClickGUI dentro de *Animaciones*.
- El panel se dibuja en una textura solo mientras se anima; quieto no cuesta FPS. El desenfoque de Android y la zona táctil siguen la animación. Si no se puede crear la textura, usa un fundido simple.
- Build 157 instalado, sin probar en juego.

## ArrayList y botones en pantalla — 2026-11-06 (build 156)

- **ArrayList**: desplegable *Módulos en la lista* con una casilla por módulo, agrupadas por página, y botones *Mostrar todos* / *Ocultar todos*. Está en la página HUD y en el ClickGUI. Se guarda por nombre de módulo (`alHidden`), así que no depende del orden de los módulos.
- **Botones en pantalla**: *Editar* en cada botón, con texto propio, tamaño, opacidad, forma (Automática, Píldora, Redondeada, Cuadrada, Círculo), color propio y *Restablecer estilo*. El estilo solo se guarda si se cambió, y los builds anteriores siguen leyendo los botones.
- Build 156 compilado, sin instalar ni probar.

## Video de fondo del panel — 2026-11-06 (build 155)

- Interruptor *Video de fondo* en Apariencia → Fondo y en el ClickGUI, con *Elegir video…*, opacidad (0,6), volumen (0 = sin sonido), *Reiniciar video* y una línea de estado.
- Lo reproduce el MediaPlayer de Android en bucle y lo copia a una textura. Mientras tiene imagen reemplaza a `fondo.png`, y el Liquid Glass también lo refracta.
- Se pausa al cerrar el menú y suelta el decodificador a los ~30 s; al volver sigue donde iba y muestra el último cuadro mientras carga.
- El video se guarda como `fondo.<ext>` en la carpeta de Gatyo. Build 155 compilado, sin probar.

## Niebla negra con Ambience apagado — 2026-11-06 (build 154)

- Causa: And64InlineHook decodificaba sin signo los ADRP/ADR/LDR literal hacia atrás. La copia de la función de niebla leía sus constantes (0,94 y 0,06) 4 GB más arriba, donde había ceros. Corregido en las tres variantes, y comprobado en la PC con las instrucciones reales de la función.
- También arregla cualquier otro hook con esas instrucciones al principio de la función; no se revisaron uno por uno.
- Build 154 instalado, sin probar en juego.

## Cielo de colores con Nametags y pops propios contados al rival — 2026-11-05 (build 153)

- **Nametags**: `setupFog` recibe el alpha del frame en `s0`, y el hook lo declaraba solo con punteros. Nametags, Efectos y Skybox corren antes del original y pisaban ese registro, así que la niebla y el cielo salían con un alpha basura. El hook ahora declara el float y lo pasa intacto.
- **PopCounter**: el servidor pone el sonido de tu tótem donde te veía él, un ping atrás. Ahora se guardan tus posiciones de los últimos 500 ms y un sonido a 3 bloques o menos de ese recorrido cuenta como tuyo, aunque el rival esté más cerca.
- Build 153 instalado, sin probar en juego.

## Ambience: color de niebla y Skybox sin saltos en la GUI — 2026-11-05 (builds 151-152)

- **Niebla**: antes solo se cambiaba el uniform `FogColor`, y el fondo detrás del horizonte seguía con la niebla vanilla. Ahora se engancha `OverworldDimension::getBrightnessDependentFogColor`, como en PC. Nether, End y agua siguen usando el uniform.
- **Skybox**: la línea «Generando el cielo…» aparecía y desaparecía y movía los sliders. Ahora el espacio queda reservado. Girar, brillo, saturación y vueltas van en el shader; solo Fuente, Imagen, Calidad y el color del tema regeneran el cielo, 0,35 s después de soltar, con hasta 3 hilos de baja prioridad y subiendo una cara por frame.
- El usuario confirmó que el color de niebla funciona.

## BypassFly vuelve al Build 96 — 2026-11-05 (build 150)

- `fly_gatyo.h` vuelve a la versión del commit `9c4e77f`: velocidad 2 cerca de bloques o agua y 0 al soltar el joystick. Se pierden los cambios de los builds 99 y 105.
- Arregla el Noclip: el BypassFly anterior ponía la velocidad en 0 en cuanto la caja tocaba un bloque sólido, y con Noclip el jugador se quedaba congelado. `BypassFlyClipVelocity` se queda solo para AutoMapart.

## Visuales → Efectos — 2026-11-05 (builds 147-149)

- **Color del brillo**: el brillo de los encantamientos toma el color de la paleta, un arcoíris o un color fijo, con intensidad y opción para el inventario y la hotbar.
- **Anillo de objetivo**: sobre el último jugador atacado (o el más cercano). Estilos Halo, Órbita y Suelo.
- **Anillos en el suelo**: al saltar, al caer y al golpear, con un botón *Probar*.
- **Flechas fuera de pantalla** hacia los jugadores que no se ven.
- Build 149: el anillo y los anillos del suelo se calculan relativos a la cámara; lejos del origen (x ≈ −964 000) temblaban.
- Build 148 instalado. Probados en juego el brillo, los anillos del suelo y las flechas. **El Anillo de objetivo crasheó** y la causa sigue sin encontrarse.

## Liquid Glass: fondo de la GUI sin efecto holograma — 2026-11-05 (builds 144-146)

- El fondo de la GUI se veía como un holograma: la opacidad era el alpha de salida, así que el juego se veía nítido debajo de la copia refractada. Ahora el panel es sólido y la opacidad solo cambia tinte, contraste, brillo y reflejos.
- Build 145: se quitó la imagen doble (nunca se mezcla la escena refractada con la sin refractar).
- Build 146: la opacidad ya no toca la refracción, la curvatura ni el desenfoque; con opacidad 0 queda un cristal transparente. Las opciones dejan de estar en desplegables anidados y pasan a tres pestañas.
- Build 146 instalado, sin probar en juego.

## GatoAuraX: modo «Mente» — 2026-11-05 (builds 139-143)

- Nuevo modo de rotación 23, **Mente**. Cada tick registra golpes acertados (por el hurtTime del rival), golpes recibidos, pops, muertes, saltos y cambios de dirección, y mide solo la demora por ping.
- Aprende por rival (Thompson sampling) y guarda lo aprendido en `gax_mind.json`. Con rivales nuevos usa un perfil general; lo aprendido contra el jugador falso queda aparte.
- Decide la rotación (12 modos, empezando por la tabla de HvH God), cuándo pegar (ya, sincronizado con el hurtTime o esperando el crítico), a quién (prioriza al que te pega y al de poca vida) y las maniobras (orbitar, cambiar de dirección, separarse, entrar, retirarse), con w-tap y saltos.
- Movimiento: apagado, asistido (solo mientras mueves el joystick) o total, con protección de bordes. Config v29 (`gaxMind*`).
- Build 143 compilado, sin probar en juego.

## AutoMapart: registro de shulkers — 2026-11-05 (build 138)

- Al tocar un contenedor se lee el bloque real del mundo en la posición tocada, en vez del que pasa el juego.
- Si el toque no llega, al abrirse la pantalla se registra el shulker o cofre pegado al último bloque tocado (antes, el más cercano a los ojos).
- Build 138 instalado. **Sigue sin resolverse**: las coordenadas guardadas no coinciden con las de los shulkers.

## AutoMapart: el cofre se cierra, varios cofres / barriles / shulkers por material — 2026-11-04 (build 137)

- **La pantalla del cofre no se cerraba.** La petición de cierre la consumía el sondeo de Java aunque no se cumpliera la condición, y si el «atrás» no hacía nada no se volvía a pedir. Ahora el nativo solo la consume cuando puede entregarla, y mientras la pantalla siga abierta se pide de nuevo cada 0,7 s. Causa exacta en el dispositivo sin confirmar.
- **Varios contenedores por material** (cofres, barriles y **shulkers**; usan el mismo controlador de pantalla que el barril): *Anadir otro* en la pestaña Cofres, cada uno con su *Quitar*. El viaje visita el más cercano y solo pasa al siguiente si aún falta material; los vacíos se marcan por contenedor. Se guardan y exportan con el proyecto (formato compatible: varias entradas del mismo material).
- Build 137 compilado, pendiente de instalar y probar.

## AutoMapart: velocidad, ruta por franjas, hotbar completa, cofres con A* y guardado de todo — 2026-11-04 (build 136)

Tras la primera prueba construyendo la plataforma: lento en manual y en automático, mal alineado (había que moverlo a mano), a los cofres iba en línea recta, el camino a la esquina era ineficiente, se paraba al traer bloques del inventario (y al reanudar sí los traía) y no había guardado completo.

- **Colocación por lote al alcance.** Cada tick coloca todo lo construible en alcance (hasta *Bloques por tick*, 6 por defecto) en vez de una sola fila en orden. Lo enviado ya no frena la obra: se confirma a los 0,5 s y, si el servidor lo quita, la celda vuelve a la lista (3 intentos, luego otra pasada). Hasta *Bloques sin confirmar* (32, máx. 64) en vuelo. En **manual** coloca todo lo que tengas al alcance donde estés.
- **Ruta por franjas.** El diseño se corta en franjas de 2·R+1 filas (R según el alcance: 7 filas con 3,8). Camina por la fila del medio y construye la franja entera de pasada, alternando el sentido. La fila por la que camina se reserva y se construye detrás de él. Empieza por la **esquina más cercana** y construye lo que pasa de camino. Al final aparta los pies de la última celda.
- **Caminar con A\*.** La búsqueda anterior era codiciosa (iba derecho al objetivo, 512 nodos, ±32 bloques). Ahora es A* real (hasta 40 000 nodos, unos 700 por tick, margen de 48 bloques) con escalones de ±1, seguida en líneas rectas donde el suelo lo permite. Velocidad configurable (0,24 bloques/tick). Se pausa si en 12 s no se mueve o en 15 s no se acerca a la meta.
- **Hotbar.** Los slots elegidos (los 9 por defecto) se llenan en segundo plano con lo que viene; en la base, **todos con el bloque de la base**. Un cambio sin confirmar **se reintenta** (antes se pausaba: era lo de «si lo reinicio sí lo trae») y nunca se usa como destino un slot del que se colocó hace menos de 1 s. Solo pausa tras 4 rechazos seguidos.
- **Cofres.** Al quedarse sin un material va a los cofres y trae **todo lo que le falta de esa capa**: cada material con menos de un stack, hasta *Stacks por material y viaje* (27) y lo que la obra aún necesita. Visita los cofres del más cercano al más lejano; si un cofre no se abre, vuelve a hacer clic.
- **Guardado de todo.** `automapart.json` v2 guarda todos los ajustes, el diseño (bloques), el progreso de cada capa (celda por celda), la ruta, el origen, los cofres y los contadores. Se guarda solo (al cambiar ajustes, cada 20 s construyendo, al pausar, al registrar cofre y al salir del mundo) con copia `.bak`, y **se carga al abrir el juego**. *Continuar obra guardada* confirma el origen y sigue. *Exportar/Importar archivo* lleva también la imagen. Los proyectos v1 se siguen cargando.
- Salir del mundo ya no borra los cofres; solo pide confirmar el origen. Celdas ocupadas por otro bloque: se saltan y se informan al final (con 24 o más se pausa, porque probablemente el origen está mal).
- Vista previa *Progreso* (lo construido en color, lo pendiente oscuro, azulado si ya tiene base), siguiente parada, tiempo construyendo, ritmo por minuto y contadores nuevos en *Estado*.
- Simulación (mismo mundo y física simplificada; no es el servidor real): 32×32 pasó de 11 369 ticks a 800; en 128×128 el código anterior se paraba a los 393 bloques con «No hay camino seguro» y el nuevo termina en unos 11 500 ticks (~9,6 min).
- Pruebas reescritas (`tools/test_automapart.sh`, ASan/UBSan): lote y tope por tick, gasto del stack, reintentos, celdas ocupadas, hotbar con reintentos y llena, viajes con varios materiales y cofres, A* rodeando una pared, ruta por franjas, reanudar, verificación con reparación, base sobre el vacío, guardar/cargar/exportar/importar. Build 136 compilado, **sin instalar ni probar en el dispositivo**.

## AutoAnchor: segunda revisión contra el AnchorAura de Miu — 2026-11-03 (build 134)

Comparado otra vez función por función (tick `0x180094320`, acción `0x1800952F0`, daño `0x180093490`, búsqueda de cara `0x180091DC0`, apoyo `0x180092590`). La estructura ya coincidía; se corrigió lo que no:

- **Daño**: ahora es el del original: distancia al centro de la caja / 10, exposición, `((i² + i) / 2 · 80 + 1)` y la armadura (4 % por punto, mínimo 20 %). Antes se restaba además una protección estimada (5 por pieza) y se redondeaba hacia abajo, así que el daño salía bastante menor y cambiaban qué celdas pasaban Min Damage / Self Damage y su orden.
- **Detonador**: el primer slot de la hotbar (salteando los del anchor y el glowstone) que esté vacío o tenga algo que no sea anchor ni glowstone, como el original. Antes se prefería un ítem que no fuera bloque y no se usaban los slots vacíos.
- **Ajustes ocultos fuera**: el tick dejaba pasar `aaDelay` (espera en ticks), `aaRotate` (mirar al anchor) y `aaSwitch` (modo de cambio) del config viejo aunque ya no se veían en el menú. Ahora el cambio de slot es siempre el del original (slot + MobEquipment y se vuelve al de antes) y no hay ni espera en ticks ni rotación.
- **Validación antes de mandar**: los apoyos de obsidiana tienen que estar al alcance (Place Range), no tocarte ni al rival, tener dónde hacer clic (contando los apoyos anteriores de la misma acción) y tiene que alcanzar la obsidiana; la cara del anchor se busca también antes de mandar nada. Antes los apoyos se mandaban y recién después se veía si el anchor tenía dónde ir.
- **Hole Support**: si un paso k no funciona se prueba el k+1 (antes se cortaba en el primer bloque macizo de cada dirección).
- **Candidatos**: un anchor ya puesto no pasa por la revisión de que toque al rival o a ti (igual que el original). Ya no hay excepción de daño propio en creativo.
- **Caras para colocar**: un bloque reemplazable (pasto, nieve fina, plantas) ya no cuenta como apoyo para el clic.
- Rangos de los sliders como el original: Range 2–12, Place Range 2–6, Min/Self Damage 0–20.
- Quedan a propósito: colocación por buildBlock (no paquetes crudos), los bloques con interacción nunca se usan como cara, y el tope de daño propio que nunca deja que la explosión te mate.
- Build 134 compilado (APK listo), **sin instalar**.

## PistonCrystal: reescrito según el PistonAura de Miu — 2026-11-03

El PistonAura de `Miu(1).dll` («Rabbit piston and crystal aura», tick `0x1800C9070`) es el módulo que en Gatyo se llama **PistonCrystal** (mismos ajustes); el PistonCrystal anterior era una versión simplificada. PistonAuraBlock corresponde al HoleKick de Miu y no se tocó.

- **Armado**: busca en 3 alturas (con *Head*, desde la altura de la cabeza del rival) × 4 direcciones el cristal pegado a la columna del rival, con el pistón detrás **recto o corrido un bloque a cada costado** y la redstone detrás del pistón. Revisa la orientación del pistón (si estás a menos de 2 bloques puede salir vertical), entidades, alcance a la cara, que la redstone tenga dónde apoyarse, OnlyClear (pared opuesta sin bloques a prueba de explosiones) y HeadClipCheck. Orden: ítems que faltan, altura/pistón corrido, apoyos necesarios, base ya puesta, distancia y lado despejado.
- **Apoyos**: si la base del cristal o el pistón no tienen dónde apoyarse, una búsqueda en anchura (radio = PlaceRange) arma el camino de obsidiana desde el bloque macizo más cercano; cada obsidiana tiene 250 ms de enfriamiento.
- **Colocación**: el pistón solo se coloca cuando el paquete de movimiento ya salió con su yaw (pitch 0); después van cristal y redstone en el mismo tick. *Delay* cuenta ticks entre grupos (el primero no espera). El pistón se coloca con la rotación del armado aunque la cámara mire a otro lado.
- **Ciclo**: con la cabeza del pistón extendida y sin cristal, rompe la redstone (startDestroyBlock cada 250 ms; con PacketMine encendido, PacketMine la termina) para retraerlo y repite. Sin rival, rompe la redstone y luego el pistón de ese armado. Si el estado no cambia en 8 pasos y 1 s, o fallan 4 colocaciones, el armado va 1 s a la lista negra.
- **Golpe**: cristales sobre la base, sobre la base de la cadena o pegados al rival; *PacketBreak* por paquete (si falla, golpe normal), *SendDelay*/*RotateDelay*, mira al cristal. **ID Predict** golpea los cristales vistos y luego los IDs que siguen al mayor visto (*Packets*).
- **Chain**: si la explosión principal no te alcanza (más de 4 bloques o sin línea de visión), pone un cristal extra pegado al rival, visible para ti y con daño propio estimado menor que *MaxMyChainDamage* (100 = sin tope).
- **AutoSwitch**: se enciende solo cuando el rival lleva *AutoSwitchStillTicks* ticks en la misma celda y hay armado, y se apaga si deja de haberlo.
- Ajustes nuevos: SpoofMode, Item Switch, Range (separación entre cajas), Head, HeadClipCheck, AutoSwitchStillTicks, ID Predict, Packets, SendDelay, RotateDelay, PacketBreak, Render y ChainRender. *PlaceMode Packet* no se portó (Gatyo coloca siempre por buildBlock); *InventorySlot* trae el ítem a la hotbar y lo usa el tick siguiente (Android no deja elegir un slot del inventario).
- Build 133 instalado en el dispositivo. **Pendiente de prueba en juego.**

## AutoAnchor y AutoBed: reescritos según AnchorAura / BedAuraRewrite de Miu — 2026-11-03

Portados con IDA desde `Miu(1).dll` (AnchorAura `0x180094320`, BedAuraRewrite `0x18009D930`), manteniendo el motor de clics de Gatyo.

- **AutoAnchor**: sin máquina de estados; cada tick evalúa de nuevo y hace una acción. Exige anchor **y** glowstone en la hotbar. Candidatos = las 13 celdas alrededor de cada rival (tabla idéntica a Miu), alcance medido al centro de la celda, daño por rival/propio. Orden: «hoyo» primero, luego `daño − 0.75·propio`. Se prueba cada candidato hasta que uno funciona; **ID Predict** ahora sí se usa (colocar+cargar+detonar en el mismo tick; apagado, el tick termina al colocar y el anchor ya puesto se carga y detona en el siguiente). Hole Support Horizontal/Vertical busca el bloque macizo en las 4 direcciones y rellena con obsidiana. Action Delay en ms. Detona con un ítem que no sea bloque si lo hay (evita apilar anchors).
- **AutoBed**: celdas por rival en cubo ±Proximity × (−5..+3), celda válida/cabeza/daño (radio 12, distancia desde la base de la caja) según Miu, Phase Place, esquina diagonal, orden por daño, celda de los pies del rival siempre candidata, Safety (Ratio/Danger Damage), Priority Distance/Damage y rotura de camas dentro de Break Dist. Se conserva la fase de apuntado de Gatyo (el yaw llega un tick antes).
- **Terrain del BedAura** (Miu `0x18009CBC0`/`0x18009C6C0`/`0x18009C0F0`/`0x18023AF20`, build 130): si ningún rival tiene cama posible, busca en ±Terrain Proximity un piso de aire sin entidades con vecino para la cabeza, elige el de más daño (≥ Terrain Damage) y pone obsidiana en el piso y en el de la cabeza; sin apoyo, tiende un bloque desde el macizo más cercano. Respeta Delay. *Packet Place* se ignora (Gatyo no tiene colocación por paquete crudo).
- Daño propio: en el build 130 se quitó el filtro a pedido y en el 131 se volvió a poner (Self Damage y nunca si te mataría, en AutoAnchor y AutoBed). Build 131 instalado en el dispositivo; **pendiente de prueba en juego.**

## AutoMapart: la base crece alrededor del jugador (como Platform) — 2026-11-03

- La capa base coloca primero lo que tiene al alcance y donde apoyar (lo más cercano antes) y solo camina cuando no queda nada, en vez de ir celda por celda en serpentina. Sobre un 128×128 vacío ya no hace falta un camino hasta la esquina noroeste: basta un bloque bajo los pies y la base se extiende desde él. Antes salía «No hay camino seguro» antes de colocar nada.
- Sin ningún bloque bajo los pies el mensaje es ahora «Nada que pisar ni donde apoyar la base…» (con AirPlace sí construye en el aire). Criterios del camino seguro documentados.
- Pruebas nuevas (vacío con un bloque, flotando sin apoyo, flotando con AirPlace), comprobadas por mutación contra el código anterior. **Pendiente de prueba en el dispositivo.**

## AutoMapart: indicador de la cuadrícula de mapas — 2026-11-03

- Muestra en qué cuadro de 128×128 estás, tu posición dentro de él, un recuadro a escala con el diseño y si el origen está alineado con la cuadrícula. Sale en el Studio (*Construcción*) y sobre el juego con el Studio cerrado (ajuste propio, guardado en el proyecto).
- Matemática de cuadrícula (`mapIndex`, `cornerOffset`) con pruebas, incluidas coordenadas negativas. **Pendiente de prueba en el dispositivo.**

## AutoMapart: inventario y registro de cofres — 2026-11-03

- El recuento del inventario ya no depende de tener el módulo activo ni una obra en marcha. El Studio lista lo que el juego ve (*Elegir de mi inventario*) y, si el bloque de la base no aparece, indica los nombres que sí ve.
- *Registrar cofre* aparta el menú y deja una franja con *Cancelar*; al registrar vuelve el Studio. Cada toque queda en el registro mientras se registra. Plan B: si el gancho de uso nunca ha visto un cofre, la pantalla de cofre abierta cerca del jugador vale para registrar y para reponer.
- Pruebas nuevas, comprobadas por mutación. **Pendiente de prueba en el dispositivo.**

## AutoMapart: alineación con la cuadrícula de mapas — 2026-11-03

- La referencia de origen por defecto pasa a ser la **cuadrícula de mapas**: la esquina noroeste cae en el cuadro de 128×128 que contiene al jugador, y el mapa vacío creado dentro del diseño lo cubre exacto. El aviso anterior («en Bedrock no hace falta cuadrícula») era una suposición sin verificar; en el binario 1.21.111 el origen por defecto de un mapa nuevo es `floor((pos+64)/128)*128`.
- El mensaje de *Usar mi posición* indica el centro del mapa resultante. Dos ajustes del mundo pueden variar la fórmula y no se resolvieron. **Pendiente de prueba en el dispositivo.**

## AutoMapart: base automática — 2026-11-03

- **Base automática** a Y-1 bajo toda la huella con el bloque que se elija (lista rápida o id libre). Respeta el suelo sólido existente, construye sobre agua/plantas, crece desde el apoyo disponible (celdas sin vecinos se revisitan en otra pasada) y se verifica antes de empezar el mapa, sin detenerse entre capas.
- **Cofre propio para la base** (compartido con el material del mapa si es el mismo bloque) y **varios stacks por viaje** al cofre (1–27, por defecto 4): una base de 128×128 son 256 stacks. El cofre se cierra al cumplir los stacks, quedarse sin hueco o sin más material.
- Progreso, ETA, vista previa, HUD, proyecto (`baseMode`, `baseBlock`, `refillStacks`, cofre `@base`), CSV y lista de verificación cuentan las dos capas. Con la base activada, *Usar mi posición* acepta estar sobre el vacío.
- Pruebas: base completa en orden, suelo existente, crecimiento desde un único apoyo, sin apoyo, AirPlace, validación de ids, cofre compartido y restock multi-stack; comprobadas por mutación. **Pendiente de prueba en el dispositivo.**

## AutoMapart Studio y correcciones del colocado — 2026-11-03

- Nueva interfaz propia, **AutoMapart Studio** (ventana aparte, como el editor de HUD): vista previa con progreso, pestañas Imagen/Bloques/Construcción/Cofres/Estado, regeneración automática, ETA y HUD de progreso con la ventana cerrada. La tarjeta del módulo queda compacta.
- Origen: Y desde el primer bloque sólido bajo los pies (antes `floor(AABB)` podía dejar la capa dentro del suelo y pausar la obra en la primera celda) y tres referencias (esquina en mi bloque, centrado, cuadrícula Java).
- Colocación: se construye sobre plantas/nieve/líquido, las entidades aplazan la celda en vez de agotar intentos, una sola animación de MobEquipment por tick, rotación silenciosa y golpe tras colocar, ventana de 8 por defecto.
- Verificación final en orden de serpentina sin reiniciarse tras cada reparación; reanudar ya no camina hasta celdas terminadas.
- Diagnóstico: fase, contadores y registro de eventos (también en logcat `GatyoMapart`) y mensajes de pausa con coordenadas.
- Pruebas: nuevos escenarios del runtime, comprobados por mutación (Y del origen, saltar celdas hechas antes del alcance y orden de verificación). **Pendiente de prueba en el dispositivo**, incluida la disposición táctil del Studio.

## Iris: hooks en Android — 2026-10-30

- Corregido `ABI lista | hooks 0/63`: las vtables se modifican con permisos de datos RW, sin solicitar ejecución, y se restauran sus permisos originales.
- La captura compartida de GatyoNet usa el mismo instalador. Se conserva el encadenamiento del dispatcher de texto.
- Diagnóstico específico de firmas, dispatchers y permisos. Reproducción del error `EACCES` en el teléfono y comprobación de los ocho slots reales en un proceso aislado; pruebas de restauración y reversión de punteros con ASan/UBSan.

## Iris — 2026-10-30

- Port de Iris de Gato Client `9887d1d` a Bedrock Android 1.21.111 arm64: ventanas de encantadora/afiladora, tres disparos, modelo de inventario, ciclos, recuperación y retirada de excedentes.
- Panel táctil en Otros y ClickGUI, comandos locales `.iris`, perfiles y portapapeles Android con alternativa de edición JSON NBT.
- Adaptador nativo contrastado con IDA, firmas de ABI y pruebas de ciclo completo con ASan/UBSan. Prueba dentro del juego y persistencia remota pendientes; ver [IRIS.md](IRIS.md).

## Liquid Glass: selección y refracción del fondo — 2026-10-30

- Selección lateral calculada con el rectángulo real de cada fila y padding compartido; se corrige el desplazamiento horizontal y el recorte del extremo derecho.
- Animación por índice de fila para mantener la posición al cambiar escala, métricas del texto, idioma y búsqueda.
- Curvatura asférica en el interior de superficies grandes y fondo de GUI; el efecto desplaza la imagen también lejos del bisel. Desenfoque adaptado para conservar detalle en la refracción.
- Nuevo ajuste de curvatura general e independiente para el fondo, guardado en configuración v28 y aplicado en copia/preajustes.
- Pruebas con la barra lateral real y textura de coordenadas para distinguir deformación geométrica de cambios de color.

## Liquid Glass: fondo de GUI y personalización — 2026-10-30

- La imagen y los efectos del fondo pasan por una capa independiente y el shader de cristal antes de dibujar títulos y controles. Funciona en el panel, la presentación y el ClickGUI.
- Perfil del fondo vinculado o independiente, con opacidad, color RGB, material, refracción, bisel, desenfoque, brillo, viveza, contraste, lupa, dispersión, reflejos y redondeo.
- Nuevos ajustes generales de opacidad, color, brillo, desenfoque y redondeo de controles/ventanas. Cuatro preajustes por perfil y copia del material general al fondo.
- Configuración v27, conservación de la opacidad de perfiles anteriores y restablecimiento de Apariencia.
- Pruebas de GPU sobre la página real de ajustes, imagen y animación refractadas, transparencia, independencia de perfiles, framebuffers y recursos del fondo.

## Liquid Glass opcional en Apariencia

- Port del shader de GatoClient a OpenGL ES 3: refracción convexa, bisel, dispersión RGB, luz, sombra, fusión de formas y huecos.
- Material Apple en panel, navegación, controles, ventanas, ClickGUI, avisos, HUD y botones en pantalla; opciones de calidad y material, resortes y movimiento reducido.
- Captura asíncrona de la superficie del juego, alternativa de compatibilidad y recuperación del contexto gráfico.
- Configuración v26, perfiles y restablecimiento de Apariencia. Pruebas de GPU, configuración e interacción: `tools/test_liquidglass.sh`.
- Detalles y límites de la captura: [LIQUID_GLASS.md](LIQUID_GLASS.md).

## AutoMapart — 2026-10-29

- Nuevo panel en Construcción y ClickGUI: importación de imágenes, conversión asíncrona CIEDE2000/RGB, dithering, ajustes de imagen, presets y selección de 63 materiales.
- Mapas planos de escala 0, hasta 4×4 mapas; comparación de vista previa, recuentos, exportación CSV y proyecto persistente.
- Constructor con recorrido serpentino, navegación a pie acotada, registro de cofres por material, reposición selectiva y verificación de colocaciones. Pausas ante conflictos, rechazos y cambios de mundo.
- Pruebas del conversor y del runtime real con simulación y ASan/UBSan. Falta prueba en dispositivo; ver [AUTOMAPART.md](AUTOMAPART.md) para requisitos y límites.

## Build 105 — 2026-10-29

- BypassFly: conserva la velocidad configurada al volar sobre terreno o paralelo a paredes. Se elimina el limite general de 0.28 horizontal y 0.42 vertical.
- El frenado actua por eje ante obstaculos en la trayectoria, con 0.25 bloques de anticipacion. La cercania al terreno conserva la fase de ascenso bypass.
- Regresiones: velocidad libre y junto a paredes/suelo, frenado anticipado, ascenso bypass y coordenadas negativas.

## Build 99 — 2026-10-29

### Corregidos
- PopCounter: deduplicacion entre sonido y evento, pops rapidos, atribucion ambigua y sonidos pendientes al morir.
- Chat automatico: conserva mensajes mientras falta el emisor y espacia las rafagas.
- Offhand: confirmacion del stack de origen, reintentos segun latencia y recuperacion tras totem consumido.
- Switch Normal: vuelve al slot anterior al terminar el ataque, tambien con ataques nativos.
- BypassFly: menor velocidad cerca de bloques y comprobacion de trayectoria contra paredes, techo y suelo.
- Imagen HUD/fondo: formato RGBA correcto, importacion con decodificador Android y recuperacion de contexto.
- Configs: validacion, restauracion si falla la carga y migraciones que respetan ajustes explicitos; inicializacion unica del overlay.
- Skybox: conserva el VAO/VBO del terreno desde el primer frame y restaura el estado de subida de texturas. Pendiente confirmar en el dispositivo Mali del reporte.

## Build 97 — 2026-10-28

### Corregidos
- PopCounter: ya no cuenta tus propios pops como del rival cuando los dos popean casi a la vez

## Build 96 — 2026-10-28

### Nuevos

**Suite cpvp**
- KillAura+
- CrystalAura
- Criticals
- Hitbox
- BlockReach
- FastUse
- Switcher
- EatFix
- FeetTrap
- SelfTrap
- AutoHoleFill
- CrystalHelper
- Phase
- Clip
- Step
- ReverseStep
- Speed
- Velocity
- PistonAuraBlock
- PistonCrystal
- AutoAnvil
- AutoObsidian
- BasePlace
- AutoArmor

**Otros**
- CounterRotation
- Ambience
- Skybox
- Timer
- Welcomer
- ShulkerPreview
- Effects HUD
- Armor HUD

### Modificados
- GatoAuraX
- AutoCrystalX
- AutoAnchor
- AutoBed
- AutoCity
- AntiCrystal
- CrystalPlacer
- Offhand
- Plus999Aura
- PopCounter
- Nametags
- FakePlayer
- Fly
- Chams
- Visuals

### Reemplazados / eliminados
- Surround → reemplazado por FeetTrap
- SelfTrap → reescrito dentro de la suite cpvp
- CrystalHelper → reescrito dentro de la suite cpvp
