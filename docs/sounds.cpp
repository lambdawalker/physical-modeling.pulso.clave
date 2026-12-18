// SPDX-License-Identifier: MIT
// Render the player guide from the same engine and MIDI map as the plug-in.
#include <cstdio>
#include <memory>
#include <string>
#include "Engine.hpp"
struct MidiEvent { unsigned frame, size; unsigned char data[3]; };

static bool render(const std::string& fileName, int note, int body=0, int striker=0) {
    auto synth = std::make_unique<Engine>();
    if (body) {
        synth->setParameterValue(23, body);
        synth->setParameterValue(18, striker);
        for (int j : variations) synth->setParameterValue(j, 0);
    }
    synth->activate();
    const unsigned frames = note < 60 ? 192000 : 24000;
    std::vector<float> left(frames), right(frames);
    float* out[] = {left.data(), right.data()};
    MidiEvent hit{0, 3, {144, static_cast<unsigned char>(note), 110}};
    synth->run(nullptr, out, frames, &hit, 1, 48000, 120);
    for (unsigned i = 0; i < frames; ++i) left[i] = .5f * (left[i] + right[i]);
    auto file = std::fopen(fileName.c_str(), "wb");
    if (!file) return false;
    auto written = std::fwrite(left.data(), sizeof(float), frames, file);
    return std::fclose(file) == 0 && written == frames;
}

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    const std::string dir = std::string(argv[1]) + "/";
    for (auto& b : bells)
        std::printf("%s\t%s\t%s\t%.0f\n", b.name, b.tone, familyName(b.kind), b.hz);
    for (int n = 54; n < 80; ++n) {
        if (n >= 60 && n % 5 == 4) continue; // Choke stops the current preview.
        if (!render(dir + std::to_string(n) + ".f32", n)) return 1;
    }
    auto list = std::fopen((dir + "materials.tsv").c_str(), "w");
    if (!list) return 1;
    for (int j = 0; j < strikerCount; ++j)
        std::fprintf(list, "striker\t%s\t#%06x\n", strikers[j].name, strikers[j].color);
    for (int i = 1; i < bodyCount; ++i) {
        std::fprintf(list, "body\t%s\t#%06x\n", materials[i].name, materials[i].color);
        for (int j = 0; j < strikerCount; ++j) {
            std::string name = "pair-" + std::to_string(i) + "-" + std::to_string(j);
            if (!render(dir + name + ".f32", 60, i, j)) return 1;
        }
    }
    return std::fclose(list) != 0;
}
