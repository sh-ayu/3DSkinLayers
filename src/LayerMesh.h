#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace skin_layers {

inline constexpr int SkinSize = 64;
inline constexpr int SkinBytes = SkinSize * SkinSize * 4;

enum Face { North, South, West, East, Up, Down, FaceCount };
inline constexpr std::array FaceNames{"north", "south", "west", "east", "up", "down"};

struct Texel {
    int u = -1;
    int v = -1;
    explicit operator bool() const { return u >= 0; }
};

struct Layer {
    std::array<float, 3> origin;
    std::array<int, 3> size;
    Texel boxUv;
    float depth;
};

struct Voxel {
    std::array<float, 3> origin;
    std::array<float, 3> size;
    std::array<Texel, FaceCount> faces;
};

std::vector<Voxel> voxelize(Layer const& layer, std::span<std::uint8_t const, SkinBytes> rgba);

}
