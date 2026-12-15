# Correcciones de combate, imagenes, configs y Skybox — build 99

Actualizacion build 105: BypassFly conserva la velocidad configurada cuando
la trayectoria esta libre, tambien junto a paredes o sobre el suelo. Se retira
el limite general de 0.28/0.42 introducido en build 99. La comprobacion por ejes
anticipa 0.25 bloques adicionales y reduce proporcionalmente solo los ejes con
un obstaculo en ese recorrido, manteniendo la fase de ascenso bypass. El resto
de este documento describe las correcciones originales de build 99.

## Skybox y el reporte SIGSEGV en Mali

Reporte recibido: build 96, hilo Rendering Pool, 133 segundos, PC dentro de
libGLES_mali.so y direccion de fallo 0xfde. El escaneo de pila incluye
libReverseSigma.so+0x24f4cc. Un escaneo de pila no demuestra por si solo una
cadena de llamadas y no hay simbolos exactos de ese APK para atribuir ese offset.

Hay un fallo verificable en SkyboxDrawWorld: llamaba SbEnsureResources antes
de guardar el estado GL. Al crear el cielo, esa funcion enlaza el VAO/VBO del
cubo. Se guardaba ese VAO como si fuera el del terreno y se dejaba enlazado
para el siguiente glDrawElementsInstanced del juego. Nuestro VAO no tiene
element buffer. Esto es compatible con un fallo del driver al dibujar indices,
pero confirmar la causa del crash reportado requiere repetir en el dispositivo.

Ahora se guarda el estado antes de crear recursos y se restaura incluso si
falla la preparacion. La subida de caras desconecta temporalmente el pixel
unpack buffer y neutraliza row length/skip; devuelve todos esos valores.
Los recursos del cielo y las caches de uniforms pertenecen al hilo/contexto
que los usa. El color de horizonte se copia bajo mutex y las imagenes listas
conservan su propia clave, separada de la ultima solicitud fallida.

## Combate y movimiento

- PopCounter: empareja una señal de sonido con una de ActorEvent, sin fusionar
  dos ActorEvent consecutivos. Captura los candidatos al recibir el sonido;
  espera 600 ms y descarta atribuciones ambiguas respecto al propio jugador
  o a dos rivales. Recibir eventos exactos de un rival no desactiva los sonidos
  de todos los demas. La muerte procesa primero sus sonidos pendientes.
- Los mensajes permanecen en cola si falta jugador o PacketSender. Hay espacio
  para 128 y se separan 250 ms; la cola se limpia al salir del mundo.
- Offhand: procesa el pop despues del handler original, marca el totem consumido
  como pendiente y exige movimiento del stack de origen junto con el item en
  offhand. Detecta disminuciones de cantidad, espera por tiempo real y adapta
  el reintento al tiempo observado de confirmacion. No modifica visualmente el
  inventario para simular una confirmacion. Un escudo real se intercambia como
  escudo, aunque haya un pop pendiente.
- Switch de KillAura, GatoAuraX y +999 Aura: Normal tambien devuelve el slot
  anterior. Cada ataque conserva su propio slot, incluido el slot 0 y los
  ataques nativos que terminan despues de otros modulos.
- BypassFly: cerca de bloques limita la velocidad horizontal a 0.28 y vertical
  a 0.42 bloques/tick y comprueba la trayectoria por ejes en pasos de 0.1.
  El escaneo usa floor para coordenadas negativas. Reusa las cajas de colision
  conservadoras de la suite: las losas/escaleras se consideran cubos completos.

## Imagenes y configs

- La subida de imagenes usa RGBA para todos los archivos: stb devuelve cuatro
  canales aunque el archivo original tenga uno, dos o tres. Se conserva el
  estado de unpack y el binding previo. Se verifica el limite de textura y se
  rechazan decodificaciones mayores a 16 megapixeles.
- El selector prepara las imagenes con BitmapFactory de Android y muestrea a
  un lado maximo aproximado de 2048 antes de guardarlas como PNG. Los formatos
  disponibles dependen del decodificador de Android. Las imagenes del HUD y
  fondo se recargan al cambiar el contexto GL y conservan la anterior si falla
  una sustitucion. Los errores de escritura o subida no se anuncian como exito.
- Las configs deben ser objetos con ajustes reconocidos y tipos compatibles.
  Se cargan desde defaults y se restaura el estado anterior si falla una
  conversion. Las migraciones conservan claves proporcionadas explicitamente.
  Importar un perfil valida su contenido y comprueba la escritura.
- Las dos entradas Java de inicializacion usan la misma guarda del overlay;
  el actualizador de regiones tactiles solo se inicia una vez.

## Validacion

`python3 tools/test_regressions.py` compila funciones de produccion con limites
de juego/GL simulados y AddressSanitizer/UndefinedBehaviorSanitizer. Verifica
configs invalidas y rollback, eventos rapidos y en distinto orden, sonidos
ambiguos, offhand con lag y stacks, switch con otro modulo intercalado,
colisiones de vuelo, cola de chat, cuatro formatos de canales PNG y restauracion
GL con exito/fallo. LeakSanitizer se desactiva porque no funciona bajo el ptrace
del entorno de ejecucion. Estas pruebas no ejecutan el driver Mali ni el servidor.

Prueba en Android: repetir combate con pops simultaneos y latencia alta;
comprobar offhand en el servidor; volar junto a paredes, techos y suelo en
coordenadas negativas; importar varios perfiles e imagenes consecutivos;
alternar Skybox, cambiar su calidad y salir/volver del selector o segundo plano.
Verificar que el cielo sigue visible, no aparecen GUIs adicionales y no hay
nuevos crashes. Las restricciones del servidor pueden seguir produciendo
lagback o rechazar mensajes; el cliente no puede garantizar su aceptacion.
