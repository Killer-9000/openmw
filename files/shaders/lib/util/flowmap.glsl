#ifndef LIB_UTIL_FLOWMAP
#define LIB_UTIL_FLOWMAP

uniform float flowMapStrength;
uniform float flowMapSpeed;
uniform float flowMapOffset;
uniform vec2 flowMapJump;

vec3 flowUVW(vec2 uv, vec2 flowVector, vec2 jump, float flowOffset, float time, float phaseOffset)
{
    float alpha = fract(time + phaseOffset);

    vec3 uvw = vec3(0.0);
    uvw.xy = uv - flowVector * (alpha + flowOffset);
    uvw.xy += phaseOffset;
    uvw.xy += (time - alpha) * jump;
    uvw.z = 1.0 - abs(1.0 - 2.0 * alpha);

    return uvw;
}

vec4 applyFlowMap(sampler2D tex, vec2 texUV, sampler2D flowMapTex, vec2 flowMapUV, float time)
{
    // Based on https://catlikecoding.com/unity/tutorials/flow/texture-distortion/
    // TODO: When using this on a normal map the blended normals are incorrect, does this need a unique function or is it 'good enough'?
    vec2 flowVector = texture2D(flowMapTex, flowMapUV).xy * 2.0 - 1.0;
    flowVector *= flowMapStrength;

    float noise = texture2D(flowMapTex, flowMapUV).z;
    time = time * flowMapSpeed + noise;

    vec3 uvwA = flowUVW(texUV, flowVector, flowMapJump, flowMapOffset, time, 0.0);
    vec3 uvwB = flowUVW(texUV, flowVector, flowMapJump, flowMapOffset, time, 0.5);

    vec4 texA = texture2D(tex, uvwA.xy) * uvwA.z;
    vec4 texB = texture2D(tex, uvwB.xy) * uvwB.z;

    return texA + texB;
}

#endif
