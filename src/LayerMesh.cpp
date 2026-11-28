#include "LayerMesh.h"

#include <algorithm>

namespace skin_layers {
namespace {

using Cell = std::array<int, 3>;
constexpr std::array<Cell, FaceCount> normals{
    Cell{0, 0, -1}, Cell{0, 0, 1}, Cell{1, 0, 0},
    Cell{-1, 0, 0}, Cell{0, 1, 0}, Cell{0, -1, 0},
};

Texel boxTexel(Layer const& layer, Face face, Cell cell) {
    auto const [x, y, z] = cell;
    auto const [w, h, d] = layer.size;
    auto const [u, v] = layer.boxUv;
    switch (face) {
    case North: return {u + d + x, v + d + h - 1 - y};
    case South: return {u + 2 * d + w + w - 1 - x, v + d + h - 1 - y};
    case West: return {u + d + w + z, v + d + h - 1 - y};
    case East: return {u + d - 1 - z, v + d + h - 1 - y};
    case Up: return {u + d + x, v + d - 1 - z};
    case Down: return {u + d + w + x, v + d - 1 - z};
    default: return {};
    }
}

bool visible(Texel texel, std::span<std::uint8_t const, SkinBytes> rgba) {
    return texel.u >= 0 && texel.u < SkinSize && texel.v >= 0 && texel.v < SkinSize
        && rgba[(texel.v * SkinSize + texel.u) * 4 + 3] != 0;
}

// One cell outside each base face. Edge and corner cells close the shell when
// an adjacent face contributes a pixel. The solid base occludes inner faces.
struct ShellCell {
    bool base = false;
    Texel color;
    std::array<Texel, FaceCount> faceColors;
};

}

std::vector<Voxel> voxelize(Layer const& layer, std::span<std::uint8_t const, SkinBytes> rgba) {
    auto const [w, h, d] = layer.size;
    if (w < 1 || w > 8 || h < 1 || h > 12 || d < 1 || d > 8) {
        return {};
    }
    auto const index = [=](Cell p) {
        return ((p[2] + 1) * (h + 2) + p[1] + 1) * (w + 2) + p[0] + 1;
    };
    std::vector<ShellCell> shell((w + 2) * (h + 2) * (d + 2));

    for (int z = -1; z <= d; ++z) {
        for (int y = -1; y <= h; ++y) {
            for (int x = -1; x <= w; ++x) {
                Cell const p{x, y, z};
                Cell const clamped{
                    std::clamp(x, 0, w - 1), std::clamp(y, 0, h - 1), std::clamp(z, 0, d - 1),
                };
                auto& cell = shell[index(p)];
                cell.base = p == clamped;
                for (int face = 0; face < FaceCount; ++face) {
                    auto const& n = normals[face];
                    if ((x - clamped[0]) * n[0] + (y - clamped[1]) * n[1] + (z - clamped[2]) * n[2] != 1) {
                        continue;
                    }
                    auto const texel = boxTexel(layer, static_cast<Face>(face), clamped);
                    if (visible(texel, rgba)) {
                        cell.faceColors[face] = texel;
                        if (!cell.color) {
                            cell.color = texel;
                        }
                    }
                }
            }
        }
    }

    std::vector<Voxel> mesh;
    for (int z = -1; z <= d; ++z) {
        for (int y = -1; y <= h; ++y) {
            for (int x = -1; x <= w; ++x) {
                Cell const p{x, y, z};
                auto const& cell = shell[index(p)];
                if (!cell.color) {
                    continue;
                }
                Voxel voxel{};
                bool exposed = false;
                for (int face = 0; face < FaceCount; ++face) {
                    auto const& n = normals[face];
                    Cell const neighbor{x + n[0], y + n[1], z + n[2]};
                    if (neighbor[0] >= -1 && neighbor[0] <= w && neighbor[1] >= -1 && neighbor[1] <= h
                        && neighbor[2] >= -1 && neighbor[2] <= d) {
                        auto const& adjacent = shell[index(neighbor)];
                        if (adjacent.base || adjacent.color) {
                            continue;
                        }
                    }
                    voxel.faces[face] = cell.faceColors[face] ? cell.faceColors[face] : cell.color;
                    exposed = true;
                }
                if (exposed) {
                    for (int axis = 0; axis < 3; ++axis) {
                        bool const edge = p[axis] == -1 || p[axis] == layer.size[axis];
                        voxel.origin[axis] = layer.origin[axis] + (p[axis] == -1 ? -layer.depth : float(p[axis]));
                        voxel.size[axis] = edge ? layer.depth : 1.0f;
                    }
                    mesh.push_back(voxel);
                }
            }
        }
    }
    return mesh;
}

}
