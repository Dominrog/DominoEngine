#version 460 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;

uniform mat4 view;
uniform mat4 proj;

out vec3 worldPosition;
out vec3 lineColor;

void main()
{
    worldPosition = position;
    lineColor = color;
    gl_Position = proj * view * vec4(position, 1.0);
}
