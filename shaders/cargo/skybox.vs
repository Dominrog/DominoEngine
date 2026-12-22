#version 460 core
layout(location = 0) in vec3 aPos;

uniform mat4 view;
uniform mat4 proj;
out vec3 direction;

void main()
{
    direction = aPos;
    vec4 clip = proj * mat4(mat3(view)) * vec4(aPos, 1.0);
    gl_Position = vec4(clip.xy, clip.w * 0.99999, clip.w);
}
