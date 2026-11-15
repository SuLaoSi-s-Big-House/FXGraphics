#version 430 core

#include "normal_input.h"
#include "normal_uniform.h"
#include "normal_profile.h"

out vec3 aTexCoord;
flat out vec4 aColor;

void main()
{
    mat4 model = EntityProfile[aRank.y].model;
    float depth = EntityProfile[aRank.y].custom1.x;
    vec2 pos = 2.0 * (model * vec4(aPos, 1.0)).xy / viewportRenderPass.xy;
    gl_Position = vec4(pos.x - 1.0, 1.0 - pos.y, depth, 1.0);

    aTexCoord = aUv;

    aColor = EntityProfile[aRank.y].color;
}
