# Development shell for the Moto Racer World Tour decompilation (reverse
# engineering and matching decompilation of the PS1 game). `nix develop` in
# the repo, or `use flake` in a git-ignored .envrc; flake.nix exposes it as
# devShells.<system>.default.
#
# The game's compiler (GCC 2.95.2 built for the PlayStation) and maspsx are
# fetched into the repo's tools/ by `make setup`; this shell provides the rest.
{ pkgs }:
let
  py = pkgs.python3.pkgs;

  # The MIPS disassembler of tools/try_func.py and diff_func.py, not in nixpkgs.
  rabbitizer = py.buildPythonPackage rec {
    pname = "rabbitizer";
    version = "1.16.2";
    pyproject = true;
    src = py.fetchPypi {
      inherit pname version;
      hash = "sha256-KbYkVzu1fzKH60qI8Y5dr1YW8isZIw9sdaeuMoPN0Eg=";
    };
    build-system = [ py.setuptools ];
  };

  python = pkgs.python3.withPackages (
    ps: with ps; [
      capstone # MIPS disassembly of SCES_030.37 and the code overlays
      pillow # dump textures / images to PNG
      numpy
      # decompilation
      rabbitizer
      pycparser # m2c, decomp-permuter
      toml # decomp-permuter
      levenshtein # decomp-permuter
      graphviz # m2c control-flow graphs
    ]
  );

  # m2c (MIPS to C decompiler), run from its source tree.
  m2c-src = pkgs.fetchFromGitHub {
    owner = "matt-kempster";
    repo = "m2c";
    rev = "708d2d2cb2698f091a92492b328f73b24209f72d";
    hash = "sha256-1CT+8k2ZFvLPYg/BORilS9csNrqbHgYLJ+6p3+OxrpE=";
  };
  m2c = pkgs.writeShellScriptBin "m2c" ''
    exec ${python}/bin/python3 ${m2c-src}/m2c.py "$@"
  '';
in
pkgs.mkShell {
  packages = with pkgs; [
    p7zip # unpack the .7z data track of the disc dump
    ecmtools # ecm2bin: undo ECM compression of the data track
    ffmpeg # decode the .ape CD-DA audio tracks
    xxd
    ghidra # headless decompilation of SCES_030.37 / LANGIMG.DAT (analyzeHeadless)
    mednafen # boot test images (tools/emutest.py)
    xvfb-run # headless X server for mednafen
    xdotool # send controller key presses to mednafen
    python # tools/*.py, m2c
    # decompilation
    pkgsCross.mipsel-linux-gnu.buildPackages.binutils # mipsel-unknown-linux-gnu-{as,ld,objcopy,objdump}
    objdiff # compare functions against the original
    graphviz # m2c control-flow graphs
    m2c
    _7zz # tools/fetch_psyq.sh (the PsyQ 4.4 archive)
    clang-tools # clang-format 21, tools/format.py
  ];
}
