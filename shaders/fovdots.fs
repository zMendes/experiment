#version 460

in vec2 texCoords;

uniform sampler2D contentTexture;

out vec4 FragColor;

void main() {
    float intensity = texture(contentTexture, texCoords).r;
    FragColor = vec4(intensity, intensity, intensity, 1.0);
}