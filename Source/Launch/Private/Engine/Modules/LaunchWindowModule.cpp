/**
 * @file LaunchWindowModule.cpp
 * @brief Window module for the Launch Engine.
 */

#include <Engine/Modules/LaunchWindowModule.hpp>
#include "Memory/SharedPtr.hpp"

/**
 * Public
 */

Lumina::Launch::FLaunchWindowModule::FLaunchWindowModule ( TSharedPtr<FGenericWindow> InWindow ) noexcept
    : Window( std::move( InWindow ) )
{
    /* */
}

Lumina::FStringView Lumina::Launch::FLaunchWindowModule::GetName () const noexcept
{
    return "Window";
}

/**
 * Factory
 */

Lumina::Launch::TLaunchResult<Lumina::TUniquePtr<Lumina::Launch::IEngineModule>>
Lumina::Launch::MakeWindowMModule ( const FLaunchEngineConfig &InConfig ) noexcept
{

    if ( InConfig.bHeadless )
    {
        return MakeUnique<FLaunchWindowModule>( nullptr );
    }

    return MakeUnique<FLaunchWindowModule>( nullptr );
}
