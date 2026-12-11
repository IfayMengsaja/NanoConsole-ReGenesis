# ReGenesis CC0 racing reference assets
Kenney Racing Kit 1.2, Car Kit 3.1 and Racing Pack: author-uploaded CC0
archives listed in sources.json. Original EA game files are not included.
The CI fetches version-named URLs (publisher did not provide a pinned digest
in the reviewed listing), records actual archive SHA-256 and each file's
original/stored SHA-256, retains attribution, selects OBJ/MTL/PNG and
license/readme text, rejects path traversal, links and oversized archives,
uses existing Rust rg-pack to independently compress and verify each file,
and keeps raw when RGPK would be bigger. The artifact is a reference pack,
not a drop-in NFS3 data set and not a playable game. Actual downloads,
asset dependency completeness and compression measurements require CI success.
No claim of texture/GPU compression: RGPK is storage compression.
Next: validated mesh conversion, ETC2 (GLES3 baseline), ASTC where supported,
mipmaps, texture/mesh budgets, scene streaming and physical device PSS/frame
pacing. See https://developer.android.com/games/optimize/textures .
No commercial source, binary, or game data is fetched by this workflow.
