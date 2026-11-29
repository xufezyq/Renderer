# FortuneRenderer 仓库工作约定

## 项目与验证

渲染器源码位于 `source/`，XML 场景位于 `scenes/`，测试位于 `tests/`。历史截图、图集清单和复现文件位于 `docs/rendering-history/`。

Windows 使用 Visual Studio 2026 和 CMake。首次配置可运行 `build.bat`。修改渲染代码后，使用与配置时相同的 CMake 构建 Debug，再运行 `ctest --test-dir build -C Debug --output-on-failure`。更新图集时运行 `python docs/rendering-history/reproduction/verify_gallery.py`，校验截图尺寸、哈希和页面链接。

## 渲染流程图

修改渲染行为或模块之间的数据流时，在同一次提交中更新 [渲染流程图](docs/rendering-flow/README.md) 中受影响的 Mermaid 图和说明。新增模块图时将其加入总览导航，并检查图形预览与源码链接。

## 自动提交与推送

- 每次任务产生仓库修改或更新后，完成相关验证，检查差异，自动暂存本次任务涉及的文件并提交，提交说明写明具体改动。
- 提交后立即执行 `git push` 推送到当前分支的上游。新分支首次推送使用 `git push -u origin HEAD`。这项操作已获授权，无需每次询问。
- 推送完成后核对远端分支与本地提交号，并在任务回复中报告结果。遇到推送冲突时先获取远端更新，保留双方改动并重新验证后再推送。
- 用户在具体任务中指定暂缓提交、推送或指定目标分支时，按该次指示执行。
