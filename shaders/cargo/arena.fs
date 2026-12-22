#version 460 core
in vec3 worldPosition;
in vec3 worldNormal;
in vec3 localPosition;
in vec3 localNormal;
in vec4 lightPosition;
out vec4 FragColor;

uniform vec3 materialColor = vec3(1.0);
uniform vec2 textureTiling = vec2(1.0);
uniform float materialEmission = 0.0;
uniform bool hasTexture = false;
uniform sampler2D albedoTexture;
uniform bool hasShadowMap = false;
uniform sampler2D shadowMap;
uniform vec3 lightDirection;
uniform vec3 viewPos;

vec2 panelUV()
{
    vec3 n = abs(localNormal);
    vec2 face = localPosition.xy;
    if (n.y >= n.x && n.y >= n.z) face = localPosition.xz;
    else if (n.x >= n.z) face = localPosition.zy;
    return (face * 0.5 + 0.5) * textureTiling;
}

float shadowAmount(vec3 normal, vec3 light)
{
    if (!hasShadowMap) return 0.0;
    vec3 p = lightPosition.xyz / lightPosition.w * 0.5 + 0.5;
    if (p.z > 1.0 || p.z < 0.0 || any(lessThan(p.xy, vec2(0))) || any(greaterThan(p.xy, vec2(1)))) return 0.0;
    float bias = max(0.0008 * (1.0 - dot(normal, light)), 0.00025);
    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));
    float amount = 0.0;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
            amount += p.z - bias > texture(shadowMap, p.xy + vec2(x, y) * texel).r ? 1.0 : 0.0;
    return amount / 9.0;
}

void main()
{
    vec3 color = materialColor;
    if (hasTexture) color *= texture(albedoTexture, panelUV()).rgb;
    vec3 base = pow(clamp(color, 0.0, 1.0), vec3(2.2));
    vec3 n = normalize(worldNormal);
    vec3 l = normalize(lightDirection);
    vec3 v = normalize(viewPos - worldPosition);
    vec3 h = normalize(l + v);
    float diffuse = max(dot(n, l), 0.0);
    float shadow = shadowAmount(n, l);
    float specular = pow(max(dot(n, h), 0.0), 36.0) * diffuse * (1.0 - shadow);
    float rim = pow(1.0 - max(dot(n, v), 0.0), 3.0);

    vec3 ambient = mix(vec3(0.20, 0.24, 0.32), vec3(0.36, 0.42, 0.50), n.y * 0.5 + 0.5);
    vec3 sun = vec3(1.0, 0.89, 0.72) * diffuse * (1.0 - shadow);
    vec3 lit = base * (ambient + sun + materialEmission)
        + vec3(1.0, 0.92, 0.78) * specular * 0.22
        + vec3(0.20, 0.34, 0.48) * rim * 0.09;

    vec3 displayColor = pow(1.0 - exp(-lit * 1.25), vec3(1.0 / 2.2));
    FragColor = vec4(displayColor, 1.0);
}
