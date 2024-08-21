#ifndef LIB_UTIL_FLOWMAP
#define LIB_UTIL_FLOWMAP

uniform float flowMapStrength;
uniform float flowMapSpeed;
uniform float flowMapOffset;

vec3 flowUVW(vec2 uv, vec2 flowVector, vec2 jump, float flowOffset, float time, float phaseOffset)
{
    float alpha = fract(time + phaseOffset);

    vec3 uvw;
    uvw.xy = uv - flowVector * (alpha + flowOffset);
    uvw.xy += phaseOffset;
    uvw.xy += (time - alpha) * jump;
    uvw.z = 1.0 - abs(1.0 - 2.0 * alpha);

    return uvw;
}

vec4 applyFlowMap(sampler2D tex, vec2 uv, sampler2D flowMapTex, float time)
{
    // Based on https://catlikecoding.com/unity/tutorials/flow/texture-distortion/
    // TODO: When using this on a normal map the blended normals are incorrect, does this need a unique function or is it 'good enough'?
    // TODO: add unique UV map for flowmap texture
    // TODO: hook these into NiStringExtraData
    vec2 jump = vec2(0.25, 0.24); // uv offset per phase, min -0.25, max 0.25, default 0.0
    float tiling = 0.5; // tiling of the flowmap texture itself, uv * tiling, probably not needed with proper UV map

    vec2 flowVector = texture2D(flowMapTex, uv * tiling).xy * 2.0 - 1.0;
    flowVector *= flowMapStrength;

    float noise = texture2D(flowMapTex, uv * tiling).a;
    time = time * flowMapSpeed + noise;

    vec3 uvwA = flowUVW(uv, flowVector, jump, flowMapOffset, time, 0.0);
    vec3 uvwB = flowUVW(uv, flowVector, jump, flowMapOffset, time, 0.5);

    vec4 texA = texture2D(tex, uvwA.xy) * uvwA.z;
    vec4 texB = texture2D(tex, uvwB.xy) * uvwB.z;

    vec4 final = texA + texB;
    return final;
}

#endif
