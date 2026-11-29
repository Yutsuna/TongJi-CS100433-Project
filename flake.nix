{
  description = "TongJi-CS100433-Project";
  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-unstable";
    lumen-engine = {
      url = "github:Yutsuna/LumenEngine/Fix/156-lumen-nix-build-scope";
      flake = false;
    };
  };

  outputs =
    inputs@{
      self,
      nixpkgs,
      ...
    }:
    let
      allSystems = [
        "x86_64-linux"
        "aarch64-linux"
        "x86_64-darwin"
        "aarch64-darwin"
      ];
      forAllSystems = f: nixpkgs.lib.genAttrs allSystems (system: f (import nixpkgs { inherit system; }));
    in
    {
      packages = forAllSystems (pkgs: {
        default = pkgs.callPackage ./Scripts/Linux/Nix/package.nix { inherit inputs; };
      });
      devShells = forAllSystems (pkgs: {
        default = pkgs.callPackage ./Scripts/Linux/Nix/shell.nix { inherit inputs; };
      });
    };
}
