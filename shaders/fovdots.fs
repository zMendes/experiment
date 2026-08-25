#version 330

in vec2 texCoords;

uniform sampler2D contentTexture;

uniform vec2 cropX;
uniform vec2 cropY;

out vec4 FragColor;

void main() {
    float cropMinX = cropX.x;
    float cropMaxX = cropX.y;
    float cropMinY = cropY.x;
    float cropMaxY = cropY.y;

    float croppedX = cropMinX + texCoords.x * (cropMaxX - cropMinX);
    float croppedY = cropMinY + texCoords.y * (cropMaxY - cropMinY);
    vec2 uv = vec2(croppedX, croppedY);
    float intensity = texture(contentTexture, uv).r;

    FragColor = vec4(intensity,intensity,intensity, 1.0);
}