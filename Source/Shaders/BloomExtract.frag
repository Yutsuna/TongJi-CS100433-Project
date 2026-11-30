/**
 * @file BloomExtract.frag
 * @brief Extracts bloom contribution from an HDR color.
 */

#version 460 core
#include "PostProcessCommon.glsl"

layout( binding = 0 ) uniform sampler2D AccumTexture;

/** INFO: Minimum luminance threshold before a pixel contributes to bloom */
const float BloomThreshold = 1.35;

/**
 * @brief Extracts bloom contribution from an HDR color.
 *
 * NOTE: Uses a soft knee based on luminance to avoid harsh transitions.
 */
vec3 ExtractBloom( vec3 InHdrColor )
{
    /** Per-channel maximum luminance */
    float Luminance = max( InHdrColor.r, max( InHdrColor.g, InHdrColor.b ) );

    /** Smooth transition around the bloom threshold */
    float SoftKnee  = smoothstep( BloomThreshold * 0.65, BloomThreshold * 1.6, Luminance );

    /** Excess luminance above the threshold, scaled by soft knee */
    vec3 Excess     = max( vec3( 0.0 ), InHdrColor - vec3( BloomThreshold ) ) * SoftKnee;

    /** Clamp to prevent fireflies and numerical instability */
    return min( Excess, vec3( 9.0 ) );
}

void main()
{
    /** INFO: Full resolution of the HDR input texture */
    ivec2 FullSize   = textureSize( AccumTexture, 0 );

    /** INFO: Bloom is computed at 1/4 resolution */
    ivec2 BloomSize  = max( ivec2( 1 ), FullSize / 4 );

    /** INFO: Map current fragment to normalized UV in bloom space */
    vec2 Uv          = gl_FragCoord.xy / vec2( BloomSize );

    /** INFO: Convert UV to base texel coordinate in full-resolution space */
    ivec2 BasePixel  = MapUvToTexel( Uv, FullSize );

    /** INFO: Precompute inverse sample count from uniform values */
    float InvSamples = ComputeInvSampleCount( Values.x );

    /** INFO: Accumulated bloom color */
    vec3 Sum = vec3( 0.0 );

    /** INFO: Sample a 2x2 neighborhood with offset to reduce aliasing */
    for ( int Dy = 0; Dy <= 1; ++Dy )
    {

        for ( int Dx = 0; Dx <= 1; ++Dx )
        {
            /** Offset pattern: (-1,-1), (1,-1), (-1,1), (1,1) */
            ivec2 Pixel = ClampTexel(BasePixel + ivec2(Dx * 2 - 1, Dy * 2 - 1), FullSize);

            /** Fetch exposed HDR color and extract bloom contribution */
            Sum += ExtractBloom( FetchExposedHdr( AccumTexture, Pixel, InvSamples ) );
        }

    }

    /** INFO: Average the 4 samples and output final bloom color */
    OutColor = vec4( Sum * 0.25, 1.0 );
}
