#pragma once
// Textos de las animaciones de abrir y cerrar el panel (panelanim_gatyo.h).
// Lista aparte para no tocar las de otros modulos; lang_gatyo.h la suma al
// enum y a las tablas de idioma.

#define GATYO_PANELANIM_STRINGS(X) \
	X(PaSection,           "Abrir y cerrar el panel", "Panel open & close") \
	X(PaEnabled,           "Animar al abrir y cerrar", "Animate opening and closing") \
	X(PaNeedsAnimations,   "Activa \"Animaciones\" para usarlas.", "Turn on \"Animations\" to use them.") \
	X(PaHint,              "El panel se dibuja en una capa solo mientras se anima: quieto no gasta FPS.", "The panel is drawn into a layer only while it animates: at rest it costs no FPS.") \
	X(PaUnsupported,       "Este dispositivo no permitió crear la capa de la animación; se usa un fundido simple.", "This device could not create the animation layer; a simple fade is used.") \
	X(PaTabOpen,           "Al abrir", "Opening") \
	X(PaTabClose,          "Al cerrar", "Closing") \
	X(PaStyle,             "Efecto", "Effect") \
	X(PaEase,              "Curva", "Easing") \
	X(PaDir,               "Dirección", "Direction") \
	X(PaTime,              "Duración", "Duration") \
	X(PaIntensity,         "Intensidad", "Intensity") \
	X(PaMirror,            "Igual que al abrir, al revés", "Same as opening, reversed") \
	X(PaMirrorHint,        "Usa el efecto y la curva de la apertura; solo cambia la duración.", "Uses the opening effect and easing; only the duration changes.") \
	X(PaFromTouch,         "Salir desde donde tocas", "Grow from where you tap") \
	X(PaBlur,              "Desenfoque de movimiento", "Motion blur") \
	X(PaGlow,              "Brillo de acento en los bordes", "Accent glow on edges") \
	X(PaStagger,           "Cascada del ClickGUI", "ClickGUI cascade") \
	X(PaPreview,           "Vista previa", "Preview") \
	X(PaPresets,           "Preajustes", "Presets") \
	X(PaPresetSubtle,      "Sutil", "Subtle") \
	X(PaPresetElegant,     "Elegante", "Elegant") \
	X(PaPresetCinematic,   "Cinemático", "Cinematic") \
	X(PaPresetFuturistic,  "Futurista", "Futuristic") \
	X(PaPresetMagic,       "Mágico", "Magic") \
	X(PaPresetPlayful,     "Juguetón", "Playful") \
	X(PaNotifyPreset,      "Animación: %s", "Animation: %s") \
	X(TipPaFromTouch,      "El panel sale del punto de la barra que tocaste (o de la burbuja del ClickGUI) y vuelve a él al cerrarse.", "The panel grows from the point of the bar you tapped (or the ClickGUI bubble) and returns to it when closing.") \
	X(TipPaStagger,        "En el ClickGUI cada ventana entra con un pequeño retraso según su distancia a la burbuja.", "In the ClickGUI each window enters with a small delay based on its distance to the bubble.") \
	X(TipPaIntensity,      "Cuánto se nota el efecto: escala, distancia, ángulo o tamaño de los bloques.", "How strong the effect is: scale, distance, angle or block size.") \
	/* efectos */ \
	X(PaFxNone,            "Ninguno", "None") \
	X(PaFxFade,            "Fundido", "Fade") \
	X(PaFxZoom,            "Zoom", "Zoom") \
	X(PaFxEmerge,          "Emerger", "Emerge") \
	X(PaFxSlide,           "Deslizar", "Slide") \
	X(PaFxFlip,            "Volteo 3D", "3D flip") \
	X(PaFxSwing,           "Giro 3D", "3D swing") \
	X(PaFxBlinds,          "Persiana", "Blinds") \
	X(PaFxWipe,            "Barrido de luz", "Light wipe") \
	X(PaFxIris,            "Iris", "Iris") \
	X(PaFxDissolve,        "Disolver", "Dissolve") \
	X(PaFxPixelate,        "Pixelar", "Pixelate") \
	X(PaFxGlitch,          "Glitch", "Glitch") \
	X(PaFxRipple,          "Onda", "Ripple") \
	X(PaFxSwirl,           "Remolino", "Swirl") \
	X(PaDescNone,          "Sin animación: aparece y desaparece al instante.", "No animation: it shows and hides instantly.") \
	X(PaDescFade,          "Aparece suavemente, con un leve desenfoque.", "Fades in softly with a slight blur.") \
	X(PaDescZoom,          "Crece desde un poco más pequeño hasta su tamaño.", "Scales up from slightly smaller to full size.") \
	X(PaDescEmerge,        "Sale del punto que tocaste como una burbuja y vuelve a él.", "Grows out of the point you tapped like a bubble, and returns to it.") \
	X(PaDescSlide,         "Se desliza desde la dirección elegida.", "Slides in from the chosen direction.") \
	X(PaDescFlip,          "Se despliega en 3D como una página, desde un borde.", "Unfolds in 3D like a page, hinged on one edge.") \
	X(PaDescSwing,         "Gira en perspectiva como una tarjeta.", "Swings in with perspective, like a card.") \
	X(PaDescBlinds,        "Se abre por franjas, una tras otra.", "Opens in stripes, one after another.") \
	X(PaDescWipe,          "Una línea de luz lo descubre de un lado a otro.", "A line of light reveals it from side to side.") \
	X(PaDescIris,          "Un círculo con borde brillante se expande desde el toque.", "A glowing circle expands from your tap.") \
	X(PaDescDissolve,      "Se materializa entre ruido que arde en el color de acento.", "Materializes through noise that burns in the accent color.") \
	X(PaDescPixelate,      "Pasa de bloques grandes a nítido.", "Goes from large blocks to sharp.") \
	X(PaDescGlitch,        "Franjas desplazadas, separación RGB y parpadeo.", "Displaced slices, RGB split and flicker.") \
	X(PaDescRipple,        "Una onda de agua lo revela desde el toque.", "A water ripple reveals it from your tap.") \
	X(PaDescSwirl,         "Entra girando en espiral.", "Spins in with a spiral twist.") \
	/* curvas y direcciones */ \
	X(PaEaseSmooth,        "Suave", "Smooth") \
	X(PaEaseExpo,          "Exponencial", "Exponential") \
	X(PaEaseBack,          "Con rebote leve", "Overshoot") \
	X(PaEaseElastic,       "Elástica", "Elastic") \
	X(PaEaseBounce,        "Rebote", "Bounce") \
	X(PaEaseSine,          "Seno", "Sine") \
	X(PaEaseLinear,        "Lineal", "Linear") \
	X(PaDirDown,           "Hacia abajo", "Downward") \
	X(PaDirUp,             "Hacia arriba", "Upward") \
	X(PaDirLeft,           "Hacia la izquierda", "Leftward") \
	X(PaDirRight,          "Hacia la derecha", "Rightward")
