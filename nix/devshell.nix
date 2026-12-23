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

  # splat and its MIPS disassembler, not in nixpkgs.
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
  spimdisasm = py.buildPythonPackage rec {
    pname = "spimdisasm";
    version = "1.42.4";
    pyproject = true;
    src = py.fetchPypi {
      inherit pname version;
      hash = "sha256-CiyNtUYVImKIt/bIbtzIRKZU35YyFXL6i441Zn4bkD8=";
    };
    # twine is listed as a build requirement but only used for uploading.
    postPatch = ''
      substituteInPlace pyproject.toml --replace-fail '"twine>=6.1.0", ' ""
    '';
    build-system = with py; [
      setuptools
      wheel
    ];
    dependencies = [ rabbitizer ];
  };
  pylibyaml = py.buildPythonPackage rec {
    pname = "pylibyaml";
    version = "0.1.0";
    pyproject = true;
    src = py.fetchPypi {
      inherit pname version;
      hash = "sha256-O1jeoGGQPARonjX6tj7BSffPXoLwgIvTQl+zqzlQYj4=";
    };
    build-system = [ py.setuptools ];
    dependencies = [ py.pyyaml ];
  };
  # N64 image segments; splat imports it at startup even for PS1 projects.
  n64img = py.buildPythonPackage rec {
    pname = "n64img";
    version = "0.3.3";
    pyproject = true;
    src = py.fetchPypi {
      inherit pname version;
      hash = "sha256-SIs3kW60qUMjHq9JzpBS99b5b3yQcS7zrqqu9J47vxI=";
    };
    build-system = with py; [
      setuptools
      wheel
    ];
    dependencies = [ py.pypng ];
  };
  # N64 display lists and Yay0/Yaz0 compression: also imported at startup.
  pygfxd = py.buildPythonPackage rec {
    pname = "pygfxd";
    version = "1.0.5";
    pyproject = true;
    src = py.fetchPypi {
      inherit pname version;
      hash = "sha256-sx9fhi3MwuD6pgXMFs1joi/rMkTAeiBjA3Qh/NP2cUU=";
    };
    build-system = [ py.setuptools ];
  };
  crunch64 = py.buildPythonPackage rec {
    pname = "crunch64";
    version = "0.6.2";
    pyproject = true;
    src = py.fetchPypi {
      inherit pname version;
      hash = "sha256-zMrtEtYRc8F96WMMUfWCXGe+Fx/7ptcUhS1rZp9nphE=";
    };
    cargoDeps = pkgs.rustPlatform.fetchCargoVendor {
      inherit pname version src;
      hash = "sha256-mI6ydUTrfyO6xOdhMAaKyWS6OIp0OuZdkP4BzvcFRJE=";
    };
    nativeBuildInputs = with pkgs.rustPlatform; [
      cargoSetupHook
      maturinBuildHook
    ];
  };
  splat64 = py.buildPythonPackage rec {
    pname = "splat64";
    version = "0.50.0";
    pyproject = true;
    src = py.fetchPypi {
      inherit pname version;
      hash = "sha256-9TvDo/7NG3oBNnUJvs51ScWOjLmEmASr2eDzD34Vywo=";
    };
    build-system = [ py.hatchling ];
    # Exact pins upstream; nixpkgs' versions are newer and compatible.
    pythonRelaxDeps = true;
    dependencies = with py; [
      colorama
      intervaltree
      pylibyaml
      n64img
      pygfxd
      crunch64
      pyyaml
      tqdm
      rabbitizer
      spimdisasm
    ];
  };

  python = pkgs.python3.withPackages (
    ps: with ps; [
      capstone # MIPS disassembly of SCES_030.37 and the code overlays
      pillow # dump textures / images to PNG
      numpy
      # decompilation
      splat64
      spimdisasm
      rabbitizer
      pyyaml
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
    python # tools/*.py, splat, m2c
    # decompilation
    pkgsCross.mipsel-linux-gnu.buildPackages.binutils # mipsel-unknown-linux-gnu-{as,ld,objcopy,objdump}
    objdiff # compare functions against the original
    graphviz # m2c control-flow graphs
    m2c
    _7zz # tools/fetch_psyq.sh (the PsyQ 4.4 archive)
    clang-tools # clang-format 21, tools/format.py
  ];
}
