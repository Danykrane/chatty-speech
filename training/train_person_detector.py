"""Trains the person detector (application/libs/solver/src/PersonDetector.cpp) on data/dev.

    chatty_cli scenes robot.calibration dataset/data/dev/mic scenes
    python train_person_detector.py dataset/data/dev/labels.csv scenes ../application/libs/solver/resource/person_detector.bin

Prints the window error of a 5-fold cross-validation with folds split by speaker, then trains on everything.
"""
import csv
import sys
import zlib
from pathlib import Path

import numpy as np
import torch
from torch import nn

BANDS = 20                   # Scene::BANDS
INPUTS = 3 * BANDS
HIDDEN = 48
BLOCKS_PER_WINDOW = 4        # IPersonDetector::WINDOW / IFrontEnd::BLOCK
WINDOW_S = 0.032
DELAY_S = 0.04               # A window is heard by the front-end, half a window ago on average
EDGE_S = 0.1                 # Labels are not exact: do not punish for the beginning of a phrase
STEPS = 1200
BATCH = 32
SILENCE_WEIGHT = 2.0         # How much more often recordings without a person are taken


def features(path):
    scenes = np.fromfile(path, np.float32).reshape(-1, INPUTS)
    windows = len(scenes) // BLOCKS_PER_WINDOW
    scenes = scenes[: windows * BLOCKS_PER_WINDOW].reshape(windows, BLOCKS_PER_WINDOW, INPUTS).mean(1)
    signal, noise, total = np.split(np.log10(np.maximum(scenes, 1e-8)), 3, axis=1)
    return np.concatenate([signal + 3, signal - noise, 2 * (signal - total)], 1)


def target(label, windows):
    """Person and addressed for every window, and whether the window counts."""
    answer = np.zeros((windows, 2), np.float32)
    weight = np.ones((windows, 2), np.float32)
    if label["speech_start_s"]:
        time = (np.arange(windows) + 1) * WINDOW_S - DELAY_S
        start, end = float(label["speech_start_s"]), float(label["speech_end_s"])
        speaking = (time > start) & (time < end)
        answer[speaking, 0] = 1
        answer[speaking, 1] = label["addressed"] == "yes"
        weight[abs(time - start) < EDGE_S] = 0
        weight[(time > end) & (time < end + EDGE_S / 2)] = 0
    return answer, weight


def fold(label):
    # ponytail: a conversation goes by its first speaker, the second one may appear in another fold
    return zlib.crc32((label["speaker"].split("|")[0] or label["id"]).encode()) % 5


class Network(nn.Module):
    def __init__(self):
        super().__init__()
        self.input = nn.Linear(INPUTS, HIDDEN)
        self.gru = nn.GRU(HIDDEN, HIDDEN, batch_first=True)
        self.output = nn.Linear(HIDDEN, 2)

    def forward(self, scenes):
        return self.output(self.gru(torch.tanh(self.input(scenes)))[0])

    def save(self, path):
        gru = self.gru
        layers = [self.input.weight, self.input.bias, gru.weight_ih_l0, gru.bias_ih_l0, gru.weight_hh_l0,
                  gru.bias_hh_l0, self.output.weight, self.output.bias]
        np.concatenate([layer.detach().numpy().ravel() for layer in layers]).astype(np.float32).tofile(path)


def train(recordings):
    torch.manual_seed(0)
    random = np.random.default_rng(0)
    weights = np.array([1.0 if answer.any() else SILENCE_WEIGHT for _, answer, _ in recordings])

    def stream():
        """Several recordings in a row, at a random volume: the robot never stops listening."""
        chosen = random.choice(len(recordings), random.integers(1, 5), p=weights / weights.sum())
        scenes, answer, weight = (np.concatenate(part) for part in zip(*(recordings[i] for i in chosen)))
        scenes = scenes + random.normal(0, 0.05, scenes.shape).astype(np.float32)
        scenes[:, :BANDS] += random.normal(0, 0.15)
        return [torch.tensor(part) for part in (scenes, answer, weight)]

    network = Network()
    optimizer = torch.optim.AdamW(network.parameters(), 4e-3, weight_decay=1e-2)
    schedule = torch.optim.lr_scheduler.OneCycleLR(optimizer, 4e-3, total_steps=STEPS)
    for _ in range(STEPS):
        scenes, answer, weight = (nn.utils.rnn.pad_sequence(part, batch_first=True)
                                  for part in zip(*(stream() for _ in range(BATCH))))
        loss = nn.functional.binary_cross_entropy_with_logits(network(scenes), answer, weight, reduction="sum")
        optimizer.zero_grad()
        (loss / weight.sum()).backward()
        nn.utils.clip_grad_norm_(network.parameters(), 1.0)
        optimizer.step()
        schedule.step()
    return network.eval()


def main(labels_path, scenes_path, weights_path):
    torch.set_num_threads(4)
    labels = list(csv.DictReader(open(labels_path, encoding="utf-8")))
    recordings = []
    for label in labels:
        scenes = features(Path(scenes_path) / f"{label['id']}.scene")
        recordings.append((scenes, *target(label, len(scenes))))

    errors, windows = np.zeros(2), np.zeros(2)
    for k in range(5):
        network = train([r for r, label in zip(recordings, labels) if fold(label) != k])
        for (scenes, answer, weight), label in zip(recordings, labels):
            if fold(label) == k:
                with torch.no_grad():
                    guess = network(torch.tensor(scenes)[None])[0].numpy() > 0
                errors += ((guess != answer) * weight).sum(0)
                windows += weight.sum(0)
    print("window error: person {:.1%}, addressed {:.1%}".format(*(errors / windows)))

    train(recordings).save(weights_path)


if __name__ == "__main__":
    main(*sys.argv[1:])
