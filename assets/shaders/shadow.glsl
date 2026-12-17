// shadow.glsl - include AFTER common.glsl.
// Omnidirectional shadows from the barrel fire (light index 0): a cube map that stores, for every
// direction, the distance from the light to the nearest surface (see shadow.frag).

uniform samplerCube uShadowMap;
uniform int   uShadowOn;
uniform float uShadowFar;

const vec3 kShadowTaps[20] = vec3[20](
    vec3( 1,  1,  1), vec3( 1, -1,  1), vec3(-1, -1,  1), vec3(-1,  1,  1),
    vec3( 1,  1, -1), vec3( 1, -1, -1), vec3(-1, -1, -1), vec3(-1,  1, -1),
    vec3( 1,  1,  0), vec3( 1, -1,  0), vec3(-1, -1,  0), vec3(-1,  1,  0),
    vec3( 1,  0,  1), vec3(-1,  0,  1), vec3( 1,  0, -1), vec3(-1,  0, -1),
    vec3( 0,  1,  1), vec3( 0, -1,  1), vec3( 0, -1, -1), vec3( 0,  1, -1));

// 1 = fully lit, 0 = fully in shadow. Percentage-closer filtering gives soft edges that widen with distance
// (a fire is a big light source, so its shadows are soft).
float pointShadow(vec3 worldPos, vec3 geoNormal, int taps)
{
    if (uShadowOn == 0) return 1.0;

    vec3  toLight = uLightPos[0] - worldPos;
    float dist = length(toLight);
    vec3  L = toLight / max(dist, 1e-4);
    float ndl = clamp(dot(geoNormal, L), 0.0, 1.0);

    // normal offset + slope-scaled bias fight shadow acne
    vec3  p = worldPos + geoNormal * (0.02 + 0.03 * (1.0 - ndl));
    vec3  fragToLight = p - uLightPos[0];
    float current = length(fragToLight);
    if (current >= uShadowFar) return 1.0;

    float bias = 0.02 + 0.07 * (1.0 - ndl) + 0.003 * current;
    float radius = 0.01 + 0.02 * current;

    float lit = 0.0;
    for (int i = 0; i < taps; ++i)
    {
        float closest = textureLod(uShadowMap, fragToLight + kShadowTaps[i] * radius, 0.0).r * uShadowFar;
        lit += (current - bias > closest) ? 0.0 : 1.0;
    }
    return lit / float(taps);
}
