
#version 330 core
out vec4 FragColor;

uniform vec2 gaze;
uniform float radius;
uniform vec4 color;

void main()
{
    float distance = length(gl_FragCoord.xy - gaze);
    if (distance > radius) {
        discard;
    }
    FragColor = vec4(color);
}