#version 460 core
in vec3 worldPosition;
in vec3 lineColor;
out vec4 FragColor;

uniform vec3 cameraPosition;

void main()
{
    float fade = 1.0 - smoothstep(25.0, 90.0, distance(cameraPosition, worldPosition));
    FragColor = vec4(lineColor, fade);
}
