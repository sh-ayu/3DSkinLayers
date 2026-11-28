#include "LayerMesh.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>

using namespace skin_layers;

namespace {

constexpr Layer Hat{{0, 0, 0}, {8, 8, 8}, {32, 0}, 1.0f};
using Image = std::array<std::uint8_t, SkinBytes>;

void check(bool passed, char const* message) {
    if (!passed) {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void paint(Image& image, Texel pixel) {
    image[(pixel.v * SkinSize + pixel.u) * 4 + 3] = 255;
}

int visibleFaces(Voxel const& voxel) {
    return static_cast<int>(std::count_if(voxel.faces.begin(), voxel.faces.end(), [](Texel pixel) {
        return static_cast<bool>(pixel);
    }));
}

}

int main() {
    Image image{};
    check(voxelize(Hat, image).empty(), "Transparent hat should emit no geometry");
    paint(image, {8, 8});
    check(voxelize(Hat, image).empty(), "Base texture pixels should not become geometry");

    struct Sample {
        Face face;
        Texel pixel;
        std::array<float, 3> origin;
    };
    constexpr std::array samples{
        Sample{North, {42, 10}, {2, 5, -1}},
        Sample{South, {61, 10}, {2, 5, 8}},
        Sample{West, {51, 10}, {8, 5, 3}},
        Sample{East, {36, 10}, {-1, 5, 3}},
        Sample{Up, {42, 4}, {2, 8, 3}},
        Sample{Down, {50, 4}, {2, -1, 3}},
    };
    for (auto const& sample : samples) {
        image.fill(0);
        paint(image, sample.pixel);
        auto const mesh = voxelize(Hat, image);
        check(mesh.size() == 1 && mesh[0].origin == sample.origin, "Incorrect box UV orientation");
        check(visibleFaces(mesh[0]) == 5, "An isolated texel should expose five faces");
        check(mesh[0].faces[sample.face].u == sample.pixel.u && mesh[0].faces[sample.face].v == sample.pixel.v,
              "Outer face should use the skin texel");
    }

    image.fill(0);
    paint(image, {42, 10});
    paint(image, {43, 10});
    auto mesh = voxelize(Hat, image);
    check(mesh.size() == 2 && visibleFaces(mesh[0]) + visibleFaces(mesh[1]) == 8,
          "Adjacent pixels should share an omitted inner face");

    image.fill(255);
    mesh = voxelize(Hat, image);
    check(mesh.size() == 488, "Opaque hat should cover the entire shell including corners");
    int quads = 0;
    for (auto const& voxel : mesh) {
        quads += visibleFaces(voxel);
    }
    check(quads == 600, "Opaque hat should emit only exterior faces");

    constexpr Layer SlimSleeve{{4, 11.5f, -2}, {3, 12, 4}, {48, 48}, 0.5f};
    image.fill(0);
    paint(image, {53, 56});
    mesh = voxelize(SlimSleeve, image);
    check(mesh.size() == 1 && mesh[0].origin == std::array{5.0f, 18.5f, -2.5f}
              && mesh[0].size == std::array{1.0f, 1.0f, 0.5f},
          "Slim sleeve should use three-pixel atlas faces and half-pixel depth");

    std::cout << "Layer mesh checks passed\n";
}
