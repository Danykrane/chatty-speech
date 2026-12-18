#include "PersonDetector.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <span>

#include "PersonDetectorWeights.hpp"

namespace chatty {

namespace {

constexpr std::size_t INPUTS = 3 * Scene::BANDS;
constexpr std::size_t HIDDEN = 48;
constexpr std::size_t OUTPUTS = 2;

template <std::size_t ROWS, std::size_t COLUMNS>
struct Layer {
    std::array<std::array<float, COLUMNS>, ROWS> weights;
    std::array<float, ROWS> bias;

    [[nodiscard]] std::array<float, ROWS> apply(const std::array<float, COLUMNS> &input) const {
        std::array<float, ROWS> output = bias;
        for (std::size_t row = 0; row < ROWS; ++row) {
            for (std::size_t column = 0; column < COLUMNS; ++column) {
                output[row] += weights[row][column] * input[column];
            }
        }
        return output;
    }
};

//! Layout of the weights file, written by the training script. A GRU layer holds the reset, update and new gates.
struct Network {
    Layer<HIDDEN, INPUTS> input;
    Layer<3 * HIDDEN, HIDDEN> gru_input;
    Layer<3 * HIDDEN, HIDDEN> gru_state;
    Layer<OUTPUTS, HIDDEN> output;
};

static_assert(sizeof(Network) == PERSON_DETECTOR_WEIGHTS.size(), "retrain or fix the layout");

float sigmoid(const float value) {
    return 1.0F / (1.0F + std::exp(-value));
}

float level(const float power) {
    return std::log10(std::max(power, 1e-8F));
}

//! The same normalisation as in the training script.
std::array<float, INPUTS> features(const Scene &scene) {
    std::array<float, INPUTS> result;
    for (std::size_t band = 0; band < Scene::BANDS; ++band) {
        const float signal = level(scene.signal[band]);
        result[band] = signal + 3.0F;
        result[Scene::BANDS + band] = signal - level(scene.noise[band]);
        result[2 * Scene::BANDS + band] = 2.0F * (signal - level(scene.total[band]));
    }
    return result;
}

}    // namespace

class PersonDetector::PrivateData {
public:
    Network network;
    std::array<float, HIDDEN> state {};
};

PersonDetector::PersonDetector() : private_data(std::make_unique<PrivateData>()) {
    std::memcpy(&private_data->network, PERSON_DETECTOR_WEIGHTS.data(), sizeof(Network));
}

PersonDetector::~PersonDetector() = default;

Attention PersonDetector::process(const Scene &scene) {
    const Network &network = private_data->network;
    auto &state = private_data->state;

    auto input = network.input.apply(features(scene));
    std::ranges::transform(input, input.begin(), [](const float value) { return std::tanh(value); });
    const auto from_input = network.gru_input.apply(input);
    const auto from_state = network.gru_state.apply(state);
    for (std::size_t i = 0; i < HIDDEN; ++i) {
        const float reset = sigmoid(from_input[i] + from_state[i]);
        const float update = sigmoid(from_input[HIDDEN + i] + from_state[HIDDEN + i]);
        const float fresh = std::tanh(from_input[2 * HIDDEN + i] + reset * from_state[2 * HIDDEN + i]);
        state[i] = (1.0F - update) * fresh + update * state[i];
    }
    const auto [person, addressed] = network.output.apply(state);
    return {.person = person, .addressed = addressed};
}

}    // namespace chatty
