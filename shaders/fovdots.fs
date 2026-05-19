#version 460

in vec2 texCoords;

uniform sampler2D contentTexture;

out vec4 FragColor;

void main() {
    //since its grayscale, we can just use the red channel
    FragColor = vec4(texture(contentTexture, texCoords).r, texture(contentTexture, texCoords).r, texture(contentTexture, texCoords).r, 1.0);
}