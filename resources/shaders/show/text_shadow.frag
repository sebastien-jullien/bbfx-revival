#version 330 core
flat in vec2 vBand;
in float vHigh;
void main() { if (vHigh < vBand.x || vHigh > vBand.y) discard; }
