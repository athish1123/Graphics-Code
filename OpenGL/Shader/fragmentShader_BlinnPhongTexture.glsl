#version 410 core

layout(location = 0) out vec4 fragmentColor;

in vec4 normal;
in vec4 lightDir;
in vec4 worldPosition;
in vec4 lightSpacePosition;
in vec2 texCoord;

uniform sampler2D diffuseTexture;
uniform sampler2D shadowMap;
uniform bool useTexture;
uniform bool depthOnlyPass;
uniform vec3 diffuseComponent;
uniform vec3 specularComponent;
uniform vec3 ambientComponent;
uniform vec3 cameraPosWorld;
uniform float shininess;

float calculateShadow(vec4 positionInLightSpace, vec3 surfaceNormal, vec3 lightDirection)
{
    vec3 projectedCoords = positionInLightSpace.xyz / positionInLightSpace.w;
    projectedCoords = projectedCoords * 0.5 + 0.5;

    if (projectedCoords.z > 1.0 ||
        any(lessThan(projectedCoords, vec3(0.0))) ||
        any(greaterThan(projectedCoords, vec3(1.0)))) {
        return 0.0;
    }

    float bias = max(0.002 * (1.0 - dot(surfaceNormal, lightDirection)), 0.0005);
    vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));
    float shadow = 0.0;

    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float closestDepth = texture(
                shadowMap,
                projectedCoords.xy + vec2(x, y) * texelSize).r;
            shadow += projectedCoords.z - bias > closestDepth ? 1.0 : 0.0;
        }
    }

    return shadow / 9.0;
}

void main(void)
{
    if (depthOnlyPass) {
        fragmentColor = vec4(0.0);
        return;
    }

    vec3 N = normalize(normal.xyz);
    vec3 L = normalize(lightDir.xyz);
    vec3 V = normalize(cameraPosWorld - worldPosition.xyz);
    vec3 H = normalize(L + V);

    vec3 materialDiffuse = useTexture
        ? texture(diffuseTexture, texCoord).rgb
        : diffuseComponent;
    float diffuseIntensity = max(dot(N, L), 0.0);
    float specularIntensity =
        diffuseIntensity > 0.0
            ? pow(max(dot(N, H), 0.0), shininess)
            : 0.0;

    vec3 ambient = ambientComponent * materialDiffuse;
    vec3 diffuse = materialDiffuse * diffuseIntensity;
    vec3 specular = specularComponent * specularIntensity;
    float shadow = calculateShadow(lightSpacePosition, N, L);

    fragmentColor = vec4(ambient + (1.0 - shadow) * (diffuse + specular), 1.0);
}
