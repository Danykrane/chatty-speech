#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <numeric>
#include <optional>
#include <print>
#include <ranges>
#include <span>
#include <string>
#include <vector>

#include "AudioFile.hpp"
#include "SessionFactory.hpp"
#include "SpeakerEncoder.hpp"
#include "SpeechRecognizer.hpp"
#include "SpeechSession.hpp"
#include "SpeechSynthesizer.hpp"

namespace {

using namespace chatty;
namespace fs = std::filesystem;

using Result = std::expected<void, std::string>;
using Arguments = std::span<char *const>;
using Seconds = std::chrono::duration<double>;

constexpr std::size_t BLOCK = IFrontEnd::BLOCK * BOARD_CHANNELS;

struct Command {
    std::string_view usage;
    std::size_t arguments;
    std::function<Result(Arguments)> run;
};

std::string csvField(const std::string_view text) {
    std::string result = "\"";
    for (const char symbol : text) {
        result += symbol == '"' ? "\"\"" : std::string(1, symbol);
    }
    return result + '"';
}

std::string joined(const std::vector<std::string> &items, const std::string_view separator) {
    std::string result;
    for (const std::string &item : items) {
        result += result.empty() ? item : std::format("{}{}", separator, item);
    }
    return result;
}

std::vector<fs::path> audioFiles(const fs::path &directory) {
    std::vector<fs::path> files;
    for (const auto &entry : fs::directory_iterator(directory)) {
        if (entry.path().extension() == ".wav") {
            files.push_back(entry.path());
        }
    }
    std::ranges::sort(files);
    return files;
}

//! An utterance and the moment it became known, seconds from the beginning of the recording.
struct Answer {
    Utterance utterance;
    double ready_s = 0.0;
};

/*!
 * @brief Plays a recording to a fresh session at the pace of real time.
 * @details Instead of sleeping the clock jumps to the moment the next block arrives; computation takes as long as it
 *          really takes, and if it is slower than the sound, the delay accumulates.
 */
std::expected<std::vector<Answer>, std::string> listen(const fs::path &recording, const fs::path &calibration,
                                                       const std::shared_ptr<IRecognizer> &recognizer,
                                                       const Source source) {
    const auto board = readAudio(recording, BOARD_CHANNELS, SAMPLE_RATE);
    if (!board) {
        return std::unexpected(board.error());
    }
    const auto session = createSession(calibration, recognizer, source);
    if (!session) {
        return std::unexpected(session.error());
    }

    std::vector<Answer> answers;
    double now = 0.0;
    for (std::size_t offset = 0; offset + BLOCK <= board->size(); offset += BLOCK) {
        const double arrival = static_cast<double>((offset + BLOCK) / BOARD_CHANNELS) / SAMPLE_RATE;
        const auto start = std::chrono::steady_clock::now();
        auto utterance = (*session)->process(std::span(*board).subspan(offset).first<BLOCK>());
        now = std::max(now, arrival) + Seconds(std::chrono::steady_clock::now() - start).count();
        if (utterance) {
            answers.push_back({.utterance = std::move(*utterance), .ready_s = now});
        }
    }
    return answers;
}

//! One line of predictions.csv: everything people said to the robot in a short recording.
struct Prediction {
    std::string text;
    std::vector<std::string> keywords;
    std::optional<double> keyword_s;
    std::optional<double> text_s;
    std::optional<double> end_s;

    explicit Prediction(const std::vector<Answer> &answers) {
        std::string draft;
        for (const auto &[utterance, ready_s] : answers) {
            if (!utterance.is_addressed) {
                continue;
            }
            if (!utterance.keywords.empty() && !keyword_s) {
                keyword_s = ready_s;
            }
            if (utterance.text != draft) {    // The last change of the text is when it was ready.
                draft = utterance.text;
                text_s = ready_s;
            }
            if (utterance.is_finished) {
                end_s = end_s.value_or(ready_s);    // The first decision counts, even if it was too early.
                text += (text.empty() ? "" : " ") + std::exchange(draft, {});
                keywords.insert(keywords.end(), utterance.keywords.begin(), utterance.keywords.end());
            }
        }
        if (!draft.empty()) {    // The recording ended before the turn did.
            text += (text.empty() ? "" : " ") + draft;
            keywords.append_range(findKeywords(draft));
        }
    }
};

Result calibrateRobot(const Arguments arguments) {
    constexpr int SWEEP_S = 14;    // Every recording starts with a sweep that is nothing like speech.
    const fs::path directory = arguments[0];
    std::vector<std::vector<float>> phrases;
    for (const std::string_view volume : {"60", "100", "80"}) {
        auto recording = readAudio(directory / std::format("rec_v{}.wav", volume), BOARD_CHANNELS, SAMPLE_RATE);
        if (!recording) {
            return std::unexpected(recording.error());
        }
        phrases.emplace_back(recording->begin() + SWEEP_S * SAMPLE_RATE * static_cast<int>(BOARD_CHANNELS),
                             recording->end());
    }
    return readAudio(directory / "silence.wav", BOARD_CHANNELS, SAMPLE_RATE).and_then([&](const auto &silence) {
        return calibrate(phrases, silence).save(arguments[1]);
    });
}

Result predict(const Arguments arguments, const Source source) {
    const auto recognizer = SpeechRecognizer::create(arguments[0]);
    if (!recognizer) {
        return std::unexpected(recognizer.error());
    }
    const auto seconds = [](const std::optional<double> &time) { return time ? std::format("{:.3f}", *time) : ""; };
    std::ofstream output(arguments[3]);
    std::println(output, "id,text,keywords,keyword_s,addressed,lang,eos_s,text_s");
    for (const fs::path &file : audioFiles(arguments[2])) {
        const auto answers = listen(file, arguments[1], *recognizer, source);
        if (!answers) {
            return std::unexpected(answers.error());
        }
        const Prediction prediction(*answers);
        std::println(output,
                     "{},{},{},{},{},{},{},{}",
                     file.stem().string(),
                     csvField(prediction.text),
                     joined(prediction.keywords, ";"),
                     seconds(prediction.keyword_s),
                     prediction.text.empty() ? "no" : "yes",
                     languageCode(detectLanguage(prediction.text)),
                     seconds(prediction.end_s),
                     seconds(prediction.text_s));
    }
    return {};
}

Result transcribe(const Arguments arguments) {
    const auto recognizer = SpeechRecognizer::create(arguments[0]);
    if (!recognizer) {
        return std::unexpected(recognizer.error());
    }
    return listen(arguments[2], arguments[1], *recognizer, Source::Processed).transform([&](const auto &answers) {
        std::ofstream output(arguments[3]);
        std::println(output, "start_s,end_s,text");
        for (const auto &[utterance, ready_s] : answers) {
            if (utterance.is_finished) {
                std::println(output, "{:.2f},{:.2f},{}", utterance.start_s, utterance.end_s, csvField(utterance.text));
            }
        }
    });
}

Result speak(const Arguments arguments) {
    auto synthesizer = SpeechSynthesizer::create(arguments[0]);
    if (!synthesizer) {
        return std::unexpected(synthesizer.error());
    }
    std::ifstream input(arguments[1]);
    std::string line;
    std::getline(input, line);    // header
    std::println("id,first_sound_s,synthesis_s,sound_s");
    while (std::getline(input, line)) {
        const auto fields = line | std::views::split('\t') | std::ranges::to<std::vector<std::string>>();
        if (fields.size() < 2) {
            return std::unexpected(std::format("[speak]: expected \"id<TAB>text\", got \"{}\"", line));
        }
        std::vector<float> samples;
        double first_sound_s = 0.0;
        const auto start = std::chrono::steady_clock::now();
        (*synthesizer)->speak(fields[1], detectLanguage(fields[1]), [&](const std::span<const float> piece) {
            if (samples.empty()) {
                first_sound_s = Seconds(std::chrono::steady_clock::now() - start).count();
            }
            samples.insert(samples.end(), piece.begin(), piece.end());
        });
        const double synthesis_s = Seconds(std::chrono::steady_clock::now() - start).count();
        const int rate = (*synthesizer)->sampleRate();
        std::println("{},{:.3f},{:.3f},{:.3f}",
                     fields[0],
                     first_sound_s,
                     synthesis_s,
                     static_cast<double>(samples.size()) / rate);
        if (auto written = writeAudio(fs::path(arguments[2]) / (fields[0] + ".wav"), samples, rate); !written) {
            return written;
        }
    }
    return {};
}

//! Runs only the front-end over a recording.
std::expected<std::vector<IFrontEnd::Output>, std::string> process(const fs::path &recording,
                                                                   const fs::path &calibration) {
    const auto board = readAudio(recording, BOARD_CHANNELS, SAMPLE_RATE);
    if (!board) {
        return std::unexpected(board.error());
    }
    return createFrontEnd(calibration).transform([&](const std::unique_ptr<IFrontEnd> &front_end) {
        std::vector<IFrontEnd::Output> outputs;
        for (std::size_t offset = 0; offset + BLOCK <= board->size(); offset += BLOCK) {
            outputs.push_back(front_end->process(std::span(*board).subspan(offset).first<BLOCK>()));
        }
        return outputs;
    });
}

std::vector<float> soundOf(const std::vector<IFrontEnd::Output> &outputs) {
    std::vector<float> samples;
    for (const auto &output : outputs) {
        samples.append_range(output.samples);
    }
    return samples;
}

Result clean(const Arguments arguments) {
    for (const fs::path &file : audioFiles(arguments[1])) {
        const auto written = process(file, arguments[0]).and_then([&](const auto &outputs) {
            return writeAudio(fs::path(arguments[2]) / file.filename(), soundOf(outputs), SAMPLE_RATE);
        });
        if (!written) {
            return written;
        }
    }
    return {};
}

//! Training data for the person detector: scenes of every recording as raw floats.
Result exportScenes(const Arguments arguments) {
    for (const fs::path &file : audioFiles(arguments[1])) {
        const auto outputs = process(file, arguments[0]);
        if (!outputs) {
            return std::unexpected(outputs.error());
        }
        std::ofstream scenes(fs::path(arguments[2]) / (file.stem().string() + ".scene"), std::ios::binary);
        for (const auto &output : *outputs) {
            scenes.write(reinterpret_cast<const char *>(&output.scene), sizeof(Scene));
        }
    }
    return {};
}

Result compareSpeakers(const Arguments arguments) {
    const auto encoder = SpeakerEncoder::create(arguments[0]);
    if (!encoder) {
        return std::unexpected(encoder.error());
    }
    std::map<std::string, std::vector<float>> voices;
    std::ifstream input(arguments[3]);
    std::ofstream output(arguments[4]);
    std::string line;
    std::getline(input, line);    // header
    std::println(output, "pair,score");
    while (std::getline(input, line)) {
        const auto fields = line | std::views::split(',') | std::ranges::to<std::vector<std::string>>();
        if (fields.size() < 3) {
            return std::unexpected(std::format("[speakers]: expected \"pair,enroll_id,test_id\", got \"{}\"", line));
        }
        for (const std::string &id : {fields[1], fields[2]}) {
            if (!voices.contains(id)) {
                const auto outputs = process(fs::path(arguments[2]) / (id + ".wav"), arguments[1]);
                if (!outputs) {
                    return std::unexpected(outputs.error());
                }
                voices[id] = (*encoder)->encode(soundOf(*outputs));
            }
        }
        const auto &enrolled = voices[fields[1]];
        const auto &tested = voices[fields[2]];
        std::println(output,
                     "{},{:.4f}",
                     fields[0],
                     std::inner_product(enrolled.begin(), enrolled.end(), tested.begin(), 0.0F));
    }
    return {};
}

const std::map<std::string_view, Command> COMMANDS {
        {"calibrate", {"<robot_dev> <calibration>", 2, calibrateRobot}},
        {"clean", {"<calibration> <mic directory> <output directory>", 3, clean}},
        {"predict",
         {"<models> <calibration> <mic directory> <predictions.csv>",
          4,
          [](const Arguments arguments) { return predict(arguments, Source::Processed); }}},
        {"predict-board",
         {"<models> <calibration> <mic directory> <predictions.csv>",
          4,
          [](const Arguments arguments) { return predict(arguments, Source::Board); }}},
        {"scenes", {"<calibration> <mic directory> <output directory>", 3, exportScenes}},
        {"speak", {"<models> <sentences.tsv> <output directory>", 3, speak}},
        {"speakers", {"<models> <calibration> <mic directory> <pairs.csv> <scores.csv>", 5, compareSpeakers}},
        {"transcribe", {"<models> <calibration> <recording> <session.csv>", 4, transcribe}},
};

}    // namespace

int main(const int argc, char *argv[]) {
    const Arguments arguments = std::span(argv, static_cast<std::size_t>(argc)).subspan(1);
    const auto command = arguments.empty() ? COMMANDS.end() : COMMANDS.find(arguments[0]);
    if (command == COMMANDS.end() || arguments.size() - 1 != command->second.arguments) {
        for (const auto &[name, description] : COMMANDS) {
            std::println(stderr, "chatty_cli {} {}", name, description.usage);
        }
        return EXIT_FAILURE;
    }
    const Result result = command->second.run(arguments.subspan(1));
    if (!result) {
        std::println(stderr, "{}", result.error());
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
