# AutoMapart para Gatyo

Integrado en **Construcción → AutoMapart**, tanto en el panel como en ClickGUI. La tarjeta del módulo es
compacta (estado, progreso, iniciar/pausar); todo lo demás vive en el **AutoMapart Studio**, una ventana
propia que se abre con **Abrir AutoMapart Studio** (incluso con el módulo apagado) y reemplaza al menú
mientras está abierta, igual que el editor de HUD.
Objetivo actual: Minecraft Bedrock **1.21.111, arm64**, mapas planos de escala 0.
Referencia funcional: [MapartCraft](https://github.com/rebane2001/mapartcraft).
La implementación es propia en C++; no incorpora código de ese repositorio.

## AutoMapart Studio

- **Vista previa** a la izquierda (apaisado) o plegable arriba (vertical): mapa convertido, original ajustada
  o comparación. Durante la obra lo ya hecho brilla y lo pendiente se oscurece; se marcan tu posición (punto
  rojo), la celda actual (círculo) y los límites de cada mapa de 128×128.
- **Pestañas:** *Imagen* (archivo, tamaño, encuadre, color, dithering, proyecto), *Bloques* (preset y lista con
  muestra de color y cantidad), *Construcción* (origen, movimiento, colocación), *Cofres* (materiales,
  stacks/shulkers, registro de cofres, CSV) y *Estado* (lista de verificación previa, contadores y registro de
  eventos).
- **Regenerar solo al cambiar ajustes:** tras soltar un control espera 0,7 s y vuelve a convertir; un error de
  conversión no se reintenta en bucle. Al cargar un proyecto se regenera solo si la copia de la imagen existe.
- **Pie:** progreso, ETA según el ritmo real de bloques comprobados y el botón principal.
- **HUD de progreso** con el Studio cerrado (construyendo, convirtiendo o registrando un cofre).
- **Registrar cofre** cierra el Studio para poder tocar el juego; el HUD recuerda qué cofre abrir.

## Uso

1. Activa AutoMapart y pulsa **Elegir imagen**. El selector de Android admite los formatos que Android pueda decodificar; se conserva una copia PNG privada.
2. Selecciona tamaño (1–4 mapas por eje), encuadre, brillo, contraste, saturación, gamma y fondo para las transparencias. Escoge CIEDE2000 para comparación perceptual o RGB para conversión más rápida. Dithering: ninguno, Floyd–Steinberg o Atkinson, con intensidad ajustable.
3. Selecciona un preset (lana, concreto, terracota, concreto + terracota, todos) y activa/desactiva materiales individuales. Pulsa **Generar / actualizar**. Los cambios invalidan el diseño anterior hasta regenerarlo.
4. Revisa la imagen ajustada junto a la vista previa. La lista indica bloques, stacks completos, sobrantes e inventario observado; puede exportarse a CSV mediante el selector de Android.
5. Prepara un piso sólido en **Y−1**, con espacio despejado para la capa de arte en **Y**, cielo despejado y acceso caminable. **Usar mi posición como origen** admite tres referencias: *cuadrícula de mapas* (por defecto: la esquina noroeste del cuadro de 128×128 que contiene al jugador, que es donde el juego ajusta un mapa nuevo), *esquina noroeste en mi bloque* (como GatoClient) o *diseño centrado en mi posición*. Con la cuadrícula, el mapa vacío se crea estando dentro del diseño (en cualquier punto del cuadro) y lo cubre exacto; con varios mapas, ponte dentro del cuadro noroeste. La Y sale del primer bloque sólido bajo los pies más uno, no del AABB (ver «Correcciones»). Confirma las coordenadas antes de empezar. El diseño crece hacia +X (este) y +Z (sur).
6. En cada material, pulsa **Registrar cofre**, cierra el overlay y abre físicamente el cofre correspondiente. Se admite compartir cofre entre materiales; sólo se transfiere lo que la obra necesita. Todo se guarda solo (ver «Guardado»).
7. Desactiva módulos que alteren inventario/colocación, como AutoHotbar, Platform, AutoObsidian y BasePlace. Pulsa **Iniciar / reanudar**. Puedes pausar, reponer manualmente, despejar obstáculos y reanudar. Los slots de hotbar elegidos (los 9 por defecto) se llenan con material del inventario en segundo plano.

El módulo nunca inicia una obra solo. Al abrir el juego se carga el proyecto guardado, y para seguir hay que confirmar el origen en el mundo (**Continuar obra guardada**). Salir del mundo o cambiar de dimensión solo pide confirmar el origen de nuevo; cofres y progreso se conservan.

## Guardado, exportación y reanudación

- `automapart.json` (carpeta de Gatyo, versión 2) guarda **todo**: ajustes de imagen, bloques, construcción y HUD, el
  diseño (la cuadrícula de bloques, no hace falta volver a convertir), el progreso de cada capa celda por celda, la ruta
  (franjas, esquina, pasada), el origen, los cofres y los contadores (bloques, viajes, cambios de hotbar, tiempo).
- **Guardar solo** (por defecto activado): al cambiar ajustes, cada 20 s mientras construye, al pausar, al terminar una
  capa, al registrar un cofre, al cerrar el Studio y al salir del mundo. La versión anterior queda en `automapart.json.bak`;
  si el archivo principal está dañado se carga la copia.
- **Al abrir el juego** se carga el proyecto. *Continuar obra guardada* (Studio y tarjeta del módulo) confirma el
  origen guardado en el mundo actual y sigue donde quedó. El progreso solo vale para el mismo diseño (huella FNV de los
  bloques) y el mismo origen; volver a capturar el mismo origen lo conserva.
- **Exportar archivo...** guarda un `.json` con todo lo anterior **más la imagen**; **Importar archivo...** lo carga en
  otro dispositivo y escribe la imagen junto al proyecto. *Reiniciar progreso* (dos toques) empieza la obra de cero; lo
  que ya esté en el mundo se salta igual.
- Los proyectos de la versión 1 (solo ajustes, origen y cofres) se siguen cargando y se reconvierten desde la imagen.

## Base automática

En *Construcción → Base automática* se activa **Colocar la base bajo el diseño (Y-1)** y se elige el bloque (lista
rápida o id libre; el prefijo `minecraft:` se ignora). El orden de la obra pasa a ser:

1. **Capa base a Y-1** con la misma huella que el mapa. Como el módulo Platform, crece **alrededor del jugador**:
   cada tick coloca todas las celdas que tiene al alcance y donde apoyar (las más cercanas antes) y solo camina cuando
   no queda ninguna, siguiendo la ruta por franjas. Una celda cuenta como hecha si ya hay *cualquier* bloque sólido (el
   suelo existente se respeta, no se sustituye); sobre aire, agua, lava o plantas se construye encima.
2. **Capa de arte a Y**, sin detenerse entre capas, empezando por la esquina más cercana a donde terminó la base. El
   progreso, el ETA, la vista previa (azulado lo que solo tiene base) y el HUD cuentan las dos capas.

- **Crece desde el apoyo que haya.** Una celda sin ningún vecino sólido (p. ej. sobre el vacío) se aplaza y se revisita
  en otra pasada cuando las de alrededor ya existen. Si una pasada completa no coloca nada, se pausa con
  «Sin punto de apoyo para la base cerca de x, y, z» y, al reanudar (con AirPlace o Fly), reintenta desde ese hueco.
- **Sobre el vacío** basta un bloque bajo los pies: la base se extiende desde él y el jugador camina por lo que va
  colocando hacia la esquina que falta. Antes, en modo *Caminar*, buscaba un camino de bloques ya existentes hasta la
  primera celda (la esquina noroeste del cuadro, a hasta 64 bloques) y, al no haberlo, paraba con «No hay camino seguro».
  Sin ningún bloque bajo los pies sigue haciendo falta *AirPlace* (pausa con «Nada que pisar ni donde apoyar…»).
- **Camino** (modo *Caminar*): A* sobre casillas con suelo sólido (no líquido, cofre/bloque con interfaz, cactus ni
  magma) y dos de aire encima, pasos en 4 direcciones con desnivel 0, +1 o −1, hasta 40 000 nodos (unos 700 por tick)
  y 48 bloques de margen alrededor de origen y destino. Si no hay camino completo va a la casilla más cercana al destino
  y vuelve a buscar; sobre el vacío eso es el borde de lo construido, que se va extendiendo.
- **Origen en el vacío:** con la base activada, *Usar mi posición* acepta no tener suelo y pone la base justo bajo tus pies.
- **Ir a buscarlo:** el cofre de la base se registra en *Cofres* como una fila más («Base <bloque>: hasta N»). Si el
  mapa usa el mismo bloque y ese material ya tiene cofre, se comparte. Sin cofre ni material en el inventario la obra
  se pausa pidiéndolo.
- **Stacks por material y viaje** (1–36, por defecto 27, limitado por lo que la capa aún necesita y los huecos libres).
  El cofre se cierra al tener lo pedido, al llenarse el inventario o cuando ya no quedan más del material.
- **Hotbar llena:** en la base los slots de material se llenan todos con el bloque de la base y se rellenan mientras
  construye, así no se para por cada stack.
- **Bloques no válidos como suelo:** arena, grava, polvos de concreto, yunques, cofres, barriles, shulkers, camas, puertas,
  carteles, antorchas, losas, escaleras, alfombras, vallas, muros, paneles de vidrio, trampillas, botones, palancas,
  agua y lava. El proyecto guarda bloque, cofre (`@base`) y stacks por viaje.
- Limitación: la cantidad de la base que se muestra es el máximo (toda la huella); lo ya sólido no consume material.

## Correcciones de esta versión

Encontradas leyendo el código y comparándolo con GatoClient; **no se pudieron probar en el dispositivo** (no había
teléfono conectado).

- **Origen una fila por debajo del suelo (causa probable de «no coloca nada»).** La Y del origen era
  `floor(AABB.lower.y)`; con el jugador en el suelo ese valor puede quedar justo por debajo del entero
  (63,9999 → 63, el eje de ojos menos 1,62 no es exacto en float) y entonces la capa de arte cae *dentro* del
  suelo: la primera celda ya está ocupada y la obra se pausa sin colocar nada. Es una hipótesis por lectura de
  código, no reproducida. Ahora se busca el primer bloque sólido bajo los pies (como `setOriginFromPlayer` de
  GatoClient) y se rechaza el origen en el aire.
- **Alineación con el mapa.** Primero se anotó que Bedrock centra el mapa donde se usa y no necesita cuadrícula; era una suposición sin
  verificar y se corrigió leyendo `libminecraftpe.so` (1.21.111): `EmptyMapItem::use` → `Level::createMapSavedData` →
  `MapItemSavedData::setOrigin` ajusta el origen por defecto con `floor((pos+64)/128)*128` (centro en múltiplos de 128, cubre
  [c−64, c+64)), igual que Java. Dos ajustes del mundo cambian la fórmula (redondeo al múltiplo más cercano, o recorte alrededor de la
  posición); no se resolvió qué valor tienen. Por eso la cuadrícula es ahora la referencia por defecto. Sin verificar en el dispositivo.
- **El inventario no se leía con el módulo apagado** (informe del primer uso: la obsidiana no aparecía). El recuento corría solo con el
  módulo activo y un diseño; ahora se lee cada segundo siempre que haya jugador vivo, en una sola pasada por las 36 casillas. El Studio
  lista lo que el juego ve (*Elegir de mi inventario*) y, si el bloque de la base no aparece, muestra los nombres que sí ve. Con eso se
  distingue un módulo apagado de un nombre de objeto distinto. Sin verificar en el dispositivo cuál de las dos fue la causa.
- **Registrar cofre.** Al pulsarlo el menú entero se aparta y queda una franja con *Cancelar* (antes volvía el panel principal encima del
  juego); al registrarse el Studio vuelve solo. Mientras se registra, cada toque queda en el registro (`toque en <bloque> x,y,z`). Si el
  gancho de uso nunca ha visto un cofre, la pantalla de cofre abierta cerca del jugador sirve para registrarlo y para reponer. Con el
  gancho funcionando, la pantalla sola no basta. Sin verificar en el dispositivo.
- **Indicador de la cuadrícula de mapas.** Muestra en vivo en qué cuadro de 128×128 estás (índice y centro), dónde dentro de él (+x, +z desde la
  esquina noroeste), un recuadro a escala con el diseño y un punto donde estás, y si el origen coincide con la cuadrícula (si no, cuántos bloques
  se pasa y cuál es la esquina más cercana) y si estás dentro del diseño. Sale en el Studio (*Construcción*, tras el origen) y sobre el juego con
  el módulo activo y el Studio cerrado (ajuste *Indicador de cuadrícula*). La posición se lee aunque el módulo esté apagado. Sin verificar en el dispositivo.
- **Celdas con plantas, nieve o líquido** pausaban la obra («bloque distinto»). Se construye encima de lo
  reemplazable (aire, líquidos, hierba, capas de nieve…); cualquier otro bloque sigue deteniendo la obra y el
  mensaje indica bloque y coordenadas.
- **Entidades dentro de la celda** (jugadores, mobs) hacían que el servidor rechazara el bloque y consumían los tres
  intentos. Ahora la celda se aplaza a la pasada de verificación (ajuste *Esperar si hay entidades*).
- **Verificación final en orden de filas** (en vez de serpentina) y reiniciada desde 0 tras cada reparación: el
  jugador cruzaba 128 bloques por fila y volvía al inicio por cada bloque revertido. Ahora sigue la ruta, no pierde
  su posición al reparar y repite la pasada solo si hubo reparaciones.
- **Reanudar/reparar caminaba hasta cada celda ya terminada** para avanzar el cursor; las celdas que coinciden se
  saltan antes de comprobar el alcance.
- **Dos MobEquipment por bloque** (equipar y restaurar). Ahora se anuncia la mano una vez por tick y se restaura al
  terminarlo.
- **Rotación y golpe:** tras colocar se apunta (rotación silenciosa compartida con la suite) a la última celda y se
  anima el golpe, como `faceCell` de GatoClient. La rotación caduca sola; el contador de ticks de la suite se avanza
  desde el módulo y se limpia al pausar.
- Ventana de colocaciones en vuelo por defecto 8 (era 4).
- Mensajes de pausa con coordenadas y nombre de bloque; el modo manual explica que hay que apartarse de la celda.

## Diagnóstico

La pestaña **Estado** muestra la lista de verificación previa, la fase actual (inactivo, moviéndose, reponiendo,
cambiando hotbar, colocando, esperando, verificando, terminado), los contadores (enviados, sin confirmar,
aplazados) y un registro de los últimos 48 eventos. El mismo registro sale en logcat con la etiqueta
`GatyoMapart`: `adb logcat -s GatyoMapart`. Si la obra no coloca, ese registro dice en qué compuerta se detiene.

## Conversión y rendimiento

- 63 materiales sólidos; no agua, polvo que cae, bloques transparentes ni vegetación dependiente del bioma.
- Paleta de colores de mapa, no colores de las texturas. La vista previa utiliza el tono plano 220/255; es una estimación que necesita contraste en el juego objetivo.
- Promediado por área al redimensionar, composición alfa sobre el fondo, espacio Lab y distancia CIEDE2000; difusión de error serpentina determinista.
- Caché de colores RGB de 24 bits y procesamiento en un worker; no decodifica ni cuantiza la imagen en el tick del juego. Publicación del resultado mediante future y plan inmutable.
- Conversión acotada a 512×512 bloques, entrada nativa máxima 4096×4096; el selector Android limita previamente la foto a aproximadamente 2048 por lado.
- Vista previa con filtro nearest, recreación al cambiar contexto GL y restauración de parámetros de unpack/PBO.

## Construcción y reposición

- **Lote al alcance.** Cada tick coloca todo lo construible dentro del alcance, hasta *Bloques por tick* (1–16, por
  defecto 6): la base por cercanía (para que crezca desde sus vecinos) y el arte agrupado por material (menos cambios de
  slot). Revisa el bloque real antes de colocar; nunca destruye ni sustituye un bloque diferente.
- **Confirmación sin frenar.** Lo enviado se da por hecho cuando sigue en el mundo a los 0,5 s; si no aparece antes de
  la *Espera de confirmación* (750–5000 ms) se reintenta, y tras 3 rechazos la celda queda para la pasada siguiente. Hasta
  *Bloques sin confirmar* (1–64, por defecto 32) en vuelo a la vez. El jugador solo se mueve cuando no queda nada
  construible al alcance.
- **Ruta por franjas** (como el barrido de GatoClient). El diseño se corta en franjas de 2·R+1 filas, con R lo que el
  alcance cubre a cada lado (7 filas con 3,8 de alcance, 9 con 4,5). El jugador camina por la fila del medio, columna a
  columna y alternando el sentido, y construye la franja entera de pasada. La fila por la que camina se reserva y se
  construye detrás de él; el giro a la franja siguiente pasa por encima de lo ya puesto. Con *Empezar por la esquina más
  cercana* la ruta arranca en la esquina más próxima al jugador y lo que pasa de camino se construye.
- **Pasadas.** Al final de la ruta, lo que quedó atrás (entidades, rechazos, apoyos tardíos) se repasa en otra pasada; si
  una pasada entera no confirma nada, se pausa diciendo qué falta (materiales con cantidades, celdas sin apoyo o
  rechazadas, con la primera coordenada). La última celda bajo los pies: se aparta y la coloca.
- **Manual.** Coloca todo lo que tengas al alcance donde estés; el mensaje indica la siguiente zona de la ruta.
- **Hotbar.** Los slots elegidos (*Slots de la hotbar para material*, los 9 por defecto) se llenan en segundo plano con
  los materiales al alcance y de las próximas franjas; los que sobran reciben más stacks de lo mismo. Un cambio que el
  servidor no confirma se reintenta (pausa tras 4 seguidos) y nunca se elige un slot del que se colocó hace menos de 1 s.
  Lo que haya en esos slots y no se use se pasa al inventario.
- **Cofres.** Al quedarse sin un material que hace falta aquí va a los cofres y trae todo lo que le falta de la capa
  (cada material con menos de un stack), del cofre más cercano al más lejano, con la función original del juego
  (`_handleAutoPlace`). Un cofre que no se abre se vuelve a tocar (3 veces). Inventario lleno, cursor ocupado, cofre sin
  el material o tiempo agotado detienen la obra con su motivo.
- **Celdas ocupadas** por otro bloque: se saltan y se informan al final; con 24 o más se pausa (el origen o la altura
  probablemente están mal).
- **Verificación final por zonas** de 64×64: camina al centro de cada una (la más cercana primero), comprueba lo
  construido y repara lo que el mundo no tenga. Un bloque que se revierte más de 3 veces detiene la obra.
- Las comprobaciones son del estado observado por el cliente, **no un ACK independiente del servidor**.

## Integración nativa inspeccionada

Para el binario arm64 local de Minecraft 1.21.111:

- `ContainerScreenController::tick`: `0x5F473A0`; se comparte el hook existente de ShulkerPreview, sin guardar un puntero para usarlo fuera del tick.
- `_getItemStack(controller, collection, slot)`: `0x5F1FA3C`.
- `_handleAutoPlace(controller, count, collection, slot)`: `0x5F48BC4`. Inspección de pseudocódigo y límite FDE: crea SlotData, obtiene el stack y delega la transferencia al administrador del juego (vtable +128).
- Vtable primaria de ChestScreenController: `0xFEC9E80`, RTTI `0xFECC880`; BlockContainerScreenController: `0xFEC96B8`, RTTI `0xFECC838`.
- El hook existente de useItemOn identifica el cofre abierto por posición; no se toman items de inventarios de fabricación ni de otra posición.

## Validación y límites

Ejecutar `bash tools/test_automapart.sh` y `python3 tools/test_regressions.py`.
La suite específica ejecuta el conversor real y la máquina de estados real con límites de juego simulados. Comprueba referencias CIEDE2000, transparencia, encuadre, recuentos, dithering determinista, coordenadas negativas, retrasos, rechazo, reanudación, reserva de materiales, intercambio de hotbar, selección del cofre, transferencia y cierre único, inventario lleno y cambio de mundo. El runtime corre con ASan/UBSan; LeakSanitizer se desactiva por incompatibilidad con ptrace del sandbox.

**Pendiente de validación con dispositivo:** colores reales del mapa, navegación, apertura/transferencia de cofres, comportamiento con latencia del servidor y la disposición táctil del Studio (apaisado y vertical). No había un Android conectado durante el desarrollo; compilar y pasar simulaciones no sustituye esa prueba.

Propuestas pendientes: modo de relieve/escaleras, varios proyectos con nombre (hay un solo `automapart.json`; se pueden
exportar e importar), y textos en inglés (la interfaz del AutoMapart está solo en español).

No incluye todavía modo de escaleras/relieve, demolición del terreno ni exportación NBT/Litematic. Los cofres deben quedar fuera del área del diseño y tener un camino accesible. Para mapas ampliados hace falta un diseño distinto; usa escala 0.

## Modos adicionales: Fly y AirPlace

En el panel se puede elegir movimiento Manual, Caminar o **Fly (Motion)**. Fly controla la velocidad del StateVector, asciende antes de cruzar la obra y se acerca a la altura de trabajo al llegar. Tiene velocidad de 0.1–1.5 bloques/tick y altura de crucero de 1.25–8 bloques. El vuelo usa barrido de colisiones; no atraviesa paredes ni teletransporta. Mantiene altura durante las esperas del constructor y deja de aplicar vuelo al pausar o finalizar. Usa también el vuelo para desplazarse a los cofres. Los obstáculos y las correcciones persistentes del servidor pueden detenerlo.

**Con apoyo** exige una cara vecina. **AirPlace experimental** intenta una cara superior sintética debajo de la celda cuando no existe apoyo, usando la ruta `buildBlock` del juego. No garantiza colocar en aire: el juego o el servidor pueden rechazarlo y se mantienen los tres reintentos y la verificación. Para prescindir del piso también se necesita vuelo y aceptación de AirPlace por el servidor.

Alcance configurable de 3–8 bloques para construir (la apertura de cofres conserva su alcance). El cambio de equipo usa `MobEquipment` y permite restaurar el slot tras cada colocación o mantener el material seleccionado, reduciendo cambios de retorno. **Esto no es un paquete de colocación construido directamente.** Esa transacción sigue pendiente de verificar e implementar; no se ofrece un falso modo Packet ni se promete bypass del anticheat.

Los ajustes se guardan en el proyecto; los proyectos anteriores se cargan con movimiento manual/a pie y colocación con apoyo. Pruebas adicionales simulan ascenso, desplazamiento, hover, liberación del vuelo y coordenadas exactas del intento AirPlace. Falta comprobar estos modos dentro del juego.
