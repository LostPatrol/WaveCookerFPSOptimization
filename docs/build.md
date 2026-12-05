# Build

Use Windows, PowerShell 7.4 or later, Unreal Engine 4.27.2 and a Visual Studio C++ toolchain with the Windows SDK. The build reads the original Niagara assets from an installed Steam copy of Deep Rock Galactic. The reference Steam build is `27111607`.

```powershell
pwsh -NoProfile -File scripts/Build-Mod.ps1
```

For custom installations, pass `-StockPak` and `-EngineRoot`. The script caches UAssetAPI and the three Mod Hub editor interface assets, cooks the owned Blueprints, verifies the Pak, and places the single-Pak install ZIP in `dist/`.

- `CWCAuthorCommandlet.cpp` creates the local settings actor and selects a Niagara asset for each recognized terrain impact family.
- `CWCModHub.inl` defines the bilingual slider, local saving, and loader entry points.
- `scripts/Build-Particles.ps1` applies the terrain emitter settings to the two stock Niagara systems. Original game assets are read from the installed game. The license applies to the project's own source.

## Cover template

Use two in-game captures of the same scene. The script shares the Plasma Burster cover's type, gradients, divider and FPS arrow. With `-FocusX`, both panels are cropped around the given horizontal position, from 0 at the left edge to 1 at the right. Omit it to align the two full frames across the diagonal.

```powershell
pwsh -NoProfile -File scripts/New-FpsCover.ps1 -Stock original.png -Optimized performance.png `
    -Title 'Wave Cooker FPS Optimization' -StockFps 45 -OptimizedFps 120 -FocusX 0.66 `
    -Subtitle 'Terrain Impact Effects' -Output docs/images/cover.png
```
