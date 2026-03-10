#version 410 core

in vec3 textureCoordinates;
out vec4 color;

uniform samplerCube skybox;
uniform vec3 tint;
uniform bool showFog;
uniform vec3 fogColor;
uniform float fogDensity;

void main()
{
    vec4 skyboxColor = texture(skybox, textureCoordinates);
    skyboxColor.rgb = tint * skyboxColor.rgb;
    if (showFog) {
        float dist = length(textureCoordinates) * 50.0;
        float fogFactor = 1.0 - exp(-fogDensity * dist);
        fogFactor = clamp(fogFactor, 0.0, 1.0);
        skyboxColor.rgb = mix(fogColor, skyboxColor.rgb, fogFactor * 0.8);
    }
    color = skyboxColor;
}
