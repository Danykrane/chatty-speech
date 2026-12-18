#!/bin/sh
# Downloads the models into ./models. Run from the root of the repository.
set -eu

RELEASES=https://github.com/k2-fsa/sherpa-onnx/releases/download
mkdir -p models
cd models

curl -fL "$RELEASES/asr-models/sherpa-onnx-nemo-transducer-punct-giga-am-v4-ru-en-2026-11-28.tar.bz2" | tar xj
curl -fL "$RELEASES/tts-models/sherpa-onnx-supertonic-3-tts-int8-2026-05-11.tar.bz2" | tar xj
curl -fLO "$RELEASES/speaker-recongition-models/3dspeaker_speech_campplus_sv_zh_en_16k-common_advanced.onnx"

shasum -a 256 -c ../scripts/models.sha256
