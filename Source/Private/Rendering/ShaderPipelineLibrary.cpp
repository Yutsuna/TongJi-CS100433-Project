/**
 * @file ShaderPipelineLibrary.cpp
 * @brief Implements Lumina shader loading and pipeline compilation.
 */

#include <Rendering/CameraAccumulationState.hpp>
#include <Rendering/ShaderPipelineLibrary.hpp>

#include <Filesystem/File.hpp>
#include <LuminaError.hpp>
#include <String/StringUtils.hpp>
#include <Templates/Optional.hpp>

namespace
{

/** @brief Maximum nesting accepted for shader `#include` directives. */
constexpr Lumen::UInt32 MaxShaderIncludeDepth = 16U;

/**
 * @brief Reads one shader file from the example's shader directory, without expanding its includes.
 * @param InFilename Shader file name.
 * @return Shader source text or a Lumina render failure.
 */
Lumen::TExpected<Lumen::FString, Lumen::FRenderExtensionError> LoadShaderFile ( const Lumen::FStringView InFilename ) noexcept
{
    constexpr const Lumen::AnsiChar *Roots[] = {
        "Source/Shaders",          "../Source/Shaders", "../../Source/Shaders", "../../../Source/Shaders",
#if defined( LUMINA_SHADER_INSTALL_DIR )
        LUMINA_SHADER_INSTALL_DIR,
#endif
    };
    const Lumen::FString Filename( InFilename );
    for ( const Lumen::AnsiChar *const Root : Roots )
    {
        const Lumen::Filesystem::FPath Path = Lumen::Filesystem::FPath( Root ) / Filename;
        if ( Lumen::Filesystem::FFile::Exists( Path ) )
        {
            auto Source = Lumen::Filesystem::FFile::ReadAllText( Path );
            if ( not Source )
            {
                return Lumen::MakeUnexpected( Lumen::MakeRenderError( "Unable to read a Lumina shader source file." ) );
            }
            return std::move( *Source );
        }
    }

    Lumen::FString Message{ "Lumina shader source file was not found: " };
    Message.append( InFilename.data(), InFilename.size() );
    return Lumen::MakeUnexpected( Lumen::MakeRenderError( Message ) );
}

/**
 * @brief Extracts the quoted filename of a GLSL `#include` directive.
 * @param InLine One source line, without its trailing newline.
 * @return Included filename when the line is a well-formed directive.
 */
Lumen::TOptional<Lumen::FStringView> ParseShaderInclude ( Lumen::FStringView InLine ) noexcept
{
    while ( not InLine.empty() and Lumen::IsSpace( InLine.front() ) )
    {
        InLine.remove_prefix( 1U );
    }
    if ( InLine.empty() or InLine.front() != '#' )
    {
        return {};
    }
    InLine.remove_prefix( 1U );
    while ( not InLine.empty() and Lumen::IsSpace( InLine.front() ) )
    {
        InLine.remove_prefix( 1U );
    }

    constexpr Lumen::FStringView Keyword{ "include" };
    if ( not InLine.starts_with( Keyword ) )
    {
        return {};
    }
    InLine.remove_prefix( Keyword.size() );
    while ( not InLine.empty() and Lumen::IsSpace( InLine.front() ) )
    {
        InLine.remove_prefix( 1U );
    }
    if ( InLine.empty() or InLine.front() != '"' )
    {
        return {};
    }
    InLine.remove_prefix( 1U );

    const Lumen::USize Quote = InLine.find( '"' );
    if ( Quote == Lumen::FStringView::npos or not Lumen::IsSpace( InLine.substr( Quote + 1U ) ) )
    {
        return {};
    }
    return Lumen::TOptional<Lumen::FStringView>{ InLine.substr( 0U, Quote ) };
}

/**
 * @brief Loads one shader source and inlines its `#include` directives.
 * @param InFilename Shader file name.
 * @param InDepth Current include nesting, used to reject cyclic includes.
 * @return Expanded shader source text or a Lumina render failure.
 */
// NOLINTNEXTLINE(misc-no-recursion): nesting is bounded by MaxShaderIncludeDepth.
Lumen::TExpected<Lumen::FString, Lumen::FRenderExtensionError> LoadShader ( const Lumen::FStringView InFilename,
                                                                            const Lumen::UInt32 InDepth = 0U ) noexcept
{
    if ( InDepth > MaxShaderIncludeDepth )
    {
        return Lumen::MakeUnexpected( Lumen::MakeRenderError( "Lumina shader includes are nested too deeply." ) );
    }

    LUMEN_EXPECT( Source, LoadShaderFile( InFilename ) );

    Lumen::FString Expanded;
    Expanded.reserve( Source.size() );
    Lumen::USize Offset = 0U;
    while ( Offset < Source.size() )
    {
        const Lumen::USize Newline = Source.find( '\n', Offset );
        const Lumen::USize End     = ( Newline == Lumen::FString::npos ) ? Source.size() : Newline;
        const Lumen::FStringView Line( Source.data() + Offset, End - Offset );

        if ( const Lumen::TOptional<Lumen::FStringView> Include = ParseShaderInclude( Line ) )
        {
            LUMEN_EXPECT( IncludedSource, LoadShader( *Include, InDepth + 1U ) );
            Expanded.append( IncludedSource.data(), IncludedSource.size() );
            if ( not IncludedSource.empty() and IncludedSource.back() != '\n' )
            {
                Expanded.push_back( '\n' );
            }
        }
        else
        {
            Expanded.append( Line.data(), Line.size() );
            Expanded.push_back( '\n' );
        }
        Offset = ( Newline == Lumen::FString::npos ) ? Source.size() : Newline + 1U;
    }
    return Expanded;
}

/**
 * @brief Creates a clamp-to-edge sampler with the same filter on all axes.
 * @param InHost Neutral resource factory.
 * @param InFilter Filter applied to minification, magnification and mipmapping.
 */
inline Lumen::TRenderExtensionExpected<Lumen::FRenderSamplerRef> CreateSampler ( Lumen::IRenderFeatureHost &InHost,
                                                                                 const Lumen::ERenderFilter InFilter ) noexcept
{
    Lumen::FRenderSamplerDesc Desc;
    Desc.MinFilter = InFilter;
    Desc.MagFilter = InFilter;
    Desc.MipFilter = InFilter;
    Desc.AddressU  = Lumen::ERenderAddressMode::ClampToEdge;
    Desc.AddressV  = Lumen::ERenderAddressMode::ClampToEdge;
    Desc.AddressW  = Lumen::ERenderAddressMode::ClampToEdge;
    return InHost.CreateSampler( Desc );
}

/**
 * @brief Creates a binding layout with one combined texture sampler per slot.
 * @param InHost Neutral resource factory.
 * @param InSlotCount Number of slots, numbered from zero.
 */
inline Lumen::TRenderExtensionExpected<Lumen::FRenderBindingLayoutRef>
CreateTextureLayout ( Lumen::IRenderFeatureHost &InHost, const Lumen::UInt32 InSlotCount ) noexcept
{
    Lumen::FRenderBindingLayoutDesc Desc;
    for ( Lumen::UInt32 Slot = 0U; Slot < InSlotCount; ++Slot )
    {
        Desc.Entries.push_back( { .Slot   = Slot,
                                  .Type   = Lumen::ERenderBindingType::CombinedTextureSampler,
                                  .Stages = Lumen::ERenderShaderStage::Pixel } );
    }
    return InHost.CreateBindingLayout( Desc );
}

} // namespace

/**
 * Public
 */

Lumen::TExpected<Lumen::FRenderPipelineRef, Lumen::FRenderExtensionError>
Lumen::FShaderPipelineLibrary::CreatePipeline ( IRenderFeatureHost &InHost,
                                                const FString &InFragmentSource,
                                                const USize InInlineConstantBytes,
                                                FRenderBindingLayoutRef InBindingLayout,
                                                const ERenderFormat InTargetFormat ) noexcept
{
    FRenderShaderDesc PixelDesc;
    PixelDesc.Stage      = ERenderShaderStage::Pixel;
    PixelDesc.Format     = ERenderShaderFormat::Source;
    PixelDesc.EntryPoint = "main";
    PixelDesc.Bytecode = TSpan<const Byte>( reinterpret_cast<const Byte *>( InFragmentSource.data() ), InFragmentSource.size() );
    PixelDesc.InlineConstantBytes = InInlineConstantBytes;
    LUMEN_EXPECT( PixelShader, InHost.CreateShader( PixelDesc ) );

    FRenderPipelineLayoutDesc LayoutDesc;
    LayoutDesc.BindingLayouts.push_back( std::move( InBindingLayout ) );
    LayoutDesc.InlineConstants.push_back(
        { .Offset = 0U, .Size = static_cast<UInt32>( InInlineConstantBytes ), .Stages = ERenderShaderStage::AllGraphics } );
    LUMEN_EXPECT( Layout, InHost.CreatePipelineLayout( LayoutDesc ) );

    FRenderGraphicsPipelineDesc PipelineDesc;
    PipelineDesc.VertexShader = VertexShader;
    PipelineDesc.PixelShader  = PixelShader;
    PipelineDesc.Layout       = Layout;
    PipelineDesc.Topology     = ERenderPrimitiveTopology::TriangleList;
    PipelineDesc.ColorFormats.push_back( InTargetFormat );
    return InHost.CreateGraphicsPipeline( PipelineDesc );
}

/**
 * Private — phases
 */

Lumen::FRenderExtensionExpected Lumen::FShaderPipelineLibrary::LoadSources () noexcept
{
    struct FSourceSlot
    {
        const AnsiChar *Filename;
        FString FShaderPipelineLibrary::*Target;
    };

    constexpr FSourceSlot Slots[] = {
        { .Filename = "Fullscreen.vert", .Target = &FShaderPipelineLibrary::VertexSource },
        { .Filename = "PathTrace.frag", .Target = &FShaderPipelineLibrary::PathTraceSource },
        { .Filename = "BloomExtract.frag", .Target = &FShaderPipelineLibrary::BloomExtractSource },
        { .Filename = "BloomBlur.frag", .Target = &FShaderPipelineLibrary::BloomBlurSource },
        { .Filename = "Display.frag", .Target = &FShaderPipelineLibrary::DisplaySource },
    };

    for ( const FSourceSlot &Slot : Slots )
    {
        LUMEN_EXPECT( Source, LoadShader( Slot.Filename ) );
        ( this->*Slot.Target ) = std::move( Source );
    }
    return {};
}

Lumen::FRenderExtensionExpected Lumen::FShaderPipelineLibrary::CreateVertexShader ( IRenderFeatureHost &InHost ) noexcept
{
    FRenderShaderDesc VertexDesc;
    VertexDesc.Stage      = ERenderShaderStage::Vertex;
    VertexDesc.Format     = ERenderShaderFormat::Source;
    VertexDesc.EntryPoint = "main";
    VertexDesc.Bytecode   = TSpan<const Byte>( reinterpret_cast<const Byte *>( VertexSource.data() ), VertexSource.size() );
    LUMEN_EXPECT( CreatedVertexShader, InHost.CreateShader( VertexDesc ) );
    VertexShader = CreatedVertexShader;
    return {};
}

Lumen::FRenderExtensionExpected Lumen::FShaderPipelineLibrary::CreateSamplers ( IRenderFeatureHost &InHost ) noexcept
{
    LUMEN_EXPECT( Nearest, CreateSampler( InHost, ERenderFilter::Nearest ) );
    LUMEN_EXPECT( Linear, CreateSampler( InHost, ERenderFilter::Linear ) );
    NearestSampler = Nearest;
    LinearSampler  = Linear;
    return {};
}

Lumen::FRenderExtensionExpected Lumen::FShaderPipelineLibrary::CreateBindingLayouts ( IRenderFeatureHost &InHost ) noexcept
{
    LUMEN_EXPECT( One, CreateTextureLayout( InHost, 1U ) );
    LUMEN_EXPECT( Two, CreateTextureLayout( InHost, 2U ) );
    OneTextureLayout = One;
    TwoTextureLayout = Two;
    return {};
}

Lumen::FRenderExtensionExpected Lumen::FShaderPipelineLibrary::CreatePipelines ( IRenderFeatureHost &InHost ) noexcept
{
    LUMEN_EXPECT( PathTrace, CreatePipeline( InHost, PathTraceSource, sizeof( FPathTraceConstants ), OneTextureLayout,
                                             ERenderFormat::RGBA32Float ) );
    LUMEN_EXPECT( BloomExtract, CreatePipeline( InHost, BloomExtractSource, sizeof( FPostProcessConstants ), OneTextureLayout,
                                                ERenderFormat::RGBA16Float ) );
    LUMEN_EXPECT( BloomBlur, CreatePipeline( InHost, BloomBlurSource, sizeof( FPostProcessConstants ), OneTextureLayout,
                                             ERenderFormat::RGBA16Float ) );
    LUMEN_EXPECT( Display, CreatePipeline( InHost, DisplaySource, sizeof( FPostProcessConstants ), TwoTextureLayout,
                                           ERenderFormat::RGBA8Unorm ) );
    PathTracePipeline    = PathTrace;
    BloomExtractPipeline = BloomExtract;
    BloomBlurPipeline    = BloomBlur;
    DisplayPipeline      = Display;
    return {};
}

Lumen::FRenderExtensionExpected Lumen::FShaderPipelineLibrary::Initialize ( IRenderFeatureHost &InHost ) noexcept
{
    LUMEN_TRY_EXPECT_ERROR( LoadSources() );
    LUMEN_TRY_EXPECT_ERROR( CreateVertexShader( InHost ) );
    LUMEN_TRY_EXPECT_ERROR( CreateSamplers( InHost ) );
    LUMEN_TRY_EXPECT_ERROR( CreateBindingLayouts( InHost ) );
    LUMEN_TRY_EXPECT_ERROR( CreatePipelines( InHost ) );
    return {};
}
