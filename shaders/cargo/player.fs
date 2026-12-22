#version 460 core
in vec3 Normal;
out vec4 FragColor;

void main()
{
    float light = 0.55 + 0.45 * max(dot(normalize(Normal), normalize(vec3(-0.4, 0.8, 0.3))), 0.0);
    FragColor = vec4(vec3(0.20, 0.65, 1.00) * light, 1.0);
}
