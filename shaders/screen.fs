
#version 330 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D screenTexture;
uniform bool showShading;

void main() {
    float intensity = texture(screenTexture, TexCoords).r;
    if (showShading)
    FragColor = mix(vec4(0.0, 0.0, 1.0, 1.0), vec4(intensity, intensity, intensity, 1.0), 0.5);
    else
    FragColor = vec4(intensity, intensity, intensity, 1.0);
}