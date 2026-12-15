# Iris para Gatyo

Port de **Gato Client `9887d1d`**, actualizado mediante pull y merge local `2191935`. Destino: **Minecraft Bedrock Android 1.21.111, arm64-v8a**. Los offsets de Windows 1.21.2.02 del original no se reutilizan.

Se encuentra en **Otros → Iris**, en ClickGUI y en el selector de módulos para botones en pantalla. Los ajustes se guardan en los perfiles y se incluyen en el restablecimiento de Otros. Los identificadores de ventanas y las copias de objetos son temporales; nunca se guardan en una configuración.

## Uso

1. Entra al mundo, coloca cerca una mesa de encantamientos y una afiladora, y selecciona el objeto origen. Deja espacio libre en el inventario.
2. Activa Iris o toca **Iniciar / reiniciar**. También puedes escribir `.iris 1` en el chat para empezar con una unidad. `.iris` usa 27; `.iris 0` usa la cantidad de la pila seleccionada. Se aceptan 0–500.
3. La apertura automática busca primero la encantadora y luego la afiladora. Si la pantalla impide la segunda interacción, cierra su interfaz y abre la afiladora manualmente. Se conservan los IDs del servidor suprimiendo sus cierres salientes coincidentes.
4. Mira el estado en el panel o escribe `.iris status`. El límite predeterminado es un ciclo. **Detener y cerrar** o `.iris stop` libera las ventanas conservadas. `.iris help` muestra los comandos.

Los comandos son locales: se interceptan antes de enviar el texto al servidor. Los botones ejecutan su acción en el siguiente tick del juego. En arquitecturas distintas de arm64 el panel informa que el módulo no está disponible.

## Fidelidad con PC

Se conserva `IrisModel.h` del original sin cambios, junto con la selección de origen, la distribución original de los 36 slots y el algoritmo de capacidad. Cada operación envía una transacción con dos acciones: inventario 0, slot origen, `n → n−q`; contenedor UI 124, entrada **16**, `vacío → q`.

| Disparo | Orden |
|---|---|
| Comando | Transacción, `CommandRequest("/eg")`, repetir |
| Chat | Transacción, `Text(Chat,"eg")`, repetir |
| Silencioso | `ContainerClose(FF,F7,false)` previo; transacción y ese cierre por operación |

El disparo Chat conserva `eg` aunque esté activo el transformador de mensajes de Gatyo. Se usa el creador nativo de CommandRequest directamente para evitar la interpretación de comandos de la interfaz del juego.

La ruta normal admite hasta 64 operaciones y puede reutilizar cantidades del modelo. Con 10 unidades y petición de 27 declara primero `10 → vacío` y después `20 → 3`. Las dos devoluciones de cada operación solo actualizan el modelo; **no se añaden objetos al inventario vivo**.

El resultado compara el inventario vivo con la línea base. Espera hasta 60 ticks; un InventoryContent del inventario 0 reduce la espera restante a tres. Conserva límite de ciclos 0–1000, demora 0–40, notificaciones, depuración, ocultación del error de comando durante 40 ticks y recuperación de ventanas tras tres resultados insuficientes.

La búsqueda automática conserva ±5 bloques en X/Z, ±3 en Y, distancia cuadrada menor que 31 y cinco interacciones por fase. Detener el módulo libera los IDs registrados que pasan la comprobación de signo del original. Desconexión, dimensión y salida al menú descartan los IDs para evitar usarlos en otra conexión. Pánico detiene Iris y libera sus ventanas.

**Tirar excedentes** actúa antes de la siguiente ráfaga. Primero restaura la distribución original y luego retira el exceso. Con un ciclo, la ganancia final permanece en el inventario, igual que en PC. La ruta NBT conserva la cantidad correspondiente a la conversión antes de retirar excedentes, recorriendo de 35 a 0.

## NBT y controles móviles

Activa **NBT del portapapeles** y copia un objeto JSON, por ejemplo `{"display":{"Name":"Gato"}}`. Antes de cada ráfaga se pide una lectura en el hilo de interfaz de Android. El hilo del juego espera la respuesta sin bloquear; Android puede denegar el acceso si el juego no tiene foco. **Leer portapapeles** permite actualizarlo desde el panel.

**Editar JSON NBT** abre el teclado de Android y activa **Usar JSON editado**. Esta fuente manual evita depender del acceso al portapapeles. El texto NBT no se escribe en los perfiles. La lectura automática usa UTF-8 estándar, incluidos caracteres fuera del plano básico.

Se conservan objetos anidados, listas homogéneas, Slot automático en listas de inventario, booleanos, enteros, floats, strings, sufijos `b/B`, `s/S`, `L`, `f/F` y campos `base64:`. Count/Slot/WasPickedUp se fuerzan a byte; Damage/id/lvl a short; RepairCost a int. Se rechazan raíz distinta de objeto, listas con null o tipos mezclados, id textual, floats no finitos, más de 4 MiB UTF-8, profundidad excesiva y más de 65536 visitas. Los null de objetos se omiten.

La huella compara tipo base, metadatos, bloque y NBT mediante la igualdad nativa de CompoundTag. Convertir diez unidades a otra huella no cuenta por sí solo como una ganancia de diez.

## Adaptador Android y comprobaciones

Las funciones se contrastaron con el ELF incluido y con IDA MCP. [iris_native_bindings.json](iris_native_bindings.json) fija su SHA-256, 19 firmas y 10 referencias de vtable. Al instalar el módulo se comprueban las firmas y los hooks; una instalación incompleta impide ráfagas.

| Estructura/campo | Android arm64 |
|---|---:|
| ItemStack | 152 bytes |
| InventoryAction | 480 bytes |
| InventoryTransaction | 64 bytes |
| ContainerOpen: ID/tipo/posición | +48 / +49 / +52 |
| ContainerClose: ID/tipo/servidor | +44 / +45 / +46 |
| InventoryContent: ID | +44 |
| Text: mensaje | +72 |

Se reutilizan las copias, los descriptores y la ruta nativa LocalPlayer::sendInventoryTransaction que usa Offhand. La transacción y las acciones se destruyen con funciones del juego. Los tags usan constructores, movimientos, igualdad y destrucción nativos; los layouts libc++ de Android sustituyen a MSVC. Se interceptan seis dispatchers entrantes por tipo (máscara completa 63/63) y las dos salidas de LoopbackPacketSender. El dispatcher de texto mantiene el hook de contexto de red existente.

### Corrección de hooks 0/63

`ABI lista | hooks 0/63` en build 117 se debía al instalador de vtables: MemoryPatch pedía READ|WRITE|EXEC sobre páginas de datos RELRO. En el teléfono conectado Android devolvía `EACCES` para RWX, aunque permitía READ|WRITE. Las 19 firmas nativas coincidían.

Desde build 118, Iris y GatyoNet usan `vtable_patch_gatyo.h`: comprueba los permisos del mapa, publica el puntero original antes del reemplazo, escribe el slot de forma atómica sin agregar ejecución y restablece sus permisos. Si falla la restauración, revierte el puntero. Los errores de firmas, dispatchers y permisos se distinguen en el chat y en logcat.

Se reprodujo el fallo y se comprobó el código de reemplazo sobre los ocho slots reales en un proceso aislado de Android, cargando la biblioteca de Minecraft instalada. Los ocho reemplazos y restauraciones pasaron, sin abrir mundos ni enviar paquetes. Esto verifica la instalación de punteros; no verifica la eficacia remota del algoritmo.

Verificación reproducible:

```sh
bash tools/test_iris.sh
python3 -B tools/test_iris_bindings.py
python3 -B tools/test_regressions.py
bash tools/build_native.sh
bash tools/build_mc_apk.sh
```

Las pruebas con ASan/UBSan cubren los 2080 pares válidos de una pila hasta 64, secuencias de disparo, timeout y sincronización, recuperación, límite, cierre y cambio de mundo, ganancias observadas, capacidad, conversiones NBT y retirada/restauración de excedentes. La validación estática de ABI no ejecuta funciones nativas. La compilación del APK comprueba C++, Java, JNI y empaquetado.

**Pendiente:** comprobar dentro del juego el tráfico real, la apertura de ambas interfaces y la persistencia del resultado tras resincronizar y reconectar. El Iris de PC también documenta su eficacia remota como no comprobada. Un valor positivo en el contador expresa una diferencia observada de inventario; no confirma persistencia en un servidor. Android 1.21.111 utiliza un protocolo posterior al objetivo del original.
