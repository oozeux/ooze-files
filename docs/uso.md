# Uso

```sh
ooze-files                 # restaura la sesión o abre la última carpeta / $HOME
ooze-files ~/Descargas     # carpeta concreta en la pestaña activa
ooze-files ~/nota.txt      # abre la carpeta y selecciona el archivo
ooze-files --select ~/a.txt
ooze-files --new-tab ~/tmp # pestaña nueva si ya hay una instancia abierta
ooze-files --new-window ~/tmp
ooze-files --debug         # registro detallado
```

`--new-tab` (`-t`) añade una pestaña a la instancia existente; en un arranque en
frío simplemente abre la primera pestaña. `--new-window` (`-n`) o **Ctrl+N**
abren una ventana independiente (otro proceso). Esas ventanas no guardan cambios
de configuración ni de sesión, para no pisar los de la ventana principal. Al arrancar sin ruta explícita se restauran las pestañas de la
sesión anterior (configurable en Ajustes → Comportamiento → Pestañas).

## Integración con el escritorio

`packaging/ooze-files.desktop` declara `MimeType=inode/directory`, así que puede
registrarse como manejador de carpetas. La instancia única expone
`org.ooze.Files` en `/org/ooze/Files`; la API está documentada en
[architecture.md](architecture.md#instancia-única).

Atajos en [atajos.md](atajos.md) y configuración en [configuration.md](configuration.md).
