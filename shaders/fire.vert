#version 410 core
layout(location = 0) in vec3 vPosition;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform float time;

out float fLife;
out vec3 fColor;
out float fSize;

float hash(float n) { return fract(sin(n) * 43758.5453123); }

void main()
{
    float pid = float(gl_VertexID);


    float cycleSpeed = 2.0 + hash(pid);
    fLife = fract((time * cycleSpeed + pid * 0.1));

    vec3 offset = vPosition;


    float falling = fLife * 15.0;


    float spray = fLife * 3.0;
    float dx = (hash(pid) - 0.5) * spray;
    float dz = (hash(pid * 0.5) - 0.5) * spray;

    offset.x += dx;
    offset.y -= falling;
    offset.z += dz;

    vec4 worldPos = model * vec4(offset, 1.0);
    gl_Position = projection * view * worldPos;

    fSize = mix(40.0, 5.0, fLife);
    gl_PointSize = fSize;

    if (fLife < 0.3) {
        fColor = mix(vec3(1.0, 1.0, 0.8), vec3(1.0, 0.5, 0.0), fLife / 0.3);
    } else {
        fColor = mix(vec3(1.0, 0.5, 0.0), vec3(0.2, 0.0, 0.0), (fLife - 0.3) / 0.7);
    }
}
