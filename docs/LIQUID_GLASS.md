# Liquid Glass en Gatyo

Actívalo en **Panel → Apariencia → Liquid Glass → Apariencia Apple**. Empieza desactivado, conserva el tema anterior y se guarda en la configuración y en los perfiles. También aparece en Apariencia del ClickGUI. Restablecer Apariencia devuelve estos ajustes a sus valores iniciales.

El material se aplica a la ventana principal, la barra lateral y su selección, el buscador, las pestañas, los botones, los campos, los interruptores, las perillas de los sliders, los desplegables, los avisos, el ClickGUI, el editor de HUD y los botones en pantalla. **Cristal en el HUD** controla las tarjetas y la lista de módulos. Los textos se dibujan por encima del material para conservar su lectura; **Refractar texto en las lentes** permite curvar la selección de la barra lateral y los valores bajo las perillas.

La apariencia usa superficies neutras, títulos sin degradado, esquinas redondeadas, interruptores verdes con perillas claras y selección flotante. El tema Claro produce el material claro; los temas oscuros producen el oscuro. Se conserva el color de acento elegido.

## Alineación y curvatura de superficies grandes

La selección de la barra lateral usa el rectángulo real de la fila. El buscador, las filas y la lente comparten el padding del hijo de ImGui; la animación guarda el índice de fila en vez de una posición antigua en píxeles. Así, mover la ventana o cambiar escala, tamaño del texto o idioma mantiene la cápsula alineada y con márgenes simétricos.

En paneles grandes la lente anterior concentraba la deformación en un bisel estrecho. El material ahora añade un campo de desplazamiento asférico en el interior de ventanas y fondos. Las coordenadas de muestreo cambian de forma no lineal, por lo que las líneas de la imagen también se curvan lejos del contorno. El desenfoque se reduce progresivamente en la zona refractante para conservar los detalles que muestran esa curvatura.

**Curvatura de la superficie** está en **Óptica y desenfoque**, tanto en el material general como en el perfil independiente del fondo. El valor inicial es 0.65; 0 conserva el centro plano y 1 aumenta la curvatura. La intensidad de **Refracción** sigue controlando el desplazamiento. Los botones y perillas conservan su lente de bisel; el campo amplio se usa para las superficies grandes. Las filas cortas fusionadas del HUD conservan su bisel proporcional.

Los ajustes de curvatura se guardan en configuración v28 y entran en el restablecimiento de Apariencia. Copiar el material general al fondo también copia la curvatura; los cuatro preajustes tienen intensidades propias.

## Fondo de la GUI y perfiles independientes

En **Apariencia → Liquid Glass** hay dos grupos de personalización: **Controles y ventanas** y **Personalizar el fondo**. El interruptor **Cristal en el fondo de la GUI** activa la pasada del fondo en el panel, la presentación y el fondo a pantalla completa del ClickGUI.

Antes, la imagen elegida y las animaciones se dibujaban después del material de la ventana. Ahora se dibujan primero en una textura transparente independiente; el shader refracta esa textura y compone el resultado antes de los textos y controles. Se incluyen tanto la imagen como puntos, aurora, rejilla, ondas y los demás efectos. La opacidad se aplica al resultado, de modo que no queda una copia sin procesar detrás. El título también se dibuja después del cristal.

El fondo empieza con **Usar los ajustes generales** activado. Su opacidad siempre es independiente. Para editar el resto por separado puedes apagar ese vínculo, pulsar **Copiar y personalizar**, o elegir uno de sus preajustes. Copiar mantiene el aspecto del material general como punto de partida y crea un perfil independiente.

| Ajuste | Controles y ventanas | Fondo independiente |
|---|---|---|
| Material | Cristal, Transparente, Escarchado | Los mismos, con selección propia |
| Opacidad y color | Opacidad del material y tinte RGB propio | Opacidad y tinte RGB propios |
| Refracción y bisel | Ajustes generales | Hasta 3 de refracción y 80 px de bisel |
| Desenfoque | Multiplicador del desenfoque general | Radio propio de 0 a 60 px |
| Brillo, viveza y contraste | Ajustes generales | Valores propios |
| Dispersión y reflejos | Ajustes generales | Valores propios |
| Lupa | Perillas | Imagen y efectos del fondo |
| Redondeo | Controles y ventanas por separado | Radio propio de 0 a 64 px |

Los cuatro preajustes son **Discreto**, **Transparente**, **Escarchado** y **Prismático**. Cambian la óptica del perfil elegido y conservan opacidad, colores personalizados, redondeo y calidad. El prismático necesita calidad **Alta** para mostrar dispersión RGB. Los colores de estado de interruptores y acciones principales se conservan cuando se aplica un tinte a los materiales neutros.

Todos los ajustes nuevos se guardan en la configuración v27 y en los perfiles, y están incluidos en el restablecimiento de Apariencia. Al cargar un perfil anterior, la opacidad inicial del fondo se toma de la opacidad de vidrio guardada. Los dos perfiles de material se mantienen al cambiar de idioma o cerrar el panel.

La capa del fondo usa un framebuffer y una textura reutilizados. Solo se captura esa capa cuando hay una imagen o un efecto activo. Se generan niveles de desenfoque para evitar limitar el efecto a unas pocas muestras separadas. Al desactivar el cristal del fondo o seleccionar calidad Ligera se liberan sus recursos adicionales. En calidad Ligera se usa el material de compatibilidad; la refracción del fondo requiere Equilibrada o Alta.

## Material y calidad

- **Ligera:** superficies translúcidas y bordes, sin capturar el juego.
- **Equilibrada:** refracción del mundo y la interfaz, captura de hasta 640 px en su lado mayor y hasta 20 actualizaciones por segundo.
- **Alta:** captura de hasta 960 px y hasta 30 actualizaciones por segundo, dispersión RGB y más muestras para el desenfoque.

La interfaz sigue renderizándose a su frecuencia habitual. La captura tiene una sola solicitud pendiente y reutiliza sus buffers. Se puede elegir cristal regular, transparente o escarchado, además de ajustar refracción, bisel, tinte, borde, viveza, contraste, lupa, fusión del HUD, elasticidad, sombra y luz direccional o siguiendo el toque. Desactivar las animaciones detiene los resortes y la luz que sigue el dedo.

## Port del motor

Origen: `/home/gatoo/proyectos/GatoClient/GatoClient-main/Lexical/Renderer/LiquidGlass.cpp`, `LiquidGlass.h` y los materiales de `ClickGUI.cpp` / `GlassUI.h`.

`liquidglass_shaders.h` traduce el shader HLSL de GatoClient a GLSL ES 3.0. Conserva SDF de rectángulos redondeados, unión suave de hasta 16 formas, unión dura por forma, resta de huecos, campo de lente con corrección de esquinas, perfil circular del bisel, refracción convexa, dispersión RGB, viveza, adaptación de luminancia, luz puntual/direccional, reflejos y sombra. La lista de módulos usa formas fusionadas y el editor de HUD usa anillos con hueco. Los resortes conservan el amortiguamiento y los cuatro subpasos del original.

`liquidglass_gatyo.h` ejecuta las lentes mediante callbacks de ImGui. Toma una instantánea de la región de interfaz que ya se ha dibujado para refractar imágenes y controles de capas inferiores. Respeta el scissor de cada comando y restaura programa, VAO, texturas, samplers, viewport, mezcla, profundidad, culling, PBO, pixel-store y los framebuffers de lectura y dibujo. Las texturas y el shader se recrean cuando cambia el contexto EGL.

Minecraft y el overlay tienen superficies distintas. `GlassBackdrop.java` usa [PixelCopy de Android](https://developer.android.com/reference/android/view/PixelCopy) sobre la `SurfaceView` del juego, excluyendo el overlay. Los píxeles se publican por JNI; las operaciones GLES se ejecutan únicamente en el hilo GL del panel. Se comprueba el stride del bitmap y el tamaño del buffer.

La captura del juego requiere Android 7/API 24 o superior y una superficie accesible. Si no está disponible o deja de actualizarse durante 750 ms, se utiliza el material de compatibilidad y la interfaz ya dibujada. El desenfoque entre ventanas existente se conserva como alternativa cuando está disponible. El muestreo del juego es asíncrono, por lo que puede ir por detrás del movimiento del mundo; las lentes de la interfaz se actualizan en cada frame.

## Verificación

```sh
bash tools/test_liquidglass.sh /tmp/gatyo-liquidglass.ppm /tmp/gatyo-liquidglass-background.ppm
python3 tools/test_regressions.py
tools/build_native.sh
tools/build_mc_apk.sh
```

La prueba nueva ejecuta el renderer de producción con EGL/GLES 3 en Mesa y un fondo sintético. Comprueba píxeles refractados, recorte, anillos y formas agrupadas, restauración de GL, los temas claro/oscuro, las calidades, desactivación, texto refractado, guardado/carga y rangos de configuración, cobertura del restablecimiento, toque frente a desplazamiento, resortes, movimiento reducido y recreación del contexto. Compila también el interruptor y la página real de personalización del panel, extraídos de `gatyo_ui.h`, con sus textos en español e inglés. También compila la barra lateral real y comprueba la selección con distintas escalas, padding e idiomas. Una textura con coordenadas codificadas en sus canales verifica que la curvatura interior desplaza la imagen sin limitarse a cambiar su color; se prueba además el fondo del juego sin imagen de GUI. Las pruebas del fondo comprueban imagen y geometría animada, óptica independiente/vinculada, opacidad sin filtraciones, desenfoque, preajustes sin cambios en el otro perfil, exclusión del texto, desactivación, liberación de recursos y restauración de framebuffers separados.

La imagen opcional es una muestra del motor en el host, no una captura de Minecraft. Estas pruebas no sustituyen la comprobación visual y de rendimiento en un teléfono Android, especialmente en controladores Mali/Adreno.
