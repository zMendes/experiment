
#version 330 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D screenTexture;
uniform bool showShading;
uniform vec2 cropX;
uniform vec2 cropY;

void main()
{
    float cropMinX = cropX.x;
    float cropMaxX = cropX.y;
    float cropMinY = cropY.x;
    float cropMaxY = cropY.y;

    float croppedX = cropMinX + TexCoords.x * (cropMaxX - cropMinX);
    float croppedY = cropMinY + TexCoords.y * (cropMaxY - cropMinY);
    vec2 uv = vec2(croppedX, croppedY);
    float intensity = texture(screenTexture, uv).r;
    if (showShading)
    FragColor = mix(vec4(0.0, 0.0, 1.0, 1.0), vec4(intensity, intensity, intensity, 1.0), 0.5);
    else
    FragColor = vec4(intensity, intensity, intensity, 1.0);
}