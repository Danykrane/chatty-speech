#ifndef CHATTY_PERSON_DETECTOR_HPP
#define CHATTY_PERSON_DETECTOR_HPP

#include <memory>

#include "Scene.hpp"

namespace chatty {

//! Log-odds: zero means "fifty-fifty", positive means "rather yes".
struct Attention {
    float person = 0.0F;       //!< A person close to the robot is speaking.
    float addressed = 0.0F;    //!< ... and speaking to the robot.
};

//! Watches the scene and tells whether somebody is speaking.
class IPersonDetector {
public:
    static constexpr std::size_t WINDOW = 512;    //!< One scene per 32 ms.

    virtual ~IPersonDetector() = default;

    [[nodiscard]] virtual Attention process(const Scene &scene) = 0;
};

/*!
 * @brief A small recurrent network over the scene: one linear layer, one GRU, one linear layer.
 * @details Trained on data/dev by training/train_person_detector.py, the weights are built into the library.
 */
class PersonDetector final : public IPersonDetector {
public:
    PersonDetector();
    ~PersonDetector() override;

    [[nodiscard]] Attention process(const Scene &scene) override;

private:
    class PrivateData;
    std::unique_ptr<PrivateData> private_data;
};

}    // namespace chatty

#endif    // CHATTY_PERSON_DETECTOR_HPP
