/**
 * @file LuminaProps.hpp
 * @brief Declarative scene content of Lumina.
 */

#pragma once

#include <Services/RendererService.hpp>

#include <Maths/Vec.hpp>
#include <Renderer/Frame/RenderAssetTypes.hpp>

namespace Lumen
{

namespace Lumina
{

    /**
     * @struct FProp
     * @brief One scene prop: an engine primitive geometry, a physically based surface and a world position.
     */
    struct FProp final
    {
        FPrimitiveDesc Primitive;
        FSurfaceDesc Surface;
        Maths::FVec3f Position;
    };

    inline constexpr FProp Props[] = {
        /* Ground: rough diffuse. */
        {
            .Primitive = { .Shape = EPrimitiveShape::Plane, .Size = { 40.0F, 0.0F, 40.0F } },
            .Surface   = { .BaseColor = { 0.55F, 0.55F, 0.55F }, .Roughness = 0.9F },
            .Position  = { 0.0F, 0.0F, 0.0F },
        },
        /* Gold: smooth conductor. */
        {
            .Primitive = { .Shape = EPrimitiveShape::Sphere, .Size = { 1.0F, 1.0F, 1.0F } },
            .Surface   = { .BaseColor = { 1.0F, 0.78F, 0.34F }, .Metallic = 1.0F, .Roughness = 0.15F },
            .Position  = { -3.0F, 0.5F, 0.0F },
        },
        /* Glass: refraction and caustics. */
        {
            .Primitive = { .Shape = EPrimitiveShape::Sphere, .Size = { 1.0F, 1.0F, 1.0F } },
            .Surface   = { .BaseColor = { 1.0F, 1.0F, 1.0F }, .Roughness = 0.0F, .Transmission = 1.0F, .IOR = 1.5F },
            .Position  = { -1.8F, 0.5F, 0.0F },
        },
        /* Red plastic: diffuse base, clearcoat reflection. */
        {
            .Primitive = { .Shape = EPrimitiveShape::Sphere, .Size = { 1.0F, 1.0F, 1.0F } },
            .Surface   = { .BaseColor = { 0.8F, 0.05F, 0.05F }, .Roughness = 0.35F, .Clearcoat = 1.0F },
            .Position  = { -0.6F, 0.5F, 0.0F },
        },
        /* Copper: rough conductor. */
        {
            .Primitive = { .Shape = EPrimitiveShape::Cylinder, .Size = { 1.0F, 1.0F, 1.0F } },
            .Surface   = { .BaseColor = { 0.95F, 0.64F, 0.54F }, .Metallic = 1.0F, .Roughness = 0.35F },
            .Position  = { 0.6F, 0.5F, 0.0F },
        },
        /* Mirror: perfect specular. */
        {
            .Primitive = { .Shape = EPrimitiveShape::Box, .Size = { 1.0F, 1.0F, 1.0F } },
            .Surface   = { .BaseColor = { 0.95F, 0.95F, 0.95F }, .Metallic = 1.0F, .Roughness = 0.0F },
            .Position  = { 1.8F, 0.5F, 0.0F },
        },
        /* Emitter: sampled as an area light by the integrator. */
        {
            .Primitive = { .Shape = EPrimitiveShape::Sphere, .Size = { 0.5F, 0.5F, 0.5F } },
            .Surface   = { .BaseColor = { 1.0F, 1.0F, 1.0F }, .Emission = { 1.0F, 0.55F, 0.2F }, .EmissionStrength = 12.0F },
            .Position  = { 3.0F, 0.25F, 0.0F },
        },
    };

} // namespace Lumina

} // namespace Lumen
