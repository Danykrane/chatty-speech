"""Makes the samples of this folder: synthetic voices in a synthetic room, nobody was recorded.

    python make_samples.py ../models ../build/release/application/cli/chatty_cli

The board has 6 channels: 0 - processed by the board, 1-4 - microphones, 5 - what the robot plays.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
import sherpa_onnx
import soundfile
from scipy.signal import fftconvolve, lfilter, resample_poly

RATE = 16000
ROBOT, GIRL, MAN = 6, 5, 2    # Voices of Supertonic 3
ROBOT_DB, PERSON_DB, NOISE_DB = -18, -32, -52
HERE = Path(__file__).parent

STORY = [
    "Слушай историю. Жил на орбите маленький робот, и каждое утро он считал звезды.",
    "Однажды одна звезда пропала, и робот отправился ее искать, захватив фонарик и бутерброд.",
    "По дороге он встретил комету, у которой замерз хвост, и поделился с ней теплым шарфом.",
]
LESSON = [
    "Let's talk about the ocean. It covers most of our planet, and we have seen only a small part of it.",
    "Some fish carry their own lamps, because the sun never reaches the bottom.",
]


class Voices:
    def __init__(self, models):
        path = Path(models) / "sherpa-onnx-supertonic-3-tts-int8-2026-05-11"
        model = sherpa_onnx.OfflineTtsSupertonicModelConfig(
            duration_predictor=str(path / "duration_predictor.int8.onnx"),
            text_encoder=str(path / "text_encoder.int8.onnx"),
            vector_estimator=str(path / "vector_estimator.int8.onnx"),
            vocoder=str(path / "vocoder.int8.onnx"),
            tts_json=str(path / "tts.json"),
            unicode_indexer=str(path / "unicode_indexer.bin"),
            voice_style=str(path / "voice.bin"),
        )
        self.tts = sherpa_onnx.OfflineTts(sherpa_onnx.OfflineTtsConfig(
            model=sherpa_onnx.OfflineTtsModelConfig(supertonic=model, num_threads=2)))

    def say(self, text, voice, level_db):
        config = sherpa_onnx.GenerationConfig()
        config.sid = voice
        config.extra = {"lang": "ru" if any("а" <= symbol <= "я" for symbol in text.lower()) else "en"}
        sound = self.tts.generate(text, config)
        samples = resample_poly(np.array(sound.samples), RATE // 100, sound.sample_rate // 100)
        return samples * 10 ** (level_db / 20) / np.sqrt(np.mean(samples ** 2))


class Room:
    """Every path is a direct sound and a random tail. The loudspeaker is close, so its tail is weaker."""

    def __init__(self):
        self.random = np.random.default_rng(1)
        self.speaker = [self.path(0.0035 + 0.0003 * mic, 0.5 - 0.05 * mic, 0.01) for mic in range(4)]

    def path(self, delay_s, gain, tail_level):
        time = np.arange(int(0.25 * RATE)) / RATE
        tail = self.random.normal(0, tail_level, len(time)) * np.exp(-time / 0.04) * (time > delay_s)
        return gain * (np.sinc((time - delay_s) * RATE) + tail)

    def person(self, azimuth_deg):
        angles = np.radians(azimuth_deg - np.array([45, 135, 225, 315]))
        return [self.path(0.004 - 0.032 * np.cos(angle) / 343, 1.0, 0.03) for angle in angles]

    def record(self, seconds, robot=(), people=()):
        """robot: (start, sound); people: (start, azimuth, sound)."""
        board = np.zeros((int(seconds * RATE), 6))
        rumble = lfilter([1], [1, -0.95], self.random.normal(size=(len(board), 4)), axis=0)    # Fans hum low
        board[:, 1:5] = rumble / rumble.std() * 10 ** (NOISE_DB / 20)
        for start, sound in robot:
            add(board[:, 5], start, sound)
        for mic in range(4):
            board[:, 1 + mic] += fftconvolve(board[:, 5], self.speaker[mic])[: len(board)]
        for start, azimuth, sound in people:
            for mic, path in enumerate(self.person(azimuth)):
                add(board[:, 1 + mic], start, fftconvolve(sound, path))
        board[:, 0] = board[:, 1:5].mean(1)
        return board


def add(track, start, sound):
    first = int(start * RATE)
    track[first: first + len(sound)] += sound[: len(track) - first]


def one_after_another(sounds, start=0.5, pause=0.3):
    result = []
    for sound in sounds:
        result.append((start, sound))
        start += len(sound) / RATE + pause
    return result, start


def main(models, chatty_cli):
    voices, room = Voices(models), Room()
    write = lambda name, sound: soundfile.write(HERE / name, sound, RATE, subtype="PCM_16")

    question = voices.say("Привет! Расскажи, почему небо голубое?", GIRL, PERSON_DB)
    write("question.wav", room.record(5.5, people=[(1.0, 10, question)]))

    story, end = one_after_another([voices.say(text, ROBOT, ROBOT_DB) for text in STORY])
    stop = voices.say("Стоп, хватит!", GIRL, PERSON_DB)
    game = voices.say("Давай лучше поиграем в города.", GIRL, PERSON_DB)
    write("interruption_ru.wav", room.record(end + 1, story, [(4.0, -5, stop), (10.0, -5, game)]))

    lesson, end = one_after_another([voices.say(text, ROBOT, ROBOT_DB) for text in LESSON])
    wait = voices.say("Stop, please. What is the deepest place?", MAN, PERSON_DB)
    write("interruption_en.wav", room.record(end + 1, lesson, [(5.0, 15, wait)]))

    with tempfile.TemporaryDirectory() as directory:    # The same files as a real robot gives for calibration
        speech, end = one_after_another([voices.say(text, ROBOT, ROBOT_DB) for text in LESSON + STORY], start=14.5)
        for volume, gain in (("60", 0.5), ("80", 1.0), ("100", 2.0)):
            record = room.record(end, [(start, gain * sound) for start, sound in speech])
            soundfile.write(f"{directory}/rec_v{volume}.wav", record, RATE, subtype="FLOAT")
        soundfile.write(f"{directory}/silence.wav", room.record(10), RATE, subtype="FLOAT")
        subprocess.run([chatty_cli, "calibrate", directory, HERE / "robot.calibration"], check=True)


if __name__ == "__main__":
    main(*sys.argv[1:])
