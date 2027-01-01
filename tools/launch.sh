#!/usr/bin/env bash
# Corps commun des lanceurs « bbfx-studio » et « bbfx », sous Linux et dans Git Bash : launch.sh <programme> [options...]
#
# --build / -b compile, --release / -r prend la version rapide ; tout le reste passe au programme, dans l'ordre.
set -euo pipefail

PROGRAM="$1"; shift
PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

BUILD=0
KIND=debug
CONFIG=Debug
CMD_ARGS=()
for arg in "$@"; do
  case "$arg" in
    --build|-b) BUILD=1; continue ;;
    --release|-Release|-r) KIND=release; CONFIG=Release; continue ;;
    *.lua|*.bbfx-project)
      if [[ ! -e "$arg" ]]; then
        if [[ -e "$PROJECT_ROOT/$arg" ]]; then arg="$PROJECT_ROOT/$arg"
        else echo "Fichier introuvable : $arg" >&2; exit 1; fi
      fi ;;
  esac
  CMD_ARGS+=("$arg")
done

if [[ "$(uname -s)" == Linux ]]; then
  PRESET="linux-$KIND"
  BUILD_DIR="$PROJECT_ROOT/build/$PRESET"
  EXE="$BUILD_DIR/$PROGRAM"
  CONFIGURED="$BUILD_DIR/build.ninja"
  CMAKE_EXE=cmake
  VCPKG_HOME="${VCPKG_ROOT:-$HOME/vcpkg}"
else
  PRESET="windows-$KIND"
  BUILD_DIR="$PROJECT_ROOT/build/$PRESET"
  EXE="$BUILD_DIR/$CONFIG/$PROGRAM.exe"
  CONFIGURED="$BUILD_DIR/$PROGRAM.vcxproj"
  CMAKE_EXE=
  if [[ $BUILD -eq 1 ]]; then
    CMAKE_EXE="$(cygpath -u "$(powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(cygpath -w "$PROJECT_ROOT/tools/find-cmake.ps1")" | tr -d '\r')")"
  fi
  VCPKG_HOME="${VCPKG_ROOT:-C:/vcpkg}"
fi

if [[ $BUILD -eq 1 ]]; then
  if [[ ! -f "$CONFIGURED" ]]; then
    (cd "$PROJECT_ROOT" && VCPKG_ROOT="$VCPKG_HOME" "$CMAKE_EXE" --preset "$PRESET")
  fi
  "$CMAKE_EXE" --build "$BUILD_DIR" --target "$PROGRAM" --config "$CONFIG"
fi

if [[ ! -f "$EXE" ]]; then
  echo "Programme introuvable : $EXE" >&2
  echo "Astuce : bash $PROGRAM $([[ $KIND == release ]] && echo '--release ')--build" >&2
  exit 1
fi

# Le programme se place lui-même dans son dossier.
exec "$EXE" ${CMD_ARGS[@]+"${CMD_ARGS[@]}"}
