#version 460 core
in vec3 Normal;
out vec4 FragColor;

void main()
{
    float light = 0.60 + 0.40 * max(dot(normalize(Normal), normalize(vec3(-0.4, 0.8, 0.3))), 0.0);
    FragColor = vec4(vec3(0.18, 0.78, 0.42) * light, 1.0);
}
