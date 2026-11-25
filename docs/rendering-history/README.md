# FortuneRenderer 阶段成果截图

13 张截图按学习顺序排列：单独三角形 → 单独球体 → 多图元 → 场景 → 光照 → 材质；画面分辨率均为 800×450。打开 index.html 可放大并用方向键切换；overview.png 是演进总览。

| 顺序 | 日期 | 提交 | 阶段 | 场景 |
| --- | --- | --- | --- | --- |
| 01 | 基础阶段（重建） | `4f776dd` | [单独三角形（重建）](01_triangle_preview.png) | `(hardcoded)` |
| 02 | 2026-09-19 | `a55b77f` | [球体求交与法线着色](02_a55b77f_default.png) | `(hardcoded)` |
| 03 | 2026-09-19 | `4f776dd` | [三角形、球体与圆盘](03_4f776dd_default.png) | `(hardcoded)` |
| 04 | 2026-09-20 | `a89e207` | [XML 场景与物体变换](04_a89e207_scene.png) | `scene.xml` |
| 05 | 2026-09-20 | `4771f30` | [康奈尔盒：同布局几何预览](05_4771f30_cornell_box.png) | `cornell_box_matched.xml` |
| 06 | 2026-09-20 | `2d841c1` | [Dust2：场景搭建](06_2d841c1_dust2.png) | `dust2.xml` |
| 07 | 2026-09-20 | `2d841c1` | [Dust2：OBJ 模型](07_2d841c1_dust2_model.png) | `dust2_model.xml` |
| 08 | 2026-09-20 | `2d841c1` | [Dust2：法线着色（同视角）](08_2d841c1_dust2_normals_matched.png) | `dust2_matched_normals.xml` |
| 09 | 2026-09-26 | `19edd65` | [光源系统与阴影](09_19edd65_cornell_box.png) | `cornell_box.xml` |
| 10 | 2026-09-27 | `b0a2d2b` | [多光源：康奈尔盒](10_b0a2d2b_cornell_box_all.png) | `scenes/cornell_box_all.xml` |
| 11 | 2026-09-27 | `b0a2d2b` | [多光源：Dust2](11_b0a2d2b_dust2_model_all.png) | `scenes/dust2_model_all.xml` |
| 12 | 2026-11-23 | `8454c34` | [材质与直接光照：康奈尔盒](12_8454c34_cornell_box.png) | `scenes/cornell_box.xml` |
| 13 | 2026-11-23 | `8454c34` | [材质与直接光照：Dust2](13_8454c34_dust2_model.png) | `scenes/dust2_model.xml` |

## 新增图片

第 01 张是独立三角形教学重建；第 08 张是 Dust2 同视角法线着色。Dust2 的相机参数、全部模型顶点及物体变换与多光源版已核对一致。对比图：dust2-comparison.png。

## 康奈尔盒修复

原历史版本对所有三角形使用相同的固定颜色，导致墙体、地板与箱体连成大块纯色。第 05 张采用后面光源阶段 19edd65 的房间、两个球体和相机布局，移除光源，以法线颜色及黑色背景展示几何阶段；这不是原提交未经修改的输出，已在标题和清单中标注。原图：[查看修复前](originals/04_4771f30_cornell_box.png)，补丁：[查看着色修复](reproduction/4771f30-matched-preview.patch)。

## 历史与复现说明

- 没有单独三角形的历史提交；它首次出现在 4f776dd，与球体、圆盘一起显示。本图集按用户要求从独立三角形重建预览开始，再展示球体历史截图。
- d0a9f3e 保持相同图元场景并重构管理方式；构建、文档和清理提交未单独列图。
- 所有截图基于各提交 source/ 和 XML。第 05 张按用户要求统一为后面光源阶段的房间、双球及相机布局，并采用法线调试着色与黑色背景；保留 4771f30 的 SSAA。它是重建预览，非原提交未经修改的截图；第 01 张为独立三角形重建，第 08 张统一为多光源 Dust2 的模型与相机；其他阶段未改动。
- 在主仓库 build/history-capture/ 中解出历史文件，以独立 CMake 项目编译 Release。MiniFB 与 GLM 在这些提交间没有变化，故共用仓库依赖。此方法避开历史工程中缺失的测试文件。第 05 张着色修正补丁保存在 reproduction/4771f30-matched-preview.patch。
- 各版本通过原有命令行传入 800 450 及相应场景路径，保留各提交原有 SSAA 设置。早期球体原默认 800×600，为便于比较改用其原生支持的 800×450 参数。
- 等标题显示 Render time 后截图；无完成计时的早期球体版本等待 4 秒再截图，并人工检查完成画面。
- windows/ 保存带边框与标题的原始窗口截图。目录中的阶段 PNG 仅裁去窗口边框，未调整颜色、曝光或渲染内容。overview.png 对这些图片等比例缩小并添加文字。
- 光源阶段为辐照度显示；最新材质阶段乘 Lambert BRDF，亮度变化是实际渲染结果，未人为补亮。当前没有纹理及间接光。
- manifest.json 包含完整提交号、场景路径、实际运行命令、窗口标题和阶段 PNG SHA-256。
- 未切换分支，也未修改当前 source/、scenes/。图集永久保存于 docs/rendering-history/；历史预览源码及编译结果位于已忽略的 build/ 下。

## 文件

- index.html：离线可用的逐张图集。
- overview.png：整张演进总览。
- 01_…png 至 13_…png：阶段画面。
- windows/：原始窗口截图。
- manifest.json：可核对的截图清单。
