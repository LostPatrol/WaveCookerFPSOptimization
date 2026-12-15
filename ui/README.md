# Mod Hub page

[presets.json](presets.json) describes the 1.0.1 page for the shared DRGModKit authoring tool. Each row contains the English name, Chinese name, English description and Chinese description, in saved integer order.

The host creates settings at world startup. Changing a stop calls RefreshWeapons immediately before the save. The new-world default is 1. This description targets the local and mod.io 1.0.1 page including the enemy impact change. The earlier GitHub 1.0.0 page has different copy and metadata.

The existing build uses the checked-in C++ authoring sources. This JSON adds no build or player dependency. In a DRGModDev workspace with the matching host revision, run `node ../tools/DRGModKit/kit.mjs fps-check ui/presets.json` from this project to check parity. To review an edit, use `fps-export` with a new output path and compare the result with the existing ModHub.inl before adopting it. Keep the registry and gameplay logic in this project.
