#version 430 core

#include "normal_uniform.h"
#include "normal_texture_input.h"
#include "normal_phong.h"

in vec4 aPosInView;
in vec4 aNormInView;
flat in vec4 aColor;
in vec3 aColorTexCoord;
in vec3 aNormalTexCoord;
out vec4 FragColor;

void main()
{
    vec4 texColor = texture(BaseColorTexture, aColorTexCoord) * aColor;

    vec3 N = aNormInView.xyz;
    float N2 = dot(N, N);
    N = mix(vec3(0.0, 0.0, 1.0), N * inversesqrt(max(N2, 1e-30)), step(1e-12, N2));

    vec3 dpx = dFdx(aPosInView.xyz);
    vec3 dpy = dFdy(aPosInView.xyz);
    vec2 duvx = dFdx(aNormalTexCoord.xy);
    vec2 duvy = dFdy(aNormalTexCoord.xy);
    vec3 dpyperp = cross(dpy, N);
    vec3 dpxperp = cross(N, dpx);

    vec3 Traw = dpyperp * duvx.x + dpxperp * duvy.x;
    vec3 Braw = dpyperp * duvx.y + dpxperp * duvy.y;

    float T2 = dot(Traw, Traw);
    vec3 T = Traw * inversesqrt(max(T2, 1e-30));

    vec3 Bperp = cross(N, T);
    float s = mix(-1.0, 1.0, step(0.0, dot(Braw, Bperp)));
    vec3 B = Bperp * s;

    vec3 texNormal = texture(NormalTexture, aNormalTexCoord).xyz * 2.0 - 1.0;
    float texNormal2 = dot(texNormal, texNormal);
    texNormal = mix(vec3(0.0, 0.0, 1.0), texNormal * inversesqrt(max(texNormal2, 1e-30)), step(1e-12, texNormal2));

    float Tvalid = step(1e-30, T2);
    vec3 normal = T * texNormal.x + B * texNormal.y + N * texNormal.z;
    float normal2 = dot(normal, normal);
    normal = mix(N, normal * inversesqrt(max(normal2, 1e-30)), Tvalid * step(1e-12, normal2));

    int pass = viewportRenderPass.z;
    if ((pass == 0 && texColor.a < 1.0) || (pass == 1 && texColor.a >= 1.0))
    {
        discard;
    }

    FragColor = phongLight(aPosInView.xyz, normal, texColor);
}
