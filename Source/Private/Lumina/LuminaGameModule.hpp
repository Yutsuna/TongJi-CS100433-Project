/**
 * @file LuminaGameModule.hpp
 * @brief Scene composition and input to engine translation.
 */

#pragma once

#include <Game/Game.hpp>

namespace Lumen
{

namespace Lumina
{

    /**
     * @class FLuminaGameModule
     * @brief Scene composition and input to engine translation.
     */
    class FLuminaGameModule final : public Runtime::FEngineModule
    {
    public:

        using FEngineModule::FEngineModule;

    protected:

        [[nodiscard]] Runtime::TRuntimeResult<void> OnStartImpl () noexcept override;

    private:

        void OnAtmosphereInput ( const FInputAxis2D &InAxis ) noexcept;
        void OnResetInput () noexcept;
        void OnModuleAttached ( const FEngineModuleRef &InModule ) noexcept;
        void OnModuleAttachFailed ( const FEngineModuleFailure &InFailure ) noexcept;
        void OpenRenderSession () noexcept;

    private:

        FWorldOwner World;
        FOrbitHandle Orbit;
        FEnvironmentHandle Environment;
        FRenderSession Session;
    };

} // namespace Lumina

} // namespace Lumen
