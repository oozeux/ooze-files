# Estructura del repositorio

Capas, hilos y contratos en [architecture.md](architecture.md).

```
src/core/        modelos, listado, operaciones, deshacer, papelera, vista previa,
                 miniaturas, dispositivos, archivos comprimidos, terminal
src/vfs/         contrato VFS, registro y backends (local, recientes, papelera)
src/settings/    configuración JSON
src/theme/       paletas, temas externos y portal del escritorio
src/app/         controlador QML, pestañas, acciones, búsqueda, instancia única,
                 proveedores de imagen, idioma, main
qml/             interfaz (Qt Quick sin QtQuick Controls)
i18n/            traducciones
tests/unit/      pruebas unitarias y de integración
nix/             devshell y paquete
Scripts/         compilación, ejecución e instalación
packaging/       archivo .desktop e iconos
```
