{
  description = "CManga comic reader for x86_64 Linux";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { nixpkgs, ... }:
    let
      system = "x86_64-linux";
      pkgs = nixpkgs.legacyPackages.${system};
      cmanga = pkgs.callPackage ./package.nix {};
    in {
      packages.${system} = {
        inherit cmanga;
        default = cmanga;
      };
      devShells.${system}.default = import ./shell.nix { inherit pkgs; };
    };
}
