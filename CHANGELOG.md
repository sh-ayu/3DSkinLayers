# Changelog

## [1.0.2] - 2026-12-14

### Fixed

- Fix `lip install`: depend on `github.com/LiteLDev/LeviLamina` with a version range instead of the removed `#client` variant / an exact version. No code changes; the DLL is the same as in v1.0.1.

## [1.0.1]

### Fixed

- Fixed disabling the mod being reported as a failure even when the skin update hook was removed.
- Restored the skin update log limit each time the mod is enabled.
- Skipped logging, and refused to enable, when the mod instance is unavailable instead of dereferencing a null pointer.

## [1.0.0]

- Published the first stable release with the Frost project icon.

## [0.1.1]

- Added the Frost skin illustration to the project README and package listing metadata.

## [0.1.0]

- Added voxel geometry for the hat, jacket, sleeves, and trousers on 64×64 classic and slim skins.
- Generates geometry on client skin updates. Applies to supported skins on local and remote players.
- Targets Minecraft Bedrock 1.26.60.5 on Windows x64 with LeviLamina 26.60.9.
