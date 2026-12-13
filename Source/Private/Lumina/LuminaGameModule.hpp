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

        class FLuminaGameModule final : public Runtime::FEngineModule
        {
        public:

            using FEngineModule::FEngineModule;

        protected:

            [[nodiscard]] Runtime::TRuntimeResult<void> OnStartImpl () noexcept override;

        };

    }
}
