#ifndef CHATTY_SCENE_HPP
#define CHATTY_SCENE_HPP

#include <array>
#include <cstddef>

namespace chatty {

/*!
 * @brief Where the sound comes from right now, by frequency band.
 * @details signal against noise tells a person from the robot's own voice, signal against total tells a person in front
 *          of the robot from everybody around.
 */
struct Scene {
    static constexpr std::size_t BANDS = 20;
    using Bands = std::array<float, BANDS>;

    Bands signal {};    //!< Power in the beam.
    Bands noise {};     //!< Power the robot and the silent room alone would leave in the beam, by calibration.
    Bands total {};     //!< Power in an average microphone.
};

}    // namespace chatty

#endif    // CHATTY_SCENE_HPP
