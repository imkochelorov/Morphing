#version 330 core

layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 texCoord;
layout(location=3) in vec3 pos2;
layout(location=4) in vec3 normal2;

uniform mat4 mvp;
uniform mat4 model;
uniform float morphFactor;

out vec3 fragPos;
out vec3 fragNormal;
out vec2 fragTexCoord;

void main()
{
    vec3 p = mix(pos, pos2, morphFactor);
    vec3 n = normalize(mix(normal, normal2, morphFactor));

    fragPos = vec3(model * vec4(p, 1.0));
    fragNormal = mat3(transpose(inverse(model))) * n;
    fragTexCoord = texCoord;

    gl_Position = mvp * vec4(p, 1.0);
}