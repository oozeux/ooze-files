# Ventana de configuración

Documenta `qml/pages/SettingsWindow.qml`.

Es una ventana propia (`Window` con `flags: Qt.Dialog` y la principal como
`transientParent`), no una capa dentro de la ventana principal. Así un compositor
con mosaico la trata como un diálogo y la deja flotando, que se puede mover y
redimensionar (820×600, mínimo 580×400). Se abre con `Ctrl+,`, desde el menú
principal o desde la paleta; `Esc` o «Cerrar» la cierran.

## Pestañas

| Pestaña | Contenido |
|---|---|
| Apariencia | tema y paleta (con muestras y carpeta de paletas), tipografía (familia y tamaño del texto) y cristal |
| Vista | vista, densidad, estilo de cuadrícula, tamaño de iconos, miniaturas, panel de información y modo ligero |
| Comportamiento | idioma, mostrar ocultos, abrir con un clic, pestañas, ventanas y archivos comprimidos |
| Aplicaciones | aplicación predeterminada por tipo de archivo |
| Avanzado | modo ligero, terminal, dependencias opcionales y acceso a `config.json` |
| Acerca de | versión, licencia y enlaces del proyecto |

Los cambios se aplican al momento y se guardan con el retardo habitual de la
configuración; no hay botones de aceptar o aplicar.

## Estructura de cada página

Todas las páginas siguen la misma jerarquía, definida por componentes en línea al
principio del archivo:

| Componente | Función |
|---|---|
| `PageHeader` | título de la página (grande) y una línea de subtítulo |
| `Section` | grupo con título, descripción opcional y una tarjeta que contiene las filas |
| `Hint` | nota de ayuda dentro de una tarjeta, en gris y más pequeña |
| `Divider` | línea fina para separar subgrupos dentro de una misma tarjeta |
| `PageView` | área desplazable con márgenes laterales de `2,8 × Theme.pad` y espacio entre secciones de `2,2 × Theme.pad` |

Las filas reutilizan `ChoiceRow` (opciones excluyentes), `ToggleOption`
(interruptor), `StepperOption` (valor numérico con `−` y `+`), `TextField`,
`InfoRow` (etiqueta y valor) y `LinkRow` (enlace que se abre en el navegador). Las
etiquetas ocupan una columna fija para que los controles queden alineados.

La barra izquierda marca la pestaña activa con una píldora de acento y el texto en
`Theme.textOnAccent`, igual que la barra lateral del gestor. La barra de scroll se
oculta sola.

## Tamaño del texto

«Tamaño del texto» (Apariencia → Tipografía) cambia `ui.fontSize`, un valor en
píxeles entre 9 y 24 que no depende de la densidad: la densidad solo modifica los
espacios y las alturas (`pad`, `rowHeight`, `headerHeight`…). `Theme.fontSize` es
`ui.fontSize` multiplicado por `ui.fontScale`.

## Acerca de

Muestra `App.version` (la versión con la que se compiló, tomada de
`CMakeLists.txt`) y `App.homepage` (`HOMEPAGE_URL` del proyecto), de modo que el
número de versión y la dirección del repositorio se definen en un único sitio. La
versión ya no aparece al final del menú principal.

## Aplicaciones predeterminadas

Cada fila es una categoría de tipos MIME:

| Categoría | Tipos |
|---|---|
| Carpetas | `inode/directory` |
| Texto | `text/plain`, `text/markdown` |
| Imágenes | PNG, JPEG, GIF, WebP, SVG, BMP, TIFF, AVIF |
| Vídeo | MP4, Matroska, WebM, QuickTime, AVI, MPEG |
| Audio | MP3, FLAC, Ogg, WAV, MP4, Opus |
| Documentos PDF y libros | `application/pdf`, EPUB |
| Archivos comprimidos | zip, tar, gzip, 7z, rar |
| Navegador web | `text/html` y los esquemas `http` y `https` |

El botón muestra la aplicación actual y abre una lista con las aplicaciones
registradas para esa categoría (la unión de las de todos sus tipos). Al elegir
una se llama a `g_app_info_set_as_default_for_type` para cada tipo de la
categoría, lo que escribe `~/.config/mimeapps.list`. Esa preferencia es la
estándar de FreeDesktop, así que la comparten el resto de aplicaciones y «Abrir
con» la respeta de inmediato.

Una categoría sin aplicaciones registradas aparece deshabilitada como «Sin
aplicaciones». Cuando no hay una predeterminada explícita, GIO considera la
primera registrada y eso es lo que se muestra.

## Hyprland y otros compositores con mosaico

La ventana se declara como diálogo con ventana padre, y Hyprland suele dejarla
flotante. Si en tu configuración aparece en mosaico, fuerza la regla:

```
windowrulev2 = float, class:^(ooze-files)$, title:^(Configuración)$
windowrulev2 = size 820 600, class:^(ooze-files)$, title:^(Configuración)$
windowrulev2 = center, class:^(ooze-files)$, title:^(Configuración)$
```

`ooze-files` es el nombre de archivo de escritorio que fija `main.cpp`.

## Navegación y paletas

- La lista lateral lleva iconos y un buscador «Buscar ajuste»: busca por etiqueta en `searchIndex` y al pulsar un resultado abre su página.
- Las paletas se muestran como tarjetas con tres muestras (fondo, acento y peligro). `ThemeStore::choices` aporta `swatchDark` y `swatchLight`; las fuentes del sistema (OozeShell, qt6ct, KDE) no tienen muestra hasta que se seleccionan.
- La tipografía vacía muestra el marcador «Sistema» y una línea de muestra con la familia escrita.

## Red

Avanzado incluye la sección «Red», que activa el módulo opcional de ubicaciones de red. El cambio se aplica al
reiniciar; ver [red.md](red.md).
