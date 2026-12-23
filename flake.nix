{
  description = "Moto Racer World Tour decompilation: development shell";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs =
    { nixpkgs, ... }:
    let
      systems = [ "x86_64-linux" ];
      forAll = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
    in
    {
      # `nix develop`, or `use flake` in a git-ignored .envrc.
      devShells = forAll (pkgs: {
        default = import ./nix/devshell.nix { inherit pkgs; };
      });

      formatter = forAll (pkgs: pkgs.nixfmt-tree);
    };
}
