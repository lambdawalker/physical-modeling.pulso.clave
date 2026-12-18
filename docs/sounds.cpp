// SPDX-License-Identifier: MIT
// Render the player guide from the same engine and MIDI map as the plug-in.
#include <cstdio>
#include <memory>
#include "Engine.hpp"
struct MidiEvent { unsigned frame, size; unsigned char data[3]; };

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    for (auto& b : bells)
        std::printf("%s\t%s\t%s\t%.0f\n", b.name, b.tone, familyName(b.kind), b.hz);
    for (int n = 54; n < 80; ++n) {
        if (n >= 60 && n % 5 == 4) continue; // Choke stops the current preview.
        auto synth = std::make_unique<Engine>();
        synth->activate();
        const unsigned frames = n < 60 ? 192000 : 24000;
        std::vector<float> left(frames), right(frames);
        float* out[] = {left.data(), right.data()};
        MidiEvent hit{0, 3, {144, static_cast<unsigned char>(n), 110}};
        synth->run(nullptr, out, frames, &hit, 1, 48000, 120);
        for (unsigned i = 0; i < frames; ++i) left[i] = .5f * (left[i] + right[i]);
        char name[4096];
        std::snprintf(name, sizeof name, "%s/%d.f32", argv[1], n);
        auto file = std::fopen(name, "wb");
        if (!file || std::fwrite(left.data(), sizeof(float), frames, file) != frames) return 1;
        if (std::fclose(file)) return 1;
    }
}
