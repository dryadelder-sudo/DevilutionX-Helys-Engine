#version 450
layout(location=0) in vec4 clipPosition;
layout(location=1) in vec3 debugColor;
layout(location=0) flat out vec3 color;
void main() { gl_Position=clipPosition; color=debugColor; }
