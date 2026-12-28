#!/usr/bin/env bash
# Lance une démo du moteur : ./run-demo.sh demo_geosphere.lua [-r pour la version rapide]
DEMO="demo_video.lua"
[[ "${1:-}" == *.lua ]] && { DEMO="$1"; shift; }
exec bash "$(dirname "${BASH_SOURCE[0]}")/bbfx" "$@" "lua/demos/$DEMO"
