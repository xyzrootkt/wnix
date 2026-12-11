{
  description = "A Nix-friendly OS development kit";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  inputs.limine.url = "github:Limine-Bootloader/Limine/v11.x-binary";
  inputs.limine.flake = false;

  outputs = { self, nixpkgs, limine }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" ];
      forAllSystems = function: nixpkgs.lib.genAttrs systems (system: function system);
    in
    {
      packages = forAllSystems (system:
        let
          pkgs = import nixpkgs { inherit system; };
          liminePackage = pkgs.stdenv.mkDerivation {
            pname = "limine";
            version = "11.x-binary";
            src = limine;
            dontConfigure = true;
            buildPhase = ''
              $CC -std=c99 -O2 -pipe limine.c -o limine
            '';
            installPhase = ''
              mkdir -p "$out/bin" "$out/share/wnix/limine"
              install -m755 limine "$out/bin/limine"
              install -m644 limine-bios.sys limine-bios-cd.bin limine-uefi-cd.bin \
                "$out/share/wnix/limine/"
            '';
          };
          wnixPackage = pkgs.stdenv.mkDerivation {
            pname = "wnix";
            version = "0.1.0";
            src = ./.;
            nativeBuildInputs = [ pkgs.cmake pkgs.ninja pkgs.makeWrapper ];
            configurePhase = ''
              cmake -S . -B build -G Ninja \
                -DBUILD_TESTING=OFF \
                -DWNIX_LIMINE_DIR=${liminePackage}/share/wnix/limine
            '';
            buildPhase = ''
              cmake --build build --target wnix
            '';
            installPhase = ''
              cmake --install build --prefix "$out"
              mkdir -p "$out/libexec"
              mv "$out/bin/wnix" "$out/libexec/wnix"
              makeWrapper "$out/libexec/wnix" "$out/bin/wnix" \
                --set WNIX_LIMINE_DIR "$out/limine" \
                --prefix PATH : "${liminePackage}/bin:${pkgs.xorriso}/bin"
            '';
          };
        in
        {
          default = wnixPackage;
          limine = liminePackage;
        });

      devShells = forAllSystems (system:
        let
          pkgs = import nixpkgs { inherit system; };
        in
        {
          default = pkgs.mkShell {
            packages = (with pkgs; [
                cmake
                gcc
                git
                gdb
                ninja
                qemu
                xorriso
              ]) ++ [
                self.packages.${system}.default
                self.packages.${system}.limine
              ];
            shellHook = ''
              export WNIX_LIMINE_DIR="${self.packages.${system}.limine}/share/wnix/limine"
            '';
          };
        });
    };
}
