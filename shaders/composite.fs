#version 460 core

in vec2 texCoords;

uniform sampler2D highTexture;
uniform sampler2D mediumTexture;
uniform sampler2D lowTexture;

uniform vec2 gaze;     // [0,1]
uniform float radius;  // in UV space
uniform bool showShading; 

out vec4 FragColor;

void main() {
    float middleR = radius * 2.0;
    float dist = distance(texCoords, gaze);

    vec4 high = texture(highTexture, texCoords);
    vec4 mid  = texture(mediumTexture, texCoords);
    vec4 low  = texture(lowTexture, texCoords);

    if (!showShading) {
        // No shading, just show the original textures for debugging
        if (dist < radius - 0.001)
            FragColor = high;
        else if (dist < middleR - 0.001)
            FragColor = mid;
        else
            FragColor = low;
        return;
    }

    if (dist < radius - 0.01) 
    FragColor = mix(high, vec4(1.0, 0.0, 0.0, 1.0), 0.05); 
    else if (dist < middleR - 0.01) // add a small gap to avoid sampling artifacts
    FragColor = mix(mid, vec4(0.0, 1.0, 0.0, 1.0), 0.05); 
    else
    FragColor = mix(low, vec4(0.0, 0.0, 1.0, 1.0), 0.05); 

}