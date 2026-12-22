#version 460 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;
uniform mat4 lightSpace;

out vec3 worldPosition;
out vec3 worldNormal;
out vec3 localPosition;
out vec3 localNormal;
out vec4 lightPosition;

void main()
{
    vec4 world = model * vec4(aPos, 1.0);
    worldPosition = world.xyz;
    worldNormal = mat3(transpose(inverse(model))) * aNormal;
    localPosition = aPos;
    localNormal = aNormal;
    lightPosition = lightSpace * world;
    gl_Position = proj * view * world;
}
