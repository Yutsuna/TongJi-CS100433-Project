/**
 * @file ShaderPipelineLibrary.cpp
 * @brief Implements the thin Lumina registry over the engine shader program library.
 */

#include <LuminaError.hpp>

#include <Rendering/ShaderPipelineLibrary.hpp>

namespace
{

/**
 * @brief Declares the four Lumina programs; no loading, parsing or compiling happens here.
 */
Lumen::TVector<Lumen::FShaderProgramDesc> MakeLuminaShaderPrograms () noexcept
{
    const Lumen::TVector<Lumen::FString> Roots{
        "Source/Shaders",
        LUMINA_SHADER_INSTALL_DIR,
    };

    Lumen::TVector<Lumen::FShaderProgramDesc> Programs;
    Programs.push_back( {
        .Name               = "PathTrace",
        .VertexSourceFile   = "Fullscreen.vert",
        .PixelSourceFile    = "PathTrace.frag",
        .TargetFormat       = Lumen::ERenderFormat::RGBA32Float,
        .IncludeDirectories = Roots,
        .Defines            = {},
    } );
    Programs.push_back( {
        .Name               = "BloomExtract",
        .VertexSourceFile   = "Fullscreen.vert",
        .PixelSourceFile    = "BloomExtract.frag",
        .TargetFormat       = Lumen::ERenderFormat::RGBA16Float,
        .IncludeDirectories = Roots,
        .Defines            = {},
    } );
    Programs.push_back( {
        .Name               = "BloomBlur",
        .VertexSourceFile   = "Fullscreen.vert",
        .PixelSourceFile    = "BloomBlur.frag",
        .TargetFormat       = Lumen::ERenderFormat::RGBA16Float,
        .IncludeDirectories = Roots,
        .Defines            = {},
    } );
    Programs.push_back( {
        .Name               = "Display",
        .VertexSourceFile   = "Fullscreen.vert",
        .PixelSourceFile    = "Display.frag",
        .TargetFormat       = Lumen::ERenderFormat::RGBA8Unorm,
        .IncludeDirectories = Roots,
        .Defines            = {},
    } );
    return Programs;
}

/**
 * @brief Creates a clamp-to-edge sampler with the same filter on all axes.
 */
Lumen::TRenderExtensionExpected<Lumen::FRenderSamplerRef> CreateSampler ( Lumen::IRenderFeatureHost &InHost,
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

} // namespace

/**
 * Public
 */

Lumen::FRenderExtensionExpected Lumen::FShaderPipelineLibrary::Initialize ( IRenderFeatureHost &InHost ) noexcept
{
    LUMEN_TRY_EXPECT_ERROR( Library.Initialize( InHost, MakeLuminaShaderPrograms() ) );

    LUMEN_EXPECT( Nearest, CreateSampler( InHost, ERenderFilter::Nearest ) );
    LUMEN_EXPECT( Linear, CreateSampler( InHost, ERenderFilter::Linear ) );
    NearestSampler = Nearest;
    LinearSampler  = Linear;

    return ResolveNamedResources();
}

/**
 * Private
 */

Lumen::FRenderExtensionExpected Lumen::FShaderPipelineLibrary::ResolveNamedResources () noexcept
{
    LUMEN_OPTIONAL_AS( PathTrace, Library.FindPipeline( "PathTrace" ),
                       MakeRenderError( "Lumina shader program 'PathTrace' is unavailable." ) );
    LUMEN_OPTIONAL_AS( BloomExtract, Library.FindPipeline( "BloomExtract" ),
                       MakeRenderError( "Lumina shader program 'BloomExtract' is unavailable." ) );
    LUMEN_OPTIONAL_AS( BloomBlur, Library.FindPipeline( "BloomBlur" ),
                       MakeRenderError( "Lumina shader program 'BloomBlur' is unavailable." ) );

    LUMEN_OPTIONAL_AS( Display, Library.FindPipeline( "Display" ),
                       MakeRenderError( "Lumina shader program 'Display' is unavailable." ) );
    LUMEN_OPTIONAL_AS( OneTexture, Library.FindBindingLayout( "PathTrace" ),
                       MakeRenderError( "Lumina one-texture binding layout is unavailable." ) );
    LUMEN_OPTIONAL_AS( TwoTextures, Library.FindBindingLayout( "Display" ),
                       MakeRenderError( "Lumina two-texture binding layout is unavailable." ) );

    PathTracePipeline    = PathTrace;
    BloomExtractPipeline = BloomExtract;
    BloomBlurPipeline    = BloomBlur;
    DisplayPipeline      = Display;
    OneTextureLayout     = OneTexture;
    TwoTextureLayout     = TwoTextures;
    return {};
}
