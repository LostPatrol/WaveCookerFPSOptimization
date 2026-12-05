# Wave Cooker FPS Optimization

[English](README.md)

![冰汽凝棘测试场景中的原版和性能档](docs/images/cover.png)

《深岩银河》纯客户端 Pak，优化柯莱特微波烹调者贴脸命中密集冰汽凝棘时的特效开销。覆盖普通微波和正弦放大器。敌人命中特效、武器光束和游戏机制保持原版行为。

封面数字来自开启 120 FPS 上限的一次 4K 正弦放大器地形命中回放。原版平均 45.0 FPS，性能档平均 119.5 FPS。

## 安装

1. 下载 [发行版 ZIP](https://github.com/LostPatrol/WaveCookerFPSOptimization/releases/latest)，在 [MintCat](https://www.mintcat.work/docs/) 中作为本地模组添加并应用。
2. 切换档位需要启用 [Mod Hub](https://mod.io/g/drg/m/mod-hub)。在空间站按默认键 **H**，打开 **Wave Cooker FPS Optimization → 档位**。
3. 选择后，下一次地形命中即使用新档位，设置自动保存。默认使用**均衡**档，未安装 Mod Hub 时也可运行。

| 档位 | 地形命中特效 |
| --- | --- |
| 0 · 原版 | 原版特效 |
| 1 · 均衡 | 移除烟雾 |
| 2 · 性能 | 进一步移除动态灯光 |
| 3 · 性能+ | 进一步减少灰烬和火花 |
| 4 · 极致帧率 | 只保留短促的命中火花 |
| 5 · 我是核显 | 移除全部地形命中特效 |

![Mod Hub 六档设置滑杆](docs/images/mod-hub-zh.png)

[构建说明](docs/build.md) · [MIT 许可](LICENSE)
