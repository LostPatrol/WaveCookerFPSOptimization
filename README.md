# Wave Cooker FPS Optimization

[简体中文](README.zh-CN.md)

![Original and Performance presets on Crystal Nucleation ice](docs/images/cover.png)

A client-side Deep Rock Galactic Pak that reduces terrain impact effects for the Colette Wave Cooker, including Sinusoidal Amplifier. It targets close-range hits on dense Crystal Nucleation ice. Enemy hit effects, the weapon beam, and gameplay use their original behavior.

The cover shows an uncapped 4K Sinusoidal Amplifier terrain impact replay on Crystal Nucleation ice. Original averaged 45.8 FPS and Performance averaged 179.3 FPS across four runs each.

## Install

1. Download the [release ZIP](https://github.com/LostPatrol/WaveCookerFPSOptimization/releases/latest) and add it as a local mod in [MintCat](https://www.mintcat.work/docs/).
2. To change presets, enable [Mod Hub](https://mod.io/g/drg/m/mod-hub). In the Space Rig, press **H** by default and open **Wave Cooker FPS Optimization → Presets**.
3. Choose a preset. It applies immediately to subsequent impacts and saves automatically. **Balanced** is the default and also works without Mod Hub.

| Preset | Terrain impacts |
| --- | --- |
| 0 · Original | Stock visuals |
| 1 · Balanced | Removes smoke |
| 2 · Performance | Also removes dynamic lighting |
| 3 · Performance+ | Also reduces ash and sparks |
| 4 · Max FPS | Keeps a brief impact spark |
| 5 · iGPU | Removes all terrain impact visuals |

![Mod Hub preset slider](docs/images/mod-hub-en.png)

[Build instructions](docs/build.md) · [MIT license](LICENSE)
