/**
 * @file LaunchWindowModule.hpp
 * @brief Launch Engine window module
 */

#pragma once

#include <Engine/LaunchEngineConfig.hpp>
#include <Engine/LaunchEngineModule.hpp>

#include <Launch/LaunchError.hpp>

#include <Memory/SharedPtr.hpp>
#include <Memory/UniquePtr.hpp>

#include <RHI/RHIWindow.hpp>

namespace Lumina
{

namespace Launch
{

    /**
     * @class FLaunchWindowModule.
     * @brief Owns the main OS Window. Dies before the Application Module.
     */
    class FLaunchWindowModule final : public IEngineModule
    {
    public:

        explicit FLaunchWindowModule ( TSharedPtr<RHI::FRHIWindow> InWindow ) noexcept;
        ~FLaunchWindowModule () noexcept override = default;

    public:

        [[nodiscard]] FStringView GetName () const noexcept override;

    private:

        TSharedPtr<RHI::FRHIWindow> Window;
    };

    /** @brief Factory registered in GetEngineModules(). Headless yields a no-op module. */
    [[nodiscard]] TLaunchResult<TUniquePtr<IEngineModule>> MakeWindowMModule ( const FLaunchEngineConfig &InConfig ) noexcept;

} // namespace Launch

} // namespace Lumina
