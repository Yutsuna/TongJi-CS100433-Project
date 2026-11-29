/**
 * @file PostProcessCommon.glsl
 * @brief Post process common shader
 */

layout( std140, binding = 0 ) uniform UniformBlock0
{
    vec4 Values;
};

out vec4 OutColor;

/** INFO: Used for HDR tone scaling */
const float Exposure = 1.15;

/** INFO: Inverse gamma factor for sRGB output */
const float InvGamma = 1.0 / 2.2;

/** INFO: Bloom intensity blended into the final color output */
const float BloomIntensity = 0.42;

/**
 * @brief Compute the inverse sample count.
 *
 * INFO: clamped to avoid division by zero
 */
float ComputeInvSampleCount( float InSampleCount )
{
    return 1.0 / float( max( uint( InSampleCount ), 1u ) );
}


/**
 * @brief Clamps pixel coordinates to valid texel bounds
 */
ivec2 ClampTexel( ivec2 InPixel, ivec2 InSize )
{
    return clamp( InPixel, ivec2( 0 ), InSize - ivec2( 1 ) );
}

/**
 * @brief Converts normalized UV coordinates to clamped texel coordinates
 */
ivec2 MapUvToTexel( vec2 InUv, ivec2 InSize )
{
    return ClampTexel( ivec2( InUv * vec2( InSize ) ), InSize );
}

/**
 * @brief Fetches an HDR texel, applies sample weighting and exposure
 */
vec3 FetchExposedHdr( sampler2D InTexture, ivec2 InPixel, float InInvSamples )
{
    return texelFetch( InTexture, InPixel, 0 ).rgb * InInvSamples * Exposure;
}
