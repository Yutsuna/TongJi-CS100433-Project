/**
 * @file BloomBlur.frag
 * @brief Blurs the bloom texture to reduce aliasing.
 */

 #version 460 core
 #include "PostProcessCommon.glsl"

 layout( binding = 0 ) uniform sampler2D SourceTexture;

 /**
  * @brief 1D Gaussian weights for a 9-tap separable blur (center + 4 pairs).
  * INFO:  Weights are pre-normalized.
  */
 const float Weights[5] = float[5]( 0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216 );

 void main()
 {
     /**
      * INFO: Get texture size, normalize UV coordinates and blur the texture.
      */
     vec2 TexSize = vec2( textureSize( SourceTexture, 0 ) );
     vec2 Uv      = gl_FragCoord.xy / TexSize;
     vec2 StepUv  = Values.xy / TexSize;

     /** INFO: Accumulate center sample weighted by the first Gaussian coefficient. */
     vec3 Result = texture( SourceTexture, Uv ).rgb * Weights[0];

     /**
      * INFO: Sample symmetric pairs around the center to build the Gaussian blur.
      *
      * 1.45 is the standard deviation multiplier for the Gaussian blur.
      */
     for ( int Index = 1; Index < 5; ++Index )
     {
         vec2 Offset = StepUv * ( float( Index ) * 1.45 );
         Result += ( texture( SourceTexture, Uv + Offset ).rgb + texture( SourceTexture, Uv - Offset ).rgb ) * Weights[Index];
     }
     OutColor = vec4( Result, 1.0 );
 }
