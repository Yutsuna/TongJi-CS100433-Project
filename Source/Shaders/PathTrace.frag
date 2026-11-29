#version 460 core

layout( binding = 0 ) uniform sampler2D AccumTexture;

/**
 * @layout std140
 * @brief Global uniform block containing camera, resolution, and frame data.
 *
 * INFO: Layout uses std140 for predictable memory alignment.
 */
layout( std140, binding = 0 ) uniform UniformBlock0
{
    vec4 ResolutionFrame;
    vec4 CameraPosition;
    vec4 CameraForward;
    vec4 CameraRight;
    vec4 CameraUp;
    vec4 CameraParams;
};

out vec4 OutColor;

/**
 * Constants
 */

/** INFO: Mathematical constants */
const float TwoPi            = 6.28318530718;
const float InvPi            = 0.31830988618;

/** INFO: Ray tracing limits and stability thresholds */
const float RayEpsilon       = 0.001;  /**< Offset to avoid self-intersection */
const float FarDistance      = 1e6;    /**< Maximum ray travel distance */
const float MaxPlaneDistance = 2000.0; /**< Ground plane culling distance */

/** INFO: Path tracing limits */
const int MaxBounces         = 8; /**< Maximum ray bounces per sample */
const int RrStartBounce      = 3; /**< Bounce index where Russian Roulette starts */

/**
 * Material System
 */

const int MaterialDiffuse  = 0; /**< Lambertian diffuse surface */
const int MaterialMetal    = 1; /**< Rough metallic reflection */
const int MaterialEmissive = 2; /**< Light-emitting surface */

/**
 * Scene Definition
 */

/** INFO: Point light properties */
const vec3 LightPosition = vec3( 2.25, 2.75, 0.85 );
const float LightRadius  = 0.52;
const vec3 LightEmission = vec3( 38.0, 30.0, 21.0 ); /**< Warm light color */

/**
 * Random Number Generation
 */

const uint PcgMultiplier = 747796405u;
const uint PcgIncrement  = 2891336453u;

/**
 * @struct Material
 * @brief Material properties for path tracing
 */
struct Material
{
    vec3 Albedo;     /**< Base color */
    vec3 Emission;   /**< Self-illumination */
    float Roughness; /**< Surface roughness ( 0 = mirror, 1 = diffuse-like ) */
    int Type;        /**< Material type identifier */
};

/**
 * @struct Sphere
 * @brief Sphere primitive for path tracing
 */
struct Sphere
{
    vec3 Center;
    float Radius;
    Material Surface;
};

/**
 * @struct HitRecord
 * @brief Ray hit information
 */
struct HitRecord
{
    float Distance;  /**< Distance along the ray */
    vec3 Position;   /**< World-space hit point */
    vec3 Normal;     /**< Surface normal at hit point */
    Material Surface;/**< Material at hit point */
};

/**
 * Scene Geometry
 */

const int OccluderSphereCount = 4; /**< Spheres that can cast shadows */
const int TotalSphereCount    = 5; /**< Total spheres in the scene */

/** INFO: Pre-defined scene objects */
const Sphere SceneSpheres[TotalSphereCount] = Sphere[TotalSphereCount](
    Sphere( vec3(  0.0,  1.0,   0.0  ), 1.0,         Material( vec3( 0.92, 0.94, 0.97 ), vec3( 0.0 ),     0.015, MaterialMetal ) ),
    Sphere( vec3( -2.1,  0.76,  0.42 ), 0.76,        Material( vec3( 0.82, 0.27, 0.20 ), vec3( 0.0 ),     1.0,   MaterialDiffuse ) ),
    Sphere( vec3(  2.0,  0.66, -0.35 ), 0.66,        Material( vec3( 0.94, 0.72, 0.34 ), vec3( 0.0 ),     0.14,  MaterialMetal ) ),
    Sphere( vec3( -0.95, 0.46, -1.6  ), 0.46,        Material( vec3( 0.22, 0.44, 0.76 ), vec3( 0.0 ),     1.0,   MaterialDiffuse ) ),
    Sphere( LightPosition,            LightRadius, Material( vec3( 0.0 ),              LightEmission, 0.0,   MaterialEmissive ) )
 );

/**
 * Utility Functions
 */

/**
 * @brief PCG hash function.
 *
 * @param InOutState Current RNG state.
 * @return 32-bit unsigned integer hash.
 */
uint PcgHash( inout uint InOutState )
{
    uint Previous = InOutState * PcgMultiplier + PcgIncrement;
    uint Word     = ( ( Previous >> ( ( Previous >> 28u ) + 4u ) ) ^ Previous ) * 277803737u;
    InOutState    = Previous;
    return ( Word >> 22u ) ^ Word;
}

/**
 * @brief Initializes the RNG state based on pixel coordinate and frame index.
 *
 * @param InPixel Screen-space pixel coordinate.
 * @param InFrame Current frame number.
 *
 * @return Initialized RNG state.
 */
uint InitRng( uvec2 InPixel, uint InFrame )
{
    uint State = InPixel.x + InPixel.y * 8192u;
    PcgHash( State );
    State ^= InFrame * PcgMultiplier + PcgIncrement;
    return PcgHash( State );
}

/**
 * @brief Generates a random float in [0, 1 ).
 *
 * @param InOutState RNG state.
 * @return Uniform random value.
 */
float Rand01( inout uint InOutState )
{
    return float( PcgHash( InOutState ) ) / 4294967296.0;
}

/**
 * Sampling & Coordinate Frames
 */

/**
 * @brief Builds an orthonormal basis from a normal vector.
 *
 * @param InNormal Input normal ( IMP: must be normalized ).
 * @param OutTangent Output tangent vector.
 * @param OutBitangent Output bitangent vector.
 */
void BuildOnb( vec3 InNormal, out vec3 OutTangent, out vec3 OutBitangent )
{
    if ( InNormal.z < -0.999999 )
    {
        OutTangent   = vec3( 0.0, -1.0, 0.0 );
        OutBitangent = vec3( -1.0, 0.0, 0.0 );
    }
    else
    {
        float FactorA = 1.0 / ( 1.0 + InNormal.z );
        float FactorB = -InNormal.x * InNormal.y * FactorA;
        OutTangent    = vec3( 1.0 - InNormal.x * InNormal.x * FactorA, FactorB, -InNormal.x );
        OutBitangent  = vec3( FactorB, 1.0 - InNormal.y * InNormal.y * FactorA, -InNormal.y );
    }
}

/**
 * @brief Aligns a direction within a cone around an axis.
 *
 * @param InAxis Cone axis ( normalized ).
 * @param InCosTheta Cosine of the cone angle.
 * @param InPhi Azimuthal angle.
 *
 * @return Normalized direction within the cone.
 */
vec3 AlignConeDirection( vec3 InAxis, float InCosTheta, float InPhi )
{
    vec3 Tangent;
    vec3 Bitangent;
    BuildOnb( InAxis, Tangent, Bitangent );
    float SinTheta = sqrt( max( 0.0, 1.0 - InCosTheta * InCosTheta ) );
    return normalize( Tangent * ( cos( InPhi ) * SinTheta ) + Bitangent * ( sin( InPhi ) * SinTheta ) + InAxis * InCosTheta );
}

/**
 * @brief Samples a direction from a cosine-weighted hemisphere.
 *
 * @param InNormal Surface normal.
 * @param InOutRng Random number generator state.
 *
 * @return Sampled direction ( world-space ).
 */
vec3 SampleCosineHemisphere( vec3 InNormal, inout uint InOutRng )
{
    float Phi      = TwoPi * Rand01( InOutRng );
    float CosTheta = sqrt( Rand01( InOutRng ) );
    return AlignConeDirection( InNormal, CosTheta, Phi );
}

/**
 * @brief Generates a uniform random point inside a unit sphere.
 *
 * @param InOutRng Random number generator state.
 * @return Random point on the unit sphere surface.
 */
vec3 SampleUnitSphere( inout uint InOutRng )
{
    float Z      = 1.0 - 2.0 * Rand01( InOutRng );
    float Radius = sqrt( max( 0.0, 1.0 - Z * Z ) );
    float Phi    = TwoPi * Rand01( InOutRng );
    return vec3( Radius * cos( Phi ), Radius * sin( Phi ), Z );
}

/**
 * Ray Intersection
 */

/**
 * @brief Intersects a ray with a sphere.
 * @return Distance to intersection, or -1.0 if none.
 */
float IntersectSphere( vec3 InOrigin, vec3 InDirection, vec3 InCenter, float InRadius )
{
    vec3 Oc            = InOrigin - InCenter;
    float HalfB        = dot( Oc, InDirection );
    float CoeffC       = dot( Oc, Oc ) - InRadius * InRadius;
    float Discriminant = HalfB * HalfB - CoeffC;

    if ( Discriminant < 0.0 )
    {
        return -1.0;
    }

    float Root  = sqrt( Discriminant );
    float NearT = -HalfB - Root;
    if ( NearT > RayEpsilon )
    {
        return NearT;
    }

    float FarT = -HalfB + Root;
    if ( FarT > RayEpsilon )
    {
        return FarT;
    }
    return -1.0;
}

/**
 * @brief Intersects a ray with the ground plane ( y = 0 ).
 * @return Distance to intersection, or -1.0 if none.
 */
float IntersectGroundPlane( vec3 InOrigin, vec3 InDirection )
{
    if ( abs( InDirection.y ) < 1e-5 )
    {
        return -1.0;
    }
    float Distance = -InOrigin.y / InDirection.y;
    return ( Distance > RayEpsilon && Distance < MaxPlaneDistance ) ? Distance : -1.0;
}

/**
 * Materials & Scene Evaluation
 */

/**
 * @brief Evaluates the ground material
 *
 * @param InPosition World-space hit position.
 * @return Material properties at the given point.
 */
Material EvalGroundMaterial( vec3 InPosition )
{
    float Checker = mod( floor( InPosition.x ) + floor( InPosition.z ), 2.0 );
    float Fade    = exp( -0.015 * length( InPosition.xz ) );
    vec3 ColorA   = vec3( 0.46, 0.48, 0.52 );
    vec3 ColorB   = vec3( 0.62, 0.63, 0.66 );
    vec3 Albedo   = mix( vec3( 0.52, 0.53, 0.56 ), mix( ColorA, ColorB, Checker ), Fade );

    return Material( Albedo, vec3( 0.0 ), 1.0, MaterialDiffuse );
}

/**
 * @brief Traces a ray through the scene and returns the closest hit.
 *
 * @param InOrigin Ray origin.
 * @param InDirection Ray direction ( normalized ).
 * @param OutHit Output hit record.
 *
 * @return True if an intersection was found.
 */
bool TraceScene( vec3 InOrigin, vec3 InDirection, out HitRecord OutHit )
{
    OutHit.Distance = FarDistance;
    bool bHit       = false;

    float GroundDistance = IntersectGroundPlane( InOrigin, InDirection );
    if ( GroundDistance > 0.0 && GroundDistance < OutHit.Distance )
    {
        bHit            = true;
        OutHit.Distance = GroundDistance;
        OutHit.Position = InOrigin + InDirection * GroundDistance;
        OutHit.Normal   = vec3( 0.0, 1.0, 0.0 );
        OutHit.Surface  = EvalGroundMaterial( OutHit.Position );
    }

    for ( int Index = 0; Index < TotalSphereCount; ++Index )
    {
        float Distance = IntersectSphere( InOrigin, InDirection, SceneSpheres[Index].Center, SceneSpheres[Index].Radius );
        if ( Distance > 0.0 && Distance < OutHit.Distance )
        {
            bHit            = true;
            OutHit.Distance = Distance;
            OutHit.Position = InOrigin + InDirection * Distance;
            OutHit.Normal   = normalize( OutHit.Position - SceneSpheres[Index].Center );
            OutHit.Surface  = SceneSpheres[Index].Surface;
        }
    }
    return bHit;
}

/**
 * @brief Checks for occlusion by non-emissive geometry only.
 *
 * @param InOrigin Ray origin.
 * @param InDirection Ray direction.
 * @param InMaxDistance Maximum test distance.
 *
 * @return True if occluded.
 */
bool IsOccludedBefore( vec3 InOrigin, vec3 InDirection, float InMaxDistance )
{
    float GroundDistance = IntersectGroundPlane( InOrigin, InDirection );
    if ( GroundDistance > 0.0 && GroundDistance < InMaxDistance )
    {
        return true;
    }

    for ( int Index = 0; Index < OccluderSphereCount; ++Index )
    {
        float Distance = IntersectSphere( InOrigin, InDirection, SceneSpheres[Index].Center, SceneSpheres[Index].Radius );
        if ( Distance > 0.0 && Distance < InMaxDistance ) return true;
    }
    return false;
}

/**
 * Lighting & Environment
 */

/**
 * @brief Evaluates the sky color based on ray direction.
 *
 * @param InDirection World-space ray direction.
 * @return Sky radiance.
 */
vec3 EvalSky( vec3 InDirection )
{
    vec3 Horizon = vec3( 0.54, 0.67, 0.85 );
    vec3 Zenith  = vec3( 0.11, 0.24, 0.54 );
    vec3 Nadir   = vec3( 0.08, 0.09, 0.12 );

    if ( InDirection.y >= 0.0 )
    {
        float Height = pow( clamp( InDirection.y, 0.0, 1.0 ), 0.55 );
        return mix( Horizon, Zenith, Height ) * 0.38;
    }

    return mix( Horizon * 0.34, Nadir, clamp( -InDirection.y * 4.0, 0.0, 1.0 ) );
}

/**
 * @brief Evaluates volumetric light glow around the main light.
 *
 * @param InOrigin Ray origin.
 * @param InDirection Ray direction.
 * @param InMaxDistance Maximum distance to evaluate.

 * @return Airglow radiance contribution.
 */
vec3 EvalLightAirglow( vec3 InOrigin, vec3 InDirection, float InMaxDistance )
{
    vec3 ToCenter    = LightPosition - InOrigin;
    float Projection = dot( ToCenter, InDirection );
    if ( Projection <= 0.0 || Projection >= InMaxDistance )
    {
        return vec3( 0.0 );
    }

    vec3 Closest           = InOrigin + InDirection * Projection;
    float DistanceToCenter = length( Closest - LightPosition );
    float EdgeDistance     = max( 0.0, DistanceToCenter - LightRadius );
    float TightGlow        = exp( -EdgeDistance * 5.2 ) * 0.65;
    float WideGlow         = exp( -EdgeDistance * 1.25 ) * 0.15;

    return vec3( 1.0, 0.80, 0.52 ) * ( TightGlow + WideGlow );
}

/**
 * Camera & Ray Generation
 */

/**
 * @brief Generates a camera ray with jitter for anti-aliasing.
 *
 * @param InOutRng Random number generator state.
 * @return Normalized ray direction in world space.
 */
vec3 GenerateCameraRay( inout uint InOutRng )
{
    vec2 Jitter       = vec2( Rand01( InOutRng ), Rand01( InOutRng ) );
    vec2 Uv           = ( floor( gl_FragCoord.xy ) + Jitter ) / ResolutionFrame.xy;
    vec2 Ndc          = Uv * 2.0 - 1.0;
    float AspectRatio = ResolutionFrame.x / ResolutionFrame.y;
    float TanHalfFov  = CameraParams.x;

    return normalize(
        CameraForward.xyz +
        CameraRight.xyz * ( Ndc.x * AspectRatio * TanHalfFov ) +
        CameraUp.xyz * ( Ndc.y * TanHalfFov )
     );
}

/**
 * Direct Lighting & Shading
 */

/**
 * @brief Evaluates direct lighting from the spherical area light.
 *
 * @param InHit Surface hit record.
 * @param InOutRng Random number generator state.
 * @return Outgoing radiance from direct lighting.
 */
vec3 EvaluateDirectLight( HitRecord InHit, inout uint InOutRng )
{
    vec3 ToLight          = LightPosition - InHit.Position;
    float DistanceSquared = dot( ToLight, ToLight );
    float Distance        = sqrt( DistanceSquared );
    if ( Distance <= LightRadius + RayEpsilon )
    {
        return vec3( 0.0 );
    }

    vec3 LightAxis            = ToLight / Distance;
    float SinThetaMaxSquared  = clamp( ( LightRadius * LightRadius ) / DistanceSquared, 0.0, 1.0 );
    float CosThetaMax         = sqrt( max( 0.0, 1.0 - SinThetaMaxSquared ) );
    float CosAlpha            = 1.0 - Rand01( InOutRng ) * ( 1.0 - CosThetaMax );
    float Phi                 = TwoPi * Rand01( InOutRng );

    vec3 LightDirection = AlignConeDirection( LightAxis, CosAlpha, Phi );
    float NdotL         = dot( InHit.Normal, LightDirection );
    if ( NdotL <= 0.0 )
    {
        return vec3( 0.0 );
    }

    vec3 ShadowOrigin   = InHit.Position + InHit.Normal * RayEpsilon;
    float LightDistance = IntersectSphere( ShadowOrigin, LightDirection, LightPosition, LightRadius );
    if ( LightDistance <= 0.0 || IsOccludedBefore( ShadowOrigin, LightDirection, LightDistance - RayEpsilon ) )
    {
        return vec3( 0.0 );
    }

    float SolidAngle = TwoPi * ( 1.0 - CosThetaMax );
    vec3 Brdf        = InHit.Surface.Albedo * InvPi;
    return LightEmission * Brdf * NdotL * SolidAngle;
}

/**
 * @brief Evaluates emissive contribution with view-dependent falloff.
 *
 * @param InDirection Incoming ray direction.
 * @param InHit Hit record of the emissive surface.
 * @param InThroughput Current path throughput.
 * @param InBounce Current bounce index.
 *
 * @return Emissive radiance contribution.
 */
vec3 EvaluateEmissiveContribution( vec3 InDirection, HitRecord InHit, vec3 InThroughput, int InBounce )
{
    float NdotV          = clamp( dot( -InDirection, InHit.Normal ), 0.0, 1.0 );
    vec3 RimTint         = vec3( 7.5, 4.2, 1.8 );
    vec3 CoreEmission    = InHit.Surface.Emission * 1.25;
    vec3 VisibleEmission = mix( RimTint, CoreEmission, pow( NdotV, 0.42 ) );
    vec3 Contribution    = InThroughput * VisibleEmission;

    if ( InBounce >= 2 )
    {
        Contribution = min( Contribution, vec3( 7.5 ) );
    }
    return Contribution;
}

/**
 * Main Entry Point
 */

void main(  )
{
    uvec2 PixelCoord = uvec2( gl_FragCoord.xy );
    uint Frame       = uint( ResolutionFrame.z );
    uint Rng         = InitRng( PixelCoord, Frame );

    vec3 RayOrigin        = CameraPosition.xyz;
    vec3 RayDirection     = GenerateCameraRay( Rng );
    vec3 Radiance         = vec3( 0.0 );
    vec3 Throughput       = vec3( 1.0 );
    bool bLastWasSpecular = true;

    for ( int Bounce = 0; Bounce < MaxBounces; ++Bounce )
    {
        HitRecord Hit;
        bool bDidHit          = TraceScene( RayOrigin, RayDirection, Hit );
        float SegmentDistance = bDidHit ? Hit.Distance : FarDistance;

        /** INFO: Add volumetric light glow for specular bounces */
        if ( bLastWasSpecular && Bounce <= 1 )
        {
            Radiance += Throughput * EvalLightAirglow( RayOrigin, RayDirection, SegmentDistance );
        }

        if ( ! bDidHit )
        {
            Radiance += Throughput * EvalSky( RayDirection );
            break;
        }

        if ( Hit.Surface.Type == MaterialEmissive )
        {
            if ( bLastWasSpecular )
            {
                Radiance += EvaluateEmissiveContribution( RayDirection, Hit, Throughput, Bounce );
            }
            break;
        }

        /** INFO: Diffuse surface: sample direct light + indirect bounce */
        if ( Hit.Surface.Type == MaterialDiffuse )
        {
            Radiance        += Throughput * EvaluateDirectLight( Hit, Rng );
            RayDirection     = SampleCosineHemisphere( Hit.Normal, Rng );
            bLastWasSpecular = false;
        }

        /** INFO: Metallic surface: rough reflection */
        else if ( Hit.Surface.Type == MaterialMetal )
        {
            vec3 Reflection       = reflect( RayDirection, Hit.Normal );
            vec3 ScatterDirection = normalize( Reflection + Hit.Surface.Roughness * SampleUnitSphere( Rng ) );
            RayDirection          = ( dot( ScatterDirection, Hit.Normal ) > 0.0 ) ? ScatterDirection : Reflection;
            bLastWasSpecular      = true;
        }

        /** INFO: Prepare next bounce (offset origin to avoid self-intersection) */
        RayOrigin   = Hit.Position + Hit.Normal * RayEpsilon;
        Throughput *= Hit.Surface.Albedo;

        /** INFO: Russian Roulette: probabilistically terminate low-energy paths */
        if ( Bounce >= RrStartBounce )
        {
            float SurvivalProbability = clamp( max( Throughput.r, max( Throughput.g, Throughput.b ) ), 0.05, 0.95 );
            if ( Rand01( Rng ) > SurvivalProbability )
            {
                break;
            }
            Throughput /= SurvivalProbability;
        }
    }

    /** INFO: Clamp and sanitize final radiance */
    if ( any( isnan( Radiance ) ) || any( isinf( Radiance ) ) )
    {
        Radiance = vec3( 0.0 );
    }
    Radiance = min( Radiance, vec3( 32.0 ) );

    /** INFO: Temporal accumulation ( progressive rendering ) */
    ivec2 Pixel      = ivec2( gl_FragCoord.xy );
    vec3 PreviousSum = ( Frame == 0u ) ? vec3( 0.0 ) : texelFetch( AccumTexture, Pixel, 0 ).rgb;
    OutColor         = vec4( PreviousSum + Radiance, 1.0 );
}
