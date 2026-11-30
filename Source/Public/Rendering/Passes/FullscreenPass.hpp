/**
 * @file FullscreenPass.hpp
 * @brief Generic fullscreen pass recorder for Lumina render graph passes.
 */

#pragma once

#include <Execution/RenderFrameBuilder.hpp>

#include <type_traits>

namespace Lumen
{

/**
 * @struct FFullscreenPass
 * @brief Records one fullscreen draw with inline constants into a compiled frame.
 */
struct FFullscreenPass final
{
    template <typename TConstants>
    [[nodiscard]] static FRenderExtensionExpected Record ( IRenderCompiledFrame &InFrame,
                                                           IRenderPassEncoder &InEncoder,
                                                           const UInt32 InOrdinal,
                                                           const FRenderPipelineRef &InPipeline,
                                                           const FRenderBindingSetRef &InBindingSet,
                                                           const FRenderTextureViewRef &InTargetView,
                                                           const FRenderExtent3D &InExtent,
                                                           const TConstants &InConstants ) noexcept
    {
        static_assert( std::is_trivially_copyable_v<TConstants> );
        return InFrame.RecordPass( InEncoder, InOrdinal, InPipeline, InBindingSet, InTargetView, InExtent,
                                   TSpan<const Byte>( reinterpret_cast<const Byte *>( &InConstants ), sizeof( TConstants ) ) );
    }
};

} // namespace Lumen
