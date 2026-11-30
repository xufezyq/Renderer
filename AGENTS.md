# FortuneRenderer 仓库工作约定

## 项目与验证

渲染器源码位于 `source/`，XML 场景位于 `scenes/`，测试位于 `tests/`。历史截图、图集清单和复现文件位于 `docs/rendering-history/`。

Windows 使用 Visual Studio 2026 和 CMake。首次配置可运行 `build.bat`。修改渲染代码后，使用与配置时相同的 CMake 构建 Debug，再运行 `ctest --test-dir build -C Debug --output-on-failure`。更新图集时运行 `python docs/rendering-history/reproduction/verify_gallery.py`，校验截图尺寸、哈希和页面链接。

## 渲染流程图

修改渲染行为或模块之间的数据流时，在同一次提交中更新 [渲染流程图](docs/rendering-flow/README.md) 中受影响的 Mermaid 图和说明。新增模块图时将其加入总览导航，并检查图形预览与源码链接。

## 提交说明格式

新提交遵循 [Conventional Commits 1.0.0](https://www.conventionalcommits.org/zh-hans/v1.0.0/)。

- 标题使用 `type(scope): 简要说明`。`type` 必填，使用小写英文。`scope` 可选，使用受影响模块的小写名称，例如 `brdf`、`dust2` 或 `rendering-flow`。省略范围时写作 `type: 简要说明`。
- 类型按主要改动选择。`feat` 用于新增功能，`fix` 用于修复缺陷，`perf` 用于性能优化，`refactor` 用于保持行为的代码重构，`docs` 用于文档，`test` 用于测试，`build` 用于构建与依赖，`ci` 用于持续集成，`style` 用于纯格式调整，`chore` 用于其他维护，`revert` 用于回退。
- 标题用一行简洁中文写明具体动作和对象，保留模块名、场景名和代码标识符的原文，句末省略标点。
- 改动原因或影响范围需要说明时，在标题后空一行写正文。存在不兼容变更时，在冒号前加 `!`，并在末尾另起一段写 `BREAKING CHANGE: …`，说明影响及迁移方式。

示例

- `feat(brdf): 添加导体菲涅尔镜面反射`
- `fix(dust2): 修复镜面球与中央平台相交`
- `docs: 规范提交说明格式`

## 自动提交与推送

- 每次任务产生仓库修改或更新后，完成相关验证，检查差异，自动暂存本次任务涉及的文件并按上述格式提交。
- 提交后立即执行 `git push` 推送到当前分支的上游。新分支首次推送使用 `git push -u origin HEAD`。这项操作已获授权，无需每次询问。
- 推送完成后核对远端分支与本地提交号，并在任务回复中报告结果。遇到推送冲突时先获取远端更新，保留双方改动并重新验证后再推送。
- 用户在具体任务中指定暂缓提交、推送或指定目标分支时，按该次指示执行。
