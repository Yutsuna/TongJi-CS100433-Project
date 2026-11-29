/**
 * @file Display.frag
 * @brief Display tonemapping shader for the post-processing pipeline.
 */

#version 460 core
#include "PostProcessCommon.glsl"

layout( binding = 0 ) uniform sampler2D AccumTexture;
layout( binding = 1 ) uniform sampler2D BloomTexture;

/**
 * @brief ACES Filmictone mapper approximation
 *
 * INFO: Preserves contrast andcolor fideliity while avoiding harsh clipping.
 */
vec3 AcesFilmic( vec3 InColor )
{
    const float CoeffA = 2.51;
    const float CoeffB = 0.03;
    const float CoeffC = 2.43;
    const float CoeffD = 0.59;
    const float CoeffE = 0.14;

    return clamp( ( InColor * ( CoeffA * InColor + CoeffB ) ) / ( InColor * ( CoeffC * InColor + CoeffD ) + CoeffE ), 0.0, 1.0 );
}

void main()
{
    /**
     * INFO: Get the full resolution, normalize fragment coords,
     *       then convert UV to Texel in the HDR buffer
     *       then inverse sample count for temporal averaging.
     */
    ivec2 TexSize    = textureSize( AccumTexture, 0 );
    vec2 Uv          = gl_FragCoord.xy / Values.yz;
    ivec2 Pixel      = MapUvToTexel( Uv, TexSize );
    float InvSamples = ComputeInvSampleCount( Values.x );

    /**
     * INFO: Fetch exposed HDR color from the accumulation buffer
     *       then apply bloom and tonemapping.
     */
    vec3 HdrCenter = FetchExposedHdr( AccumTexture, Pixel, InvSamples );
    vec3 Bloom     = texture( BloomTexture, Uv ).rgb * BloomIntensity;
    vec3 Mapped    = AcesFilmic( HdrCenter + Bloom );

    /**
     * INFO: Apply gamma correction for sRGB output.
     *       TODO: maybe i should use hardware sRGB conversion for fast pow()
     */
    OutColor    = vec4( pow( Mapped, vec3( InvGamma ) ), 1.0 );
}
