{ lib
, stdenv
, cmake
, ninja
, pkg-config
, glib
, libarchive
, qt6
, ffmpeg
, squashfsTools
, poppler_utils
, _7zz
}:

stdenv.mkDerivation (finalAttrs: {
  pname = "ooze-files";
  version = "0.1.56";

  src = lib.cleanSourceWith {
    src = ../.;
    filter = path: type:
      let
        base = baseNameOf path;
      in
      !(builtins.elem base [ "build" "result" ".git" ".cache" ])
      && !(lib.hasPrefix "build-" base)
      && !(lib.hasPrefix "result-" base);
  };

  nativeBuildInputs = [
    cmake
    ninja
    pkg-config
    qt6.wrapQtAppsHook
    qt6.qttools
  ];

  buildInputs = [
    glib
    glib.dev
    libarchive
    qt6.qtbase
    qt6.qtdeclarative
    qt6.qtwayland
    qt6.qtsvg
    ffmpeg
    squashfsTools
    poppler_utils
    _7zz
  ];

  qtWrapperArgs = [
    "--prefix PATH : ${lib.makeBinPath [ ffmpeg squashfsTools poppler_utils _7zz ]}"
  ];

  cmakeFlags = [
    "-DOOZE_FILES_BUILD_TESTS=OFF"
    "-DOOZE_FILES_INSTALL_DBUS_SERVICE=ON"
    "-DCMAKE_BUILD_TYPE=Release"
  ];

  doCheck = false;

  meta = {
    description = "Administrador de archivos minimalista para Wayland";
    homepage = "https://github.com/oozeux/ooze-files";
    license = lib.licenses.gpl3Plus;
    mainProgram = "ooze-files";
    platforms = lib.platforms.linux;
  };
})
