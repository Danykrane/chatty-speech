"""Makes samples/voices: the voice of the robot in several languages.

    python make_voices.py ../models ../build/release/application/cli/chatty_cli

Russian and English come from chatty_cli, as the robot says them. The program does not speak the other languages yet:
they go straight to Supertonic 3 with the same voice.
"""
import subprocess
import sys

import sherpa_onnx
import soundfile

from make_samples import HERE, ROBOT, Voices

OTHER_LANGUAGES = {
    "de": "Hallo! Ich bin Chatty. Wollen wir heute zusammen ein Spiel spielen?",
    "fr": "Bonjour ! Je suis Chatty. Veux-tu écouter une histoire avant de dormir ?",
    "es": "¡Hola! Soy Chatty. Hoy vamos a aprender cinco palabras nuevas.",
    "it": "Ciao! Sono Chatty. Vuoi ascoltare una storia sulle stelle?",
    "pt": "Olá! Eu sou o Chatty. Vamos aprender uma música nova hoje?",
    "ja": "こんにちは。チャッティです。今日は何をして遊びましょうか。",
}


def main(models, cli):
    folder = HERE / "voices"
    subprocess.run([cli, "speak", models, folder / "robot.tsv", folder], check=True)
    tts = Voices(models).tts
    for language, text in OTHER_LANGUAGES.items():
        config = sherpa_onnx.GenerationConfig()
        config.sid = ROBOT
        config.extra = {"lang": language}
        sound = tts.generate(text, config)
        soundfile.write(folder / f"{language}_greeting.wav", sound.samples, sound.sample_rate, subtype="PCM_16")


if __name__ == "__main__":
    main(*sys.argv[1:])
