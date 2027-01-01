#!/usr/bin/env bash
# Lance une démo du moteur : bash run-demo.sh demo_geosphere.lua [-r pour la version rapide] [--build pour compiler avant]
DEMO="demo_video.lua"; REST=()
for one in "$@"; do
  case "$one" in *.lua) DEMO="${one#lua/demos/}" ;; *) REST+=("$one") ;; esac
done
exec bash "$(dirname "${BASH_SOURCE[0]}")/bbfx" ${REST[@]+"${REST[@]}"} "lua/demos/$DEMO"
