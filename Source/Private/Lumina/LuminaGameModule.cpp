/**
 * @file LuminaGameModule.cpp
 * @brief Scene composition and input to engine translation.
 */

#include <Lumina/LuminaGameModule.hpp>

/**
 * Public
 */

Lumen::Runtime::TRuntimeResult<void> Lumen::Lumina::FLuminaGameModule::OnStartImpl () noexcept
{
    LUMEN_LOG_DISPLAY( Log, "Lumina ready." );
    return {};
}

/* */

LUMEN_REGISTER_GAME_BOOTSTRAP( Lumen::Lumina::FLuminaGameModule );
