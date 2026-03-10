#version 410 core

in float fLife;
in vec3 fColor;
in float fSize;

out vec4 fragColor;

void main()
{
    vec2 coord = gl_PointCoord - vec2(0.5);
    float dist = length(coord);

    if (dist > 0.5) {
        discard;
    }

    float alpha = 1.0 - (dist * 2.0);
    alpha = pow(alpha, 2.0);

    alpha *= (1.0 - fLife);

    float brightness = 1.0 + (1.0 - dist * 2.0) * 0.5;

    vec3 finalColor = fColor * brightness;

    fragColor = vec4(finalColor, alpha);
}
