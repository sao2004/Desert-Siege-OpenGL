#version 410 core

in vec3 fPosition;
in vec3 fNormal;
in vec4 fPosEye;
in vec2 fTexCoords;
in vec4 fPosLightSpace;

out vec4 fColor;

//matrices
uniform mat4 model;
uniform mat4 view;
uniform mat3 normalMatrix;
//lighting
uniform vec3 lightDir;
uniform vec3 lightColor;
// textures
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform sampler2D shadowMap;

//components
vec3 ambient = vec3(0.f);
uniform float ambientStrength;
vec3 diffuse = vec3(0.f);
vec3 specular = vec3(0.f);
float specularStrength = 0.5f;
float shininess = 32.0f;

float constant = 1.0f;
float linear = 0.0045f;
float quadratic = 0.0075f;

uniform mat4 lightSpaceTrMatrix;

#define MAX_POINT_LIGHTS 3
uniform int numPointLights;
uniform vec3 pointLightPositions[MAX_POINT_LIGHTS];
uniform vec3 pointLightColors[MAX_POINT_LIGHTS];

uniform bool isNight;

uniform int showFog;
uniform float fogDensity;
uniform vec3 fogColor;

vec3 ambientPoint = vec3(0.f);
vec3 diffusePoint = vec3(0.f);
vec3 specularPoint = vec3(0.f);

void computeDirLight()
{
    vec3 viewPosEye = vec3(0.0f);
    //compute eye space coordinates
    vec4 fPosEye = view * model * vec4(fPosition, 1.0f);
    vec3 normalEye = normalize(normalMatrix * fNormal);

    //normalize light direction
    vec3 lightDirN = vec3(normalize(view * vec4(lightDir, 0.0f)));

    //compute view direction (in eye coordinates, the viewer is situated at the origin
    vec3 viewDir = normalize(viewPosEye - fPosEye.xyz);

    //compute half vector
    vec3 halfVector = normalize(lightDirN + viewDir);

    //compute ambient light
    ambient += ambientStrength * lightColor;

    //compute diffuse light
    diffuse += max(dot(normalEye, lightDirN), 0.0f) * lightColor;

    //compute specular light
    vec3 reflectDir = reflect(-lightDirN, normalEye);
    float specCoeff = pow(max(dot(viewDir, reflectDir), 0.0f), shininess);
    specular += specularStrength * specCoeff * lightColor;
}

void computePosLight(vec3 lightPos, vec3 lightColor)
{
    vec3 viewPosEye = vec3(0.0f);

    vec4 lightPosEye = view * vec4(lightPos, 1.0f);

    vec3 normalEye = normalize(normalMatrix * fNormal);

    vec3 lightDirN = normalize(lightPosEye.xyz - fPosEye.xyz);
    vec3 viewDir = normalize(viewPosEye - fPosEye.xyz);
    vec3 halfVector = normalize(lightDirN + viewDir);

    float dist = length(lightPosEye.xyz - fPosEye.xyz);
    float att = 1.0f / (constant + linear * dist + quadratic * (dist * dist));

    ambientPoint += att * ambientStrength * lightColor;
    diffusePoint += att * max(dot(normalEye, lightDirN), 0.0f) * lightColor;

    float specCoeff = pow(max(dot(normalEye, halfVector), 0.0f), shininess);
    specularPoint += att * specularStrength * specCoeff * lightColor;
}

void computeLights()
{
    computeDirLight();
    for(int i = 0; i < numPointLights; i++)
    {
        computePosLight(pointLightPositions[i], pointLightColors[i]);
    }
}

float computeShadow()
{
    vec3 normalizedCoords = fPosLightSpace.xyz / fPosLightSpace.w;
    normalizedCoords = normalizedCoords * 0.5 + 0.5;

    if (normalizedCoords.z > 1.0f)
        return 0.0f;

    float closestDepth = texture(shadowMap, normalizedCoords.xy).r;
    float currentDepth = normalizedCoords.z;

    // better bias
    vec3 normal = normalize(fNormal);
    vec3 lightDirection = normalize(lightDir);
    float bias = max(0.0005 * (1.0 - dot(normal, lightDirection)), 0.00005);

    // PCF for soft shadows
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for(int x = -1; x <= 1; ++x)
    {
        for(int y = -1; y <= 1; ++y)
        {
            float pcfDepth = texture(shadowMap, normalizedCoords.xy + vec2(x, y) * texelSize).r;
            shadow += (currentDepth - bias) > pcfDepth ? 1.0 : 0.0;
        }
    }
    shadow /= 9.0;
    if (isNight) {
           shadow *= 0.3; // softer shadows at night
       }
    return shadow;
}

float computeFog()
{
    float dist = length(fPosEye.xyz);
    float fogFactor = exp(-pow(dist * fogDensity, 2));
    return clamp(fogFactor, 0.0, 1.0);
}

void main()
{
    computeLights();

    //compute final vertex color
    // vec3 color = min((ambient + diffuse) * texture(diffuseTexture, fTexCoords).rgb + specular * texture(specularTexture, fTexCoords).rgb, 1.0f);
    vec3 textureDiffuse = texture(diffuseTexture, fTexCoords).rgb;
    vec3 textureSpecular = texture(specularTexture, fTexCoords).rgb;
    float shadow = computeShadow();
    vec3 lightingDir = (ambient + (1.0f - shadow) * diffuse) * textureDiffuse +
    ((1.0f - shadow) * specular) * textureSpecular;

    // Point lights
    vec3 lightingPoint = (ambientPoint + diffusePoint) * textureDiffuse +
    (specularPoint) * textureSpecular;

    vec3 finalColor = min(lightingDir + lightingPoint, 1.0f);
    if (showFog == 1) {
        float fogFactor = computeFog();
        vec3 colorWithFog = mix(fogColor, finalColor, fogFactor);
        fColor = vec4(colorWithFog, 1.0f);
    } else {
        fColor = vec4(finalColor, 1.0f);
    }
}
