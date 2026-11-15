#version 430 core

#include "normal_uniform.h"
#include "normal_texture_input.h"

in vec4 aPosInView;
in vec4 aNormInView;
in vec4 aColor;
in vec3 aColorTexCoord;
in vec3 aNormalTexCoord;
out vec4 FragColor;

void main()
{
    vec4 texColor = texture(BaseColorTexture, aColorTexCoord) * aColor;

    int pass = viewportRenderPass.z;
    if ((pass == 0 && texColor.a < 1.0) || (pass == 1 && texColor.a >= 1.0))
    {
        discard;
    }

    vec3 normalInView = dot(aNormInView.xyz, aNormInView.xyz) < 1e-8 ? vec3(0, 0, 1) : aNormInView.xyz;

    vec3 dpx = dFdx(aPosInView.xyz);
    vec3 dpy = dFdy(aPosInView.xyz);
    vec2 duvx = dFdx(aNormalTexCoord.xy);
    vec2 duvy = dFdy(aNormalTexCoord.xy);
    vec3 dpyperp = cross(dpy, normalInView);
    vec3 dpxperp = cross(normalInView, dpx);

    vec3 T = normalize(dpyperp * duvx.x + dpxperp * duvy.x);
    vec3 B = normalize(dpyperp * duvx.y + dpxperp * duvy.y);

    float lenT2 = dot(T, T);
    float lenB2 = dot(B, B);

    // TODO 分支太多，考虑优化

    if (lenT2 < 1e-8 && lenB2 < 1e-8)
    {
        vec3 up = abs(normalInView.y) < (1 - 1e-3) ? vec3(0, 1, 0) : vec3(1, 0, 0);
        T = normalize(cross(up, normalInView));
        B = normalize(cross(normalInView, T));
    }
    else
    {
        T = T - normalInView * dot(normalInView, T);
        lenT2 = dot(T, T);

        if (lenT2 < 1e-8)
        {
            vec3 up = abs(normalInView.y) < (1 - 1e-3) ? vec3(0, 1, 0) : vec3(1, 0, 0);
            T = normalize(cross(up, normalInView));
            B = normalize(cross(normalInView, T));
        }
        else
        {
            T = normalize(T);
            float signB = dot(B, cross(normalInView, T)) < 0.0 ? -1.0 : 1.0;
            B = normalize(cross(normalInView, T) * signB);
        }

    }

    vec3 normal = texture(NormalTexture, aNormalTexCoord).xyz * 2.0 - 1.0;
    normal = dot(normal, normal) < 1e-8 ? vec3(0, 0, 1) : normal;
    normal = normalize(T * normal.x + B * normal.y + normalInView * normal.z);


    vec3 lightPos = vec3(50, 100, 100);
    vec3 ambient = 0.2 * texColor.rgb;
    vec3 lightDir = normalize(lightPos - aPosInView.xyz);
    vec3 viewDir = vec3(0, 0, 1);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    vec3 diffuse = max(dot(lightDir, normal), 0) * texColor.rgb * 0.6;
    vec3 specular = pow(max(dot(normal, halfwayDir), 0), 8) * texColor.rgb * 0.15;

    FragColor = vec4(ambient + diffuse + specular, texColor.a);
}
