void mainImage(out vec4 fragColor, in vec2 fragCoord)
{
    float z, d, i;
    for(fragColor *= i; i++ < 20.0;)
    {
        vec3 p = z * normalize(vec3(fragCoord + fragCoord, 0.0) - iResolution.xyx) + 0.1;
        p = vec3(atan(p.y / 0.2, p.x) * 3.0, p.z / 3.0, length(p.xy) - 5.0 - z * 0.2);
        for(d = 0.0; d++ < 7.0;)
            p += sin(p.yzx * d + iTime + 0.3 * i) / d;
        z += d = length(vec4(0.4 * cos(p) - 0.4, p.z));
        fragColor += (1.0 + cos(p.x + i * 0.4 + z + vec4(3,1,2,0))) / d;
    }
    fragColor = tanh(fragColor * fragColor / 400.0);
}