// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/art/include/pulso/art/blocks.hpp"
#include "Bodies.hpp"

namespace madera {
using pulso::art::W;
using pulso::art::H;
using pulso::art::Vertex;
using pulso::art::blocks::Pose;
using pulso::art::blocks::Mesh;
using pulso::art::blocks::swing;

// Translate the local audio catalog here so Art needs no synthesis data.
inline pulso::art::blocks::Finish surfaceFor(::Finish finish) {
    using Surface = pulso::art::blocks::Finish;
    switch (finish) {
    case ::Finish::Satin:   return Surface::Satin;
    case ::Finish::Crystal: return Surface::Crystal;
    case ::Finish::Metal:   return Surface::Metal;
    case ::Finish::Mineral: return Surface::Mineral;
    case ::Finish::Grain:   return Surface::Grain;
    }
    return Surface::Grain;
}

inline void setAppearance(Pose& pose) {
    pose.surface = surfaceFor(materials[pose.metal].finish);
    const auto& stick = strikers[pose.stick];
    pose.strikerSurface = surfaceFor(stick.finish);
    pose.strikerColor = stick.color;
    pose.matchStriker = !pose.stick && pose.metal < CrystalGlass;
}
// The output meter encodes a signed delta spanning the full 54 dB range.
inline void applyResponse(Pose& pose,unsigned code){
    pose.response(code);
    pose.level=(int(code>>16)-128)*(54.f/127);
}
} // namespace madera
