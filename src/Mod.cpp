#include "LayerMesh.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/mod/NativeMod.h>
#include <ll/api/mod/RegisterHelper.h>
#include <mc/client/components/ClientSkinSystem.h>
#include <mc/world/actor/player/AnimatedImageData.h>
#include <mc/world/actor/player/SerializedSkinImpl.h>
#include <mc/world/actor/player/SerializedSkinRef.h>

#include <array>
#include <atomic>
#include <string_view>
#include <utility>

namespace skin_layers {
namespace {

constexpr auto ClassicGeometry = "geometry.humanoid.custom";
constexpr auto SlimGeometry = "geometry.humanoid.customSlim";
constexpr auto HatDepth = 0.65f;
constexpr auto ClothingDepth = 0.35f;

constexpr unsigned MaxSkinUpdateLogs = 16;
std::atomic_uint remainingSkinUpdateLogs{MaxSkinUpdateLogs};

void logSkinUpdate(std::string_view result) noexcept {
    unsigned count = remainingSkinUpdateLogs.load(std::memory_order_relaxed);
    while (count != 0) {
        if (remainingSkinUpdateLogs.compare_exchange_weak(count, count - 1, std::memory_order_relaxed)) {
            try {
                if (auto self = ll::mod::NativeMod::current()) {
                    self->getLogger().info("Skin update: {}", result);
                }
            } catch (...) {
                // Logging should not interrupt a skin update.
            }
            return;
        }
    }
}

template <typename T, std::size_t N>
Json::Value jsonArray(std::array<T, N> const& values) {
    Json::Value result{Json::ValueType::ArrayValue};
    for (auto value : values) {
        result.append(Json::Value{value});
    }
    return result;
}

Json::Value voxelCubes(std::vector<Voxel> const& mesh) {
    Json::Value cubes{Json::ValueType::ArrayValue};
    for (auto const& voxel : mesh) {
        Json::Value cube{Json::ValueType::ObjectValue};
        cube["origin"] = jsonArray(voxel.origin);
        cube["size"] = jsonArray(voxel.size);
        Json::Value uv{Json::ValueType::ObjectValue};
        for (std::size_t face = 0; face < FaceCount; ++face) {
            auto const texel = voxel.faces[face];
            if (texel) {
                uv[FaceNames[face]]["uv"] = jsonArray(std::array{texel.u, texel.v});
                uv[FaceNames[face]]["uv_size"] = jsonArray(std::array{1, 1});
            }
        }
        cube["uv"] = std::move(uv);
        cubes.append(std::move(cube));
    }
    return cubes;
}

using Position = std::array<float, 3>;

Json::Value makeBone(char const* name, char const* parent, Position pivot) {
    Json::Value bone{Json::ValueType::ObjectValue};
    bone["name"] = Json::Value{name};
    if (parent) {
        bone["parent"] = Json::Value{parent};
    }
    bone["pivot"] = jsonArray(pivot);
    return bone;
}

struct Part {
    char const* bone;
    char const* parent;
    char const* overlay;
    Position pivot;
    Position origin;
    std::array<int, 3> size;
    std::array<int, 2> baseUv;
    Texel layerUv;
    float depth;
    bool mirrorBase = false;
};

Json::Value makeGeometry(std::string const& identifier, bool slim, std::span<std::uint8_t const, SkinBytes> rgba) {
    auto const arm = slim ? 3 : 4;
    auto const shoulder = slim ? 21.5f : 22.0f;
    auto const armBottom = shoulder - 10.0f;
    std::array const parts{
        Part{"body", "waist", "jacket", {0, 24, 0}, {-4, 12, -2}, {8, 12, 4}, {16, 16}, {16, 32}, ClothingDepth},
        Part{"head", "body", "hat", {0, 24, 0}, {-4, 24, -4}, {8, 8, 8}, {0, 0}, {32, 0}, HatDepth},
        Part{"rightArm", "body", "rightSleeve", {-5, shoulder, 0}, {-4.0f - arm, armBottom, -2},
             {arm, 12, 4}, {40, 16}, {40, 32}, ClothingDepth},
        Part{"leftArm", "body", "leftSleeve", {5, shoulder, 0}, {4, armBottom, -2},
             {arm, 12, 4}, {32, 48}, {48, 48}, ClothingDepth},
        Part{"rightLeg", "root", "rightPants", {-1.9f, 12, 0}, {-3.9f, 0, -2},
             {4, 12, 4}, {0, 16}, {0, 32}, ClothingDepth},
        Part{"leftLeg", "root", "leftPants", {1.9f, 12, 0}, {-0.1f, 0, -2},
             {4, 12, 4}, {16, 48}, {0, 48}, ClothingDepth, slim},
    };

    Json::Value bones{Json::ValueType::ArrayValue};
    bones.append(makeBone("root", nullptr, {0, 0, 0}));
    bones.append(makeBone("waist", "root", {0, 12, 0}));

    bool hasVoxels = false;
    for (auto const& part : parts) {
        auto bone = makeBone(part.bone, part.parent, part.pivot);
        Json::Value base{Json::ValueType::ObjectValue};
        base["origin"] = jsonArray(part.origin);
        base["size"] = jsonArray(part.size);
        base["uv"] = jsonArray(part.baseUv);
        if (part.mirrorBase) {
            base["mirror"] = Json::Value{true};
        }
        bone["cubes"].append(std::move(base));
        bones.append(std::move(bone));

        auto overlay = makeBone(part.overlay, part.bone, part.pivot);
        auto const mesh = voxelize({part.origin, part.size, part.layerUv, part.depth}, rgba);
        if (!mesh.empty()) {
            overlay["cubes"] = voxelCubes(mesh);
            hasVoxels = true;
        }
        bones.append(std::move(overlay));
    }
    if (!hasVoxels) {
        return {};
    }

    auto rightItem = makeBone("rightItem", "rightArm", {-6, shoulder - 7, 1});
    rightItem["locators"]["lead_hold"] = jsonArray(Position{-6, shoulder - 7, 1});
    bones.append(std::move(rightItem));
    bones.append(makeBone("leftItem", "leftArm", {6, shoulder - 7, 1}));
    bones.append(makeBone("cape", "body", {0, 24, slim ? -3.0f : 3.0f}));

    Json::Value description{Json::ValueType::ObjectValue};
    description["identifier"] = Json::Value{identifier};
    description["texture_width"] = Json::Value{SkinSize};
    description["texture_height"] = Json::Value{SkinSize};
    description["visible_bounds_width"] = Json::Value{2};
    description["visible_bounds_height"] = Json::Value{3};
    description["visible_bounds_offset"] = jsonArray(std::array{0, 1, 0});

    Json::Value model{Json::ValueType::ObjectValue};
    model["description"] = std::move(description);
    model["bones"] = std::move(bones);
    Json::Value result{Json::ValueType::ObjectValue};
    result["format_version"] = Json::Value{"1.14.0"};
    result["minecraft:geometry"].append(std::move(model));
    return result;
}

bool isSupportedImage(mce::Image const& image) {
    return image.imageFormat == mce::ImageFormat::RGBA8Unorm
        && image.mWidth == SkinSize && image.mHeight == SkinSize
        && image.mImageBytes.size() == SkinBytes && image.mImageBytes.data();
}

std::unique_ptr<SerializedSkinRef> makeRenderSkin(
    SerializedSkinRef const& source, mce::Image const* image, mce::Image const* cape, std::string_view& result
) {
    auto const& owner = source.mSkinImpl.get();
    if (!owner) {
        result = "missing serialized skin";
        return {};
    }
    auto const& skin = owner->mObject;
    auto const& model = skin.mDefaultGeometryName.get();
    auto const& animation = skin.mAnimationData.get();
    if (skin.mIsPersona) {
        result = "Persona model";
        return {};
    }
    if (model != ClassicGeometry && model != SlimGeometry && model != "geometry.humanoid.customslim") {
        result = "unsupported model";
        return {};
    }
    if (!skin.mGeometryData.get().empty()) {
        result = "skin already carries geometry";
        return {};
    }
    if (!skin.mSkinAnimatedImages.get().empty() || (!animation.empty() && animation != "null" && animation != "{}")) {
        result = "animated skin";
        return {};
    }
    auto const& pixels = image && isSupportedImage(*image) ? *image : skin.mSkinImage.get();
    if (!isSupportedImage(pixels)) {
        result = "no 64x64 RGBA skin image";
        return {};
    }
    auto const rgba = std::span<std::uint8_t const, SkinBytes>{
        reinterpret_cast<std::uint8_t const*>(pixels.mImageBytes.data()), SkinBytes,
    };
    // Skin models with different silhouettes must use different geometry keys.
    auto const slim = model != ClassicGeometry;
    std::uint64_t hash = 14695981039346656037ull ^ slim;
    for (std::size_t alpha = 3; alpha < rgba.size(); alpha += 4) {
        hash = (hash ^ std::uint64_t(rgba[alpha] != 0)) * 1099511628211ull;
    }
    auto const identifier = "geometry.skinlayers3d.player_" + std::to_string(hash);
    auto geometry = makeGeometry(identifier, slim, rgba);
    if (geometry.isNull()) {
        result = "outer layer is transparent";
        return {};
    }

    auto const& capeImage = cape ? *cape : skin.mCapeImage.get();
    auto const resourcePatch = R"({"geometry":{"default":")" + identifier + R"("}})";
    auto renderSkin = std::make_unique<SerializedSkinRef>(
        skin.mId.get(), resourcePatch, pixels, ushort(SkinSize), ushort(SkinSize),
        capeImage, ushort(capeImage.mWidth), ushort(capeImage.mHeight),
        std::move(geometry), MinEngineVersion::fromString("1.26.60"),
        skin.mAnimationData.get(), skin.mCapeId.get(), skin.mIsTrustedSkin == TrustedSkinFlag::True,
        skin.mIsPremium, skin.mIsPersona, skin.mIsPersonaCapeOnClassicSkin,
        skin.mIsPrimaryUser, skin.mOverridesPlayerAppearance
    );
    auto const& renderOwner = renderSkin->mSkinImpl.get();
    if (!renderOwner || renderOwner->mObject.mDefaultGeometryName.get() != identifier
        || renderOwner->mObject.mGeometryData.get().empty()) {
        result = "generated geometry was not accepted by the skin constructor";
        return {};
    }
    renderSkin->setFullId(skin.mFullId.get());
    renderSkin->setArmSize(skin.mArmSizeType);
    renderSkin->setProfileHash(skin.mProfileHash.get());
    renderSkin->setSkinColor(skin.mSkinColor.get());
    renderSkin->setIsTrustedSkinFlag(skin.mIsTrustedSkin);
    result = slim ? "passing Slim voxel geometry to the renderer" : "passing Classic voxel geometry to the renderer";
    return renderSkin;
}

LL_TYPE_STATIC_HOOK(
    UpdateSkin, ll::memory::HookPriority::Normal, ClientSkinSystem, &ClientSkinSystem::createOrUpdate, void,
    IClientInstance& client, AnimationComponent& animationComponent, SerializedSkinRef const& skin,
    mce::Image const* image, mce::Image const* cape,
    bool isAsync, std::function<void()> callback
) {
    std::unique_ptr<SerializedSkinRef> renderSkin;
    std::string_view result = "geometry generation failed";
    try {
        renderSkin = makeRenderSkin(skin, image, cape, result);
    } catch (...) {
        // Leave the normal skin update intact if optional geometry cannot be built.
    }
    logSkinUpdate(result);
    // Keep the temporary render skin alive throughout the engine geometry load.
    origin(client, animationComponent, renderSkin ? *renderSkin : skin, image, cape,
           isAsync && !renderSkin, std::move(callback));
}

class Mod {
public:
    bool load() { return true; }

    bool enable() {
        auto self = ll::mod::NativeMod::current();
        if (!self) {
            return false;
        }
        auto& logger = self->getLogger();
        remainingSkinUpdateLogs.store(MaxSkinUpdateLogs, std::memory_order_relaxed);
        if (UpdateSkin::hook() == 0) {
            logger.info("Client skin update hook enabled");
            return true;
        }
        logger.error("Could not install the client skin update hook");
        return false;
    }

    bool disable() { return UpdateSkin::unhook(); }
};

Mod mod;

}
}

LL_REGISTER_MOD(skin_layers::Mod, skin_layers::mod)
