// phong光照计算，应当在view坐标系
vec4 phongLight(vec3 posInView, vec3 normInView, vec4 color)
{
    const vec3 lightPos = vec3(50.0, 100.0, 100.0);
    const vec3 viewDir = vec3(0.0, 0.0, 1.0);
    const float ambientPower = 0.2;
    const float diffusePower = 0.6;
    const float specularPower = 0.15;
    const float shininess = 8.0;

    vec3 normal = normalize(normInView);
    vec3 lightDir = normalize(lightPos - posInView);
    vec3 halfwayDir = normalize(lightDir + viewDir);

    vec3 ambient = ambientPower * color.rgb;
    vec3 diffuse = max(dot(lightDir, normal), 0.0) * color.rgb * diffusePower;
    vec3 specular = pow(max(dot(normal, halfwayDir), 0.0), shininess) * color.rgb * specularPower;

    return vec4(ambient + diffuse + specular, color.a);
}
