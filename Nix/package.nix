{
  pkgs,
  ...
}:
let
  gccStdenv = pkgs.gcc16Stdenv;
  deps = import ./deps.nix { inherit pkgs; };
  version = builtins.head (builtins.split "\n" (builtins.readFile ../VERSION.md));
in
gccStdenv.mkDerivation {
  pname = "Lumina-CS100433-Project";
  inherit version;
  src = pkgs.lib.cleanSource ../.;

  inherit (deps) nativeBuildInputs buildInputs;

  meta = {
    description = "Lumina TongJi Computer Science 2026";
    platforms = pkgs.lib.platforms.all;
  };
}
