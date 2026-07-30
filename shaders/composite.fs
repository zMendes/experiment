#version 330 core

in vec2 texCoords;

uniform sampler2D highTexture;
uniform sampler2D mediumTexture;
uniform sampler2D lowTexture;

uniform vec2 gaze;       // [0,1]
uniform vec2 radius;     // ellipse radii in normalized coords
uniform bool showShading;

out vec4 FragColor;

void main()
{
    vec2 d = texCoords - gaze;

    float padding = 0.009;

    vec2 innerRadius  = radius - vec2(padding);
    vec2 middleRadius = radius * 2.0 - vec2(padding);

    float innerDist =
        (d.x * d.x) / (innerRadius.x * innerRadius.x) +
        (d.y * d.y) / (innerRadius.y * innerRadius.y);

    float middleDist =
        (d.x * d.x) / (middleRadius.x * middleRadius.x) +
        (d.y * d.y) / (middleRadius.y * middleRadius.y);

    vec4 high = texture(highTexture, texCoords);
    vec4 mid  = texture(mediumTexture, texCoords);
    vec4 low  = texture(lowTexture, texCoords);

    if (!showShading)
    {
        if (innerDist < 1.0)
            FragColor = high;
        else if (middleDist < 1.0)
            FragColor = mid;
        else
            FragColor = low;

        return;
    }

    if (innerDist < 1.0)
        FragColor = mix(high, vec4(1.0, 0.0, 0.0, 1.0), 0.05);
    else if (middleDist < 1.0)
        FragColor = mix(mid, vec4(0.0, 1.0, 0.0, 1.0), 0.05);
    else
        FragColor = mix(low, vec4(0.0, 0.0, 1.0, 1.0), 0.05);
}