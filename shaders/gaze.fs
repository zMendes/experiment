
#version 330 core
out vec4 FragColor;

uniform vec2 gaze;
uniform float radius;
uniform bool showShading;

void main()
{
    if (showShading) {
        float distance = length(gl_FragCoord.xy - gaze);
        if (distance > radius) {
            discard;
        }
        FragColor = vec4(0.0, 0.0, 1.0, 0.2);    }
    else
        discard;
}