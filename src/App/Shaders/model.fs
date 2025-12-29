#version 330 core

in vec3 fragPos;
in vec3 fragNormal;
in vec2 fragTexCoord;

uniform sampler2D diffuseTexture;
uniform samplerCube skybox;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform vec3 lightColor;

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    bool useLight;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;

    vec3 diffuse;
    vec3 specular;

    float constant;
    float linear;
    float quadratic;

    bool useLight;
};

uniform DirLight dirLight;
uniform SpotLight spotLight;

out vec4 FragColor;

vec3 CalcDirLight(DirLight light, vec3 norm, vec3 viewDir, vec4 texColor) {
    vec3 lightDir = normalize(-light.direction);

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * light.diffuse;

    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
    vec3 specular = 0.5 * spec * light.specular;

    vec3 ambientSkybox = texture(skybox, norm).rgb;
    vec3 ambient = light.ambient * mix(lightColor, ambientSkybox, 0.5);

    return (ambient + diffuse + specular) * texColor.rgb;
}

vec3 CalcSpotLight(SpotLight light, vec3 norm, vec3 viewDir, vec4 texColor) {
     vec3 lightDir = normalize(light.position - fragPos);

    float theta = dot(lightDir, normalize(-light.direction));

    if (theta < light.outerCutOff) {
        return vec3(0.0, 0.0, 0.0) * texColor.rgb;
    }

    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = 0.0;

    if (epsilon > 0.0001) {
        intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    } else {
        intensity = (theta >= light.cutOff) ? 1.0 : 0.0;
    }

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * light.diffuse;

    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = 0.5 * spec * light.specular;

    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance +
                               light.quadratic * (distance * distance));

    diffuse *= attenuation * intensity;
    specular *= attenuation * intensity;

    return (diffuse + specular) * texColor.rgb;
}


void main() {
    vec3 norm = normalize(fragNormal);
    vec3 viewDir = normalize(viewPos - fragPos);
    vec4 texColor = texture(diffuseTexture, fragTexCoord);

    vec3 result = vec3(0.0);

    vec3 ambientSkybox = texture(skybox, norm).rgb;
    float ambientStrength = 0.0;
    vec3 ambient = ambientStrength * mix(lightColor, ambientSkybox, 0.5);
    result = ambient * texColor.rgb;

    if (dirLight.useLight) {
        result += CalcDirLight(dirLight, norm, viewDir, texColor);
    }
    if (spotLight.useLight) {
        result += CalcSpotLight(spotLight, norm, viewDir, texColor);
    }
    FragColor = vec4(result, texColor.a);
}
