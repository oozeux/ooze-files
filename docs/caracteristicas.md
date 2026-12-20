# Características

Lista completa de lo que hace Ooze Files hoy. El detalle por versión está en [CHANGELOG.md](../CHANGELOG.md).

- Navegación local con listado asíncrono en dos fases (nombres primero, metadatos
  después) e índices estables durante la carga.
- Pestañas con estado independiente (historial, selección, filtro, orden y carga),
  barra que solo aparece con más de una pestaña, reapertura de pestañas cerradas y
  restauración de sesión al iniciar.
- Historial atrás/adelante, subir carpeta, edición de ruta con autocompletado
  visual por migas de pan.
- Barra lateral de lugares XDG y del sistema.
- Vista de cuadrícula y de lista, con densidad compacta/normal/cómoda.
- Ordenación por nombre, tamaño, fecha o tipo, con carpetas siempre primero y
  orden ascendente/descendente.
- Filtro instantáneo por nombre dentro de la carpeta actual.
- Archivos ocultos visibles u ocultos (Ctrl+H).
- Apertura de archivos con la aplicación predeterminada y de la carpeta actual
  en la terminal.
- Temas claro, oscuro y automático según el esquema del sistema, con paletas
  en `~/.config/ooze-files/themes/*.json` o importadas de OozeShell/Matugen,
  qt6ct y KDE (solo lectura), acento del sistema por portal y tipografía
  configurable.
- Instancia única por D-Bus: abrir una carpeta desde otra aplicación reutiliza la
  ventana existente.
- Iconos del tema del sistema con caché en memoria y emblema en los enlaces
  simbólicos.
- Arrastrar y soltar: tira flotante con el icono y el nombre (sin fondo, con
  `(+N)` en selecciones múltiples), menú al soltar (mover, copiar o enlazar),
  destinos en carpetas y lugares, y exportación de la selección como
  `text/uri-list` a otros programas.
- «Abrir con» en el menú contextual: atajo a las aplicaciones registradas para
  el tipo del archivo (GIO), con la predeterminada primero, y «Otra aplicación…»,
  que abre un selector con búsqueda, filtros por categoría, aplicaciones usadas
  recientemente, panel de detalle y la opción «Usar siempre» para ese tipo.
- Vista previa rápida con `Espacio`: imágenes, texto, Markdown renderizado,
  póster de vídeo, primera página de PDF y carpetas, con panel de propiedades
  (tamaño, dimensiones, fechas, permisos, propietario) y navegación con las
  flechas. Las vistas de vídeo/PDF usan `ffmpeg`/`pdftoppm` si están instalados y
  lo explican si faltan.
- Miniaturas de imágenes y pósteres de vídeo en la cuadrícula (opcionales), con
  caché compartida en `~/.cache/thumbnails` y tamaño de iconos ajustable
  (pequeño, normal, grande, muy grande).
- Búsqueda recursiva con filtros por tipo (`Ctrl+Mayús+F`), con resultados en
  vivo, cancelación y tope de 2000 entradas.
- Renombrado en lote (`Mayús+F2`): buscar/reemplazar (texto o regex),
  prefijo/sufijo y numeración, con vista previa y detección de conflictos.
- Modo ligero opcional para reducir el consumo de memoria en reposo.
- Menú principal compacto con submenús (Vista, Tamaño de iconos, Densidad,
  Ordenar por, Tema, Nuevo, Herramientas) y configuración como página completa.
- Deshacer y rehacer (`Ctrl+Z`, `Ctrl+Mayús+Z` o `Ctrl+Y`) para mover, copiar,
  renombrar, crear, comprimir y enviar a la papelera.
- Copiar y cortar con marca visual en la vista: lo copiado se resalta con un
  borde de acento y lo cortado se atenúa hasta pegarlo. El portapapeles es
  interoperable con Nautilus y Dolphin y sobrevive a otras operaciones como
  borrar o mover por arrastre.
- Pegar capturas: `Ctrl+V` con una imagen en el portapapeles pide un nombre y la
  guarda en la carpeta actual (PNG por defecto; también `jpg`, `webp` y `bmp`).
- Papelera de freedesktop (ver, restaurar, vaciar) y vista de Recientes.
- Tarjeta flotante con porcentaje, bytes y tiempo restante al copiar, mover, comprimir y extraer.
- Diálogo de conflictos al copiar o mover (sobrescribir, otro nombre, combinar
  carpetas) con «Aplicar a todos».
- Comprimir (zip, tar.gz, tar.xz, tar.zst, 7z) y extraer desde el menú
  contextual, con las herramientas del sistema.
- Dispositivos en la barra lateral con montar, desmontar y expulsar (UDisks2) y
  carpetas propias en «Lugares».
- Panel de información (`F11`) y diálogo de propiedades (`Alt+Intro`).
- Configuración en una ventana flotante con pestañas, incluido el selector de
  aplicaciones predeterminadas por tipo de archivo.
- Configuración legible y editable a mano en JSON.
- Paleta de comandos (`Ctrl+K`): busca por nombre, identificador o palabras clave
  y ejecuta cualquiera de las acciones registradas sin pasar por los menús.
- Selección por marco: arrastrar con el botón izquierdo en un hueco de la vista
  selecciona lo que queda dentro; `Ctrl` alterna, `Mayús` añade, `Esc` cancela,
  el borde superior/inferior desplaza la vista y un clic en un hueco limpia la
  selección.
