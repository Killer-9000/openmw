#ifndef LIB_UTIL_FLOWMAP
#define LIB_UTIL_FLOWMAP

uniform float osg_SimulationTime;

uniform float flowMapStrength;
uniform float flowMapSpeed;
uniform float flowMapOffset;

vec3 flowUVW(in vec2 uv, in vec2 flowVector, in vec2 jump, in float flowOffset, in float time, in bool flowB)
{
    float phaseOffset = flowB ? 0.5 : 0.0;
    float alpha = fract(time + phaseOffset);

    vec3 uvw;
    uvw.xy = uv - flowVector * (alpha + flowOffset);
    uvw.xy += phaseOffset;
    uvw.xy += (time - alpha) * jump;
    uvw.z = 1.0 - abs(1.0 - 2.0 * alpha);

    return uvw;
}

vec4 applyFlowMap(in sampler2D tex, in vec2 uv, in sampler2D flowMapTex)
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
    float time = osg_SimulationTime * flowMapSpeed + noise;

    vec3 uvwA = flowUVW(uv, flowVector, jump, flowMapOffset, time, false);
    vec3 uvwB = flowUVW(uv, flowVector, jump, flowMapOffset, time, true);

    vec4 texA = texture2D(tex, uvwA.xy) * uvwA.z;
    vec4 texB = texture2D(tex, uvwB.xy) * uvwB.z;

    vec4 final = texA + texB;
    return final;
}

#endif
