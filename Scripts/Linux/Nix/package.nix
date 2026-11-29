{
  pkgs,
  inputs,
  ...
}:
let
  gccStdenv = pkgs.gcc16Stdenv;
  deps = import ./deps.nix { inherit pkgs; };
  version = builtins.head (builtins.split "\n" (builtins.readFile ../../../VERSION.md));

  # A Git submodule is copied as an empty directory in the flake source tree.
  # Stitch the fetched LumenEngine checkout back in so Meson can use it as a
  # subproject.
  src = pkgs.runCommand "Lumina-CS100433-Project-source" { } ''
    mkdir -p "$out"
    cp -a ${pkgs.lib.cleanSource ../../../.}/. "$out/"
    chmod -R u+w "$out"
    mkdir -p "$out/ThirdParty/LumenEngine"
    cp -a ${inputs.lumen-engine}/. "$out/ThirdParty/LumenEngine/"
  '';
in
gccStdenv.mkDerivation {
  pname = "Lumina-CS100433-Project";
  inherit version src;

  inherit (deps) nativeBuildInputs buildInputs;

  meta = {
    description = "Lumina TongJi Computer Science 2026";
    platforms = pkgs.lib.platforms.all;
  };
}
