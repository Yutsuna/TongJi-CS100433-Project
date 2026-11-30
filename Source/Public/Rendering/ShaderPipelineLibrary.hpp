/**
 * @file ShaderPipelineLibrary.hpp
 * @brief Thin Lumina registry over the engine's declarative shader program library.
 */

#pragma once

#include <Execution/RenderFeature.hpp>
#include <ShaderCompiler/ShaderProgramLibrary.hpp>

namespace Lumen
{

/**
 * @class FShaderPipelineLibrary
 * @brief Maps Lumina's named pipelines to engine-compiled shader programs.
 * @details Shader loading, preprocessing, reflection and pipeline assembly are owned by
 *          the engine's ShaderCompiler / ShaderProgramLibrary modules; this class only
 *          declares which programs the path tracer uses and caches their neutral refs.
 */
class FShaderPipelineLibrary final
{
public:

    /** @brief Compiles the declarative program set and creates its renderer resources. */
    [[nodiscard]] FRenderExtensionExpected Initialize ( IRenderFeatureHost &InHost ) noexcept;

    [[nodiscard]] const FRenderSamplerRef &GetNearestSampler () const noexcept
    {
        return NearestSampler;
    }

    [[nodiscard]] const FRenderSamplerRef &GetLinearSampler () const noexcept
    {
        return LinearSampler;
    }

    [[nodiscard]] const FRenderBindingLayoutRef &GetOneTextureLayout () const noexcept
    {
        return OneTextureLayout;
    }

    [[nodiscard]] const FRenderBindingLayoutRef &GetTwoTextureLayout () const noexcept
    {
        return TwoTextureLayout;
    }

    [[nodiscard]] const FRenderPipelineRef &GetPathTracePipeline () const noexcept
    {
        return PathTracePipeline;
    }

    [[nodiscard]] const FRenderPipelineRef &GetBloomExtractPipeline () const noexcept
    {
        return BloomExtractPipeline;
    }

    [[nodiscard]] const FRenderPipelineRef &GetBloomBlurPipeline () const noexcept
    {
        return BloomBlurPipeline;
    }

    [[nodiscard]] const FRenderPipelineRef &GetDisplayPipeline () const noexcept
    {
        return DisplayPipeline;
    }

private:

    [[nodiscard]] FRenderExtensionExpected ResolveNamedResources () noexcept;

    FShaderProgramLibrary Library;
    FRenderSamplerRef NearestSampler;
    FRenderSamplerRef LinearSampler;
    FRenderBindingLayoutRef OneTextureLayout;
    FRenderBindingLayoutRef TwoTextureLayout;
    FRenderPipelineRef PathTracePipeline;
    FRenderPipelineRef BloomExtractPipeline;
    FRenderPipelineRef BloomBlurPipeline;
    FRenderPipelineRef DisplayPipeline;
};

} // namespace Lumen
