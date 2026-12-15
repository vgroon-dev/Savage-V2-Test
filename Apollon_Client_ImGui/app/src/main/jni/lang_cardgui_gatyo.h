#pragma once
// Textos del modo Tarjetas (cardgui_gatyo.h). Lista aparte para no tocar las
// de otros modulos; lang_gatyo.h la suma al enum y a las tablas de idioma.

#define GATYO_CARDGUI_STRINGS(X) \
	X(LayoutCards,         "Tarjetas", "Cards") \
	X(TipLayoutCards,      "Tarjetas: una ventana grande con las categorías a la izquierda y cada módulo en una tarjeta con su descripción, fijar e interruptor. Los sliders se mueven arrastrando en horizontal (doble toque para escribir el número); un toque suelto no los cambia.", "Cards: one large window with the categories on the left and every module on a card with its description, pin and switch. Sliders move by dragging sideways (double tap to type the number); a single tap does not change them.") \
	X(CdSection,           "Modo Tarjetas", "Cards mode") \
	X(CdWindowSize,        "Tamaño de la ventana", "Window size") \
	X(CdOpacity,           "Opacidad del fondo", "Background opacity") \
	X(CdColors,            "Colores", "Colors") \
	X(CdColorsMono,        "Monocromo", "Monochrome") \
	X(CdColorsTheme,       "Tema y acento", "Theme and accent") \
	X(TipCdColors,         "Monocromo usa grises neutros con interruptores blancos; Tema y acento usa los colores del tema elegido.", "Monochrome uses neutral greys with white switches; Theme and accent uses the colors of the chosen theme.") \
	X(CdColumns,           "Columnas", "Columns") \
	X(CdColumnsAuto,       "Automático", "Automatic") \
	X(CdColumnsOne,        "Una", "One") \
	X(CdColumnsTwo,        "Dos", "Two") \
	X(CdShowDesc,          "Descripción en las tarjetas", "Description on cards") \
	X(CdCenter,            "Centrar la ventana", "Center the window") \
	X(TipCdHeader,         "Arrastra la barra superior para mover la ventana.", "Drag the top bar to move the window.") \
	X(CdNoConfig,          "Sin perfil", "No config") \
	X(TipCdConfig,         "Perfil guardado o cargado por última vez. Tócalo para ir a Configs.", "Last saved or loaded profile. Tap it to open Configs.") \
	X(CdActiveOf,          "%d de %d activos", "%d of %d on") \
	X(CdResults,           "Resultados", "Results") \
	X(CdPinned,            "Fijados", "Pinned") \
	X(CdPinnedEmpty,       "Toca el alfiler de un módulo para fijarlo aquí.", "Tap a module's pin to keep it here.") \
	X(CdPin,               "Fijar", "Pin") \
	X(CdUnpin,             "Quitar de fijados", "Unpin") \
	X(CdFullPage,          "Página completa", "Full page") \
	X(TipCdFullPage,       "Muestra la página como en el panel, con sus pestañas y listas.", "Shows the page like the panel does, with its tabs and lists.") \
	X(CdBackToCards,       "Tarjetas", "Cards") \
	X(CdPageSettings,      "Ajustes de la página", "Page settings") \
	X(CdDescMovement,      "Velocidad, vuelo, saltos y física", "Speed, flight, jumps and physics") \
	X(CdDescCombat,        "Auras, cristales, explosivos y defensa", "Auras, crystals, explosives and defense") \
	X(CdDescBuilding,      "Colocar, minar y mapart", "Placing, mining and mapart") \
	X(CdDescPlayers,       "Amigos, bots y jugador falso", "Friends, bots and fake player") \
	X(CdDescVisuals,       "ESP, X-Ray, cámara y efectos", "ESP, X-Ray, camera and effects") \
	X(CdDescHud,           "Información en pantalla", "On-screen information") \
	X(CdDescAppearance,    "Tema, fondo, diseño y animaciones del menú", "Theme, background, layout and menu animations") \
	X(CdDescKeybinds,      "Botones en pantalla y atajos", "On-screen buttons and shortcuts") \
	X(CdDescOther,         "Chat, comandos y utilidades", "Chat, commands and utilities") \
	X(CdDescConfig,        "Perfiles, exportar e importar", "Profiles, export and import") \
	X(CdDescInfo,          "Versión, créditos y comunidad", "Version, credits and community") \
	X(CdDescPinned,        "Los módulos que fijaste, de todas las categorías", "The modules you pinned, from every category") \
	X(CdSearchHint,        "Toca la lupa para buscar", "Tap the magnifier to search")
