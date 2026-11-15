#version 430 core

#include "normal_uniform.h"
#include "normal_phong.h"

in vec4 aPosInView;
in vec4 aNormInView;
flat in vec4 aColor;
out vec4 FragColor;

void main()
{
    FragColor = phongLight(aPosInView.xyz, aNormInView.xyz, aColor);
}
