{
  description = "Ooze Files: administrador de archivos minimalista para Wayland";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.05";

  outputs = { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" ];
      forAllSystems = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
    in
    {
      packages = forAllSystems (pkgs: rec {
        ooze-files = pkgs.callPackage ./nix/package.nix { poppler_utils = pkgs.poppler-utils; };
        default = ooze-files;
      });

      apps = forAllSystems (pkgs: {
        default = {
          type = "app";
          program = "${self.packages.${pkgs.stdenv.hostPlatform.system}.default}/bin/ooze-files";
        };
      });

      overlays.default = final: prev: {
        ooze-files = final.callPackage ./nix/package.nix { poppler_utils = final.poppler-utils; };
      };

      devShells = forAllSystems (pkgs: {
        default = pkgs.callPackage ./nix/devshell.nix { };
      });

      formatter = forAllSystems (pkgs: pkgs.nixfmt-rfc-style);
    };
}
