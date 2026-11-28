# 3D Skin Layers for Bedrock

<img src="assets/icon.png" width="128" height="128" alt="Frost skin with raised outer layers">

A LeviLamina client mod that gives the outer layer of standard 64×64 player skins real depth. Hats, jackets, sleeves, and trousers follow the player model on both classic and slim skins. Geometry is generated when the client loads or updates a skin.

**Compatibility** · Windows x64 · Minecraft Bedrock **1.26.60.5** · LeviLamina **26.60.9**

The effect is local to the modded client. Persona, animated skins, existing custom geometry, and other texture sizes use the game's original rendering path.

## Install manually

1. Close the game and select a LeviLauncher instance running the versions above.
2. Extract `3DSkinLayers-client-windows-x64.zip` into the instance's `mods` directory. The DLL should be at `mods/SkinLayers3D/SkinLayers3D.dll`.
3. Launch the instance and enter a world with a 64×64 skin that has an outer layer. Switch to third person to see the effect.

## Build

Use Xmake 3.1.2, LLVM Clang, and Visual Studio with the Desktop development with C++ workload.

```powershell
xmake f -p windows -a x64 -m release -y
xmake -y
xmake build layer_mesh_tests
xmake run layer_mesh_tests
./scripts/package.ps1
```

The installation ZIP and its SHA-256 checksum are written to `dist/`.

## Release preparation

The package ID is `github.com/sh-ayu/3DSkinLayers`. Keep this project's files, including `.github/` and `lip.toml`, at the root of the publication repository. If the repository name or owner changes, update `id` in `lip.toml`.

Before publishing, test a classic and a slim skin in third person. Check the hat and sleeve edges, a skin change, a remote player, and an unsupported Persona or custom-geometry skin. Check held items and armor while moving, and a cape if available.

The first release uses tag `v0.1.0`. Use the matching changelog entry for release notes and attach the installation ZIP and `SHA256SUMS.txt`. After publishing, verify that LeviLauncher can resolve the package and that its client asset installs under `mods/SkinLayers3D/`. [LeviMC package publishing guide](https://levimc.org/tutorials/develop/publish-a-package/)

Inspired by tr7zw's Java Edition mod. [3D Skin Layers for Java Edition](https://github.com/tr7zw/3d-Skin-Layers)
