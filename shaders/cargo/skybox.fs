#version 460 core
in vec3 direction;
out vec4 FragColor;

void main()
{
    vec3 d = normalize(direction);
    vec3 ground = vec3(0.075, 0.12, 0.17);
    vec3 horizon = vec3(0.27, 0.39, 0.48);
    vec3 zenith = vec3(0.045, 0.10, 0.22);
    vec3 color = d.y < 0.0 ? mix(horizon, ground, smoothstep(0.0, 0.8, -d.y))
                           : mix(horizon, zenith, smoothstep(0.0, 0.85, d.y));
    vec3 sunDirection = normalize(vec3(-0.45, 0.82, 0.36));
    float sun = smoothstep(0.9988, 0.99965, dot(d, sunDirection));
    float halo = pow(max(dot(d, sunDirection), 0.0), 40.0) * 0.22;
    color += vec3(1.0, 0.72, 0.38) * (sun * 0.7 + halo);
    FragColor = vec4(color, 1.0);
}
