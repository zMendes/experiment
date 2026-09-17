
#version 330 core
out vec4 FragColor;

uniform vec2 gaze;
uniform float radius;

void main()
{
    float distance = length(gl_FragCoord.xy - gaze);
    if (distance > radius) {
        discard;
    }
    FragColor = vec4(0.0, 0.0, 1.0, 0.2);
}