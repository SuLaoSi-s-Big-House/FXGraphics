#version 430 core

#include "normal_uniform.h"
#include "normal_texture_input.h"
#include "normal_phong.h"

in vec4 aPosInView;
in vec4 aNormInView;
flat in vec4 aColor;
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

    FragColor = phongLight(aPosInView.xyz, aNormInView.xyz, texColor);
}
