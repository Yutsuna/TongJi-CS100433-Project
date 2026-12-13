/**
 * @file LuminaActions.hpp
 * @brief Default input bindings for the Lumina example.
 */

#pragma once

#include <Services/InputService.hpp>

namespace Lumen
{

namespace Topics
{

    namespace Lumina
    {

        namespace Action
        {

            inline constexpr EKeys::Type TimeBackKeys[]    = { EKeys::Left };
            inline constexpr EKeys::Type TimeForwardKeys[] = { EKeys::Right };
            inline constexpr EKeys::Type MoreCloudsKeys[]  = { EKeys::Up };
            inline constexpr EKeys::Type FewerCloudsKeys[] = { EKeys::Down };
            inline constexpr EKeys::Type ResetKeys[]       = { EKeys::R };

            inline constexpr FInputAxis2DAction Atmosphere{
                .Name  = "Lumina.Atmosphere",
                .Left  = TimeBackKeys,
                .Right = TimeForwardKeys,
                .Up    = MoreCloudsKeys,
                .Down  = FewerCloudsKeys,
            };

            inline constexpr FInputButtonAction Reset{
                .Name = "Lumina.Reset",
                .Keys = ResetKeys,
            };

        } // namespace Action

    } // namespace Lumina

} // namespace Topics

} // namespace Lumen
