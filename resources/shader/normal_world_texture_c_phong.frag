#version 430 core

#include "normal_uniform.h"
#include "normal_texture_input.h"

in vec4 aPosInView;
in vec4 aNormInView;
in vec4 aColor;
in vec3 aColorTexCoord;
out vec4 FragColor;

void main()
{
    vec4 texColor = texture(BaseColorTexture, aColorTexCoord) * aColor;

    int pass = viewportRenderPass.z;
    if ((pass == 0 && texColor.a < 1.0) || (pass == 1 && texColor.a >= 1.0))
    {
        discard;
    }

    vec3 lightPos = vec3(50, 100, 100);
    vec3 ambient = 0.2 * texColor.rgb;
    vec4 normal = normalize(aNormInView);
    vec4 lightDir = normalize(vec4(lightPos, 1) - aPosInView);
    vec3 diffuse = max(dot(lightDir, normal), 0) * texColor.rgb * 0.6;
    vec4 viewDir = vec4(0, 0, 1, 0);
    vec4 halfwayDir = normalize(lightDir + viewDir);
    vec3 specular = pow(max(dot(normal, halfwayDir), 0), 8) * texColor.rgb * 0.15;
    FragColor = vec4(ambient + diffuse + specular, texColor.a);
}
