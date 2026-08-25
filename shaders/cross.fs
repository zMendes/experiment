#version 330 core

in vec2 fragPos;

out vec4 FragColor;

uniform vec2 center;
uniform vec2 radius;
uniform vec3 color;

void main()
{
    vec2 d = fragPos - center;

    if ((d.x * d.x) / (radius.x * radius.x) +
        (d.y * d.y) / (radius.y * radius.y) < 1.0)
    {
        discard;
    }

    FragColor = vec4(color, 1.0);
}