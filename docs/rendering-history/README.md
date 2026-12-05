# FortuneRenderer 阶段成果截图

21 张原生 1920×1080 截图，按图元、场景、光源、材质和间接光照排列。

[离线图集](index.html) · [总览](overview.png) · [红蓝墙光照对比](color-bleeding-comparison.png) · [Dust2 新材质光照对比](dust2-materials-comparison.png) · [康奈尔盒阶段对比](cornell-comparison.png) · [Dust2 同机位对比](dust2-comparison.png)

| 顺序 | 日期 | 渲染器版本 | 阶段 | 场景 |
| --- | --- | --- | --- | --- |
| 01 | 基础阶段（重建） | `4f776dd` | [单独三角形（重建）](01_triangle_preview.png) | `(hardcoded)` |
| 02 | 2026-09-19 | `a55b77f` | [球体求交与法线着色](02_a55b77f_default.png) | `(hardcoded)` |
| 03 | 2026-09-19 | `4f776dd` | [三角形、球体与圆盘](03_4f776dd_default.png) | `(hardcoded)` |
| 04 | 2026-09-20 | `a89e207` | [XML 场景与物体变换](04_a89e207_scene.png) | `scene.xml` |
| 05 | 2026-09-20 | `4771f30` | [康奈尔盒：几何预览（同布局重建）](05_4771f30_cornell_box.png) | `cornell_box_matched.xml` |
| 06 | 2026-09-20 | `2d841c1` | [Dust2：场景搭建](06_2d841c1_dust2.png) | `dust2.xml` |
| 07 | 2026-09-20 | `2d841c1` | [Dust2：OBJ 模型](07_2d841c1_dust2_model.png) | `dust2_model.xml` |
| 08 | 2026-09-20 | `2d841c1` | [Dust2：法线着色（同视角）](08_2d841c1_dust2_normals_matched.png) | `dust2_matched_normals.xml` |
| 09 | 2026-09-26 | `19edd65` | [光源系统与阴影（同布局重建）](09_19edd65_cornell_box.png) | `cornell_box_19edd65_matched.xml` |
| 10 | 2026-09-27 | `b0a2d2b` | [多光源：康奈尔盒（同布局重建）](10_b0a2d2b_cornell_box_all.png) | `cornell_box_b0a2d2b_matched.xml` |
| 11 | 2026-09-27 | `b0a2d2b` | [多光源：Dust2（重新布光）](11_b0a2d2b_dust2_model_all.png) | `dust2_model_b0a2d2b_relit.xml` |
| 12 | 2026-11-23 | `8454c34` | [材质与直接光照：康奈尔盒（同布局重建）](12_8454c34_cornell_box.png) | `cornell_box_color_bleeding.xml` |
| 13 | 2026-11-23 | `8454c34` | [材质与直接光照：Dust2](13_8454c34_dust2_model.png) | `scenes/dust2_model.xml` |
| 14 | 2026-11-29 | `74a083f` | [红蓝墙 · 直接光照](14_color_bleeding_direct.png) | `scenes/cornell_box_color_bleeding.xml` |
| 15 | 2026-11-29 | `74a083f` | [红蓝墙 · 间接光照（俄罗斯轮盘）](15_color_bleeding_indirect.png) | `scenes/cornell_box_color_bleeding.xml` |
| 16 | 2026-11-29 | `731379c` | [Dust2 · 新材质与直接光照](16_dust2_materials_direct.png) | `scenes/dust2_model.xml` |
| 17 | 2026-11-29 | `731379c` | [Dust2 · 新材质与间接光照](17_dust2_materials_indirect.png) | `scenes/dust2_model.xml` |
| 18 | 2026-11-30 | `4ab5314` | [康奈尔盒 · 双球导体镜面](18_cornell_box_metal.png) | `scenes/cornell_box_metal.xml` |
| 19 | 2026-11-30 | `4c3cc39` | [Dust2 · 悬浮镜面球](19_dust2_model_mirror.png) | `scenes/dust2_model_mirror.xml` |
| 20 | 2026-12-05 | `c33b320` | [康奈尔盒 · 双玻璃球](20_cornell_box_glass.png) | `scenes/cornell_box_glass.xml` |
| 21 | 2026-12-05 | `2e3a57e` | [Dust2 · 悬浮玻璃球](21_dust2_model_glass.png) | `scenes/dust2_model_glass.xml` |

## 场景与复现

- 第 01 张以 4f776dd 重建独立三角形。第 08 张使用与多光源 Dust2 相同的模型、相机和物体变换。
- 第 05、09、10、12 张使用参考图的房间、相机和落地双球。第 05 张使用法线调试着色与黑色背景，第 09–11 张沿用各阶段的灯光类型，重新设置灯位、方向、色温倾向与强度。第 12 张用历史 Lambert 渲染器载入红蓝墙场景。
- 第 14、15 张使用红蓝墙双球场景和 4×4 SSAA。第 16、17 张使用七种 Lambert 材质的 Dust2 街景和 4×4 SSAA。每组共用相机、光源、材质和 sRGB 显示转换。第 14、16 张仅计算直接光，第 15、17 张包含直接光与间接光。
- 第 18 张是康奈尔盒的银色、铜色导体镜面球。第 19 张展示同机位 Dust2 街景中，悬浮在中央高平台前部上空的银色导体镜面球。两张均使用 2×2 SSAA 和每条相机射线 64 条漫反射间接路径。
- 第 20、21 张是折射率 1.52 的玻璃球，与第 18、19 张分别共用机位和灯光。两张均直接截取 1920×1080 渲染区，康奈尔盒使用 4×4 SSAA，Dust2 使用 2×2 SSAA。
- 复现时按清单在 source/main.cpp 设定 ssaa_samples_per_axis、indirect_samples 和 roulette_start_bounce。编译 Release 后传入 1920 1080 和对应的场景文件路径。
- 第 16、17、19、21 张 Dust2 截图使用临时的 Embree 空间索引筛选候选三角形。图元命中判断、BRDF、阴影和俄罗斯轮盘均由本仓库实现。小图与逐三角形求交的渲染结果逐像素核对。
- 历史提交源码以 Release 编译，命令行传入 1920 1080 及场景路径。保留对应版本的 SSAA。第 02 张没有完成计时，等待画面稳定后采集，其余阶段在窗口报告渲染完成后采集。
- windows/ 存放第 01–19 张带标题栏的原始窗口截图，对应的阶段画面仅裁去窗口边框。originals/ 保存此前归档的原尺寸对照资料。
- manifest.json 记录场景、运行命令、渲染尺寸、窗口标题和图像 SHA-256。reproduction/ 保存适配旧版的场景与预览补丁。运行 generate_gallery.py 可从阶段画面重新生成图集与对比图。
