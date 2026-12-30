#version 330 core
#include <show_common.glsl>
#include <tunnel.glsl>
// Light comes in through the missing slabs, and from one way into the other.
void main() { if (opened() || missing()) discard; }
