# 《从零打造渲染器》空项目模板

Windows 需要安装 Visual Studio 2026 及其 C++ 和 CMake 组件；Linux/Mac 需要安装 CMake。

- Windows系统：
运行 **build.bat**，在 `build/FortuneRenderer.slnx` 打开 Visual Studio 2026 工程。脚本会使用 VS2026 自带的 CMake，重新生成旧版本 Visual Studio 的构建缓存。

- Linux/Mac系统：
运行**build.sh**，会自动构建和编译项目，然后在build目录下即可找到编译好的可执行文件。

## 渲染流程图

从总览可以追踪一个像素从相机射线到窗口的完整流程，也可以直接查看 BRDF 的两个调用点。[渲染器总览与模块图](docs/rendering-flow/README.md) · [BRDF 与路径反弹](docs/rendering-flow/brdf.md)

## 材质类

`source/Material.h` 定义了 `Material` 基类和 `LambertMaterial` 漫反射材质。具体材质类定义 BRDF 算法，创建的对象是保存反照率等参数的材质实例。`LambertMaterial` 使用线性 RGB 反照率，分量范围为 `[0, 1]`，在表面正面的半球内返回 `albedo / π`。

每个 `SceneObject` 默认使用白色 Lambert 材质，也可以让多个物体共享实例：

```cpp
auto red = std::make_shared<LambertMaterial>(Color{0.8f, 0.05f, 0.05f});
object->SetMaterial(red);
other_object->SetMaterial(red);

const Color brdf = object->GetMaterial().BRDF(normal, light_direction, view_direction);
```

也可以由 `Scene` 创建和管理材质：

```cpp
auto red = scene.CreateMaterial<LambertMaterial>("red", Color{0.8f, 0.05f, 0.05f});
object->SetMaterial(scene.GetMaterial("red"));
```

材质使用 `std::map<std::string, std::shared_ptr<const Material>>` 按名称保存，`GetMaterials()` 返回该映射。创建时名称不能为空或重复，否则抛出 `std::invalid_argument`。`GetMaterial(name)` 在名称不存在时返回 `nullptr`。材质由智能指针自动管理：场景销毁或成功重新加载时释放场景的引用，加载失败时保留原有材质。物体和外部共享指针仍可继续使用材质，最后一个持有者释放时才实际析构。

BRDF 的三个向量必须是同一坐标空间内的单位向量，光照方向和观察方向均从表面向外。BRDF 不包含光照亮度和余弦项；计算单个光源的出射辐射亮度时，应逐通道计算 `BRDF * Li * max(dot(N, L), 0)`。

渲染器使用 `GetRadiance` 计算表面朝相机方向反射的辐射亮度。计算直接光照时，对每个可见光源逐通道累加 `BRDF(N, L, V) * Li * max(dot(N, L), 0)`，其中 `V` 是射线方向的反方向并归一化，`Li` 已包含光源的距离与锥角衰减。

在 `source/main.cpp` 中可设置间接光路径数 `indirect_samples`（默认 64）和首次应用俄罗斯轮盘的漫反射反弹序号 `roulette_start_bounce`（默认 4）。任一项设为 0 时关闭漫反射间接采样。首次漫反射反弹在单位圆盘的等面积圆环内分层采样，后续从整个圆盘采样。投影到半球后的方向密度为 `cos(theta) / π`，每次漫反射反弹的权重为 `π * BRDF`。

默认前 3 次漫反射反弹直接采样。从第 4 次起，每次将累计路径权重的最大 RGB 分量限制到 `[0.05, 0.95]`，作为继续追踪的概率 `p`。存活路径的各通道权重除以 `p`，以保持反射光贡献的期望值。

导体镜面沿反射方向追踪，电介质玻璃按菲涅尔权重贡献反射和折射。相机路径在前两个有双向贡献的界面分别追踪两条分支，更深的界面和漫反射后的玻璃命中采样一条分支。关闭漫反射间接采样时仍可透过玻璃观察背景。每段最多连续追踪 64 个镜面或折射界面。[镜面与折射路径](docs/rendering-flow/brdf.md) · [玻璃球场景](scenes/refraction.xml)

## XML 场景

仓库中的场景 XML 统一放在 `scenes/` 目录。运行时从构建目录传入 `scenes/文件名.xml`。

场景按材质、相机、光源、物体分组。下面是点光源和球体的示例：

```xml
<scene version="2">
    <materials>
        <material name="red" type="lambert" albedo="0.8 0.05 0.05" />
    </materials>
    <camera position="0 0 0" forward="0 0 1" fov="60" />
    <lights>
        <point
            position="0 1.5 4.1"
            intensity="2 2 2"
            constant="1"
            linear="0.1"
            quadratic="0.05" />
    </lights>
    <objects>
        <object material="red" position="0 0 3">
            <sphere radius="0.7" />
        </object>
    </objects>
</scene>
```

`<materials>` 中每个 `<material>` 必须提供唯一且非空的 `name` 和材质 `type`。`lambert` 需要线性 RGB `albedo`，每个分量位于 `[0, 1]`。`glass` 需要有限正数 `ior`，表示玻璃相对于外部空气的折射率。`conductor_mirror` 需要 RGB 折射率实部 `eta` 和消光系数 `k`，各分量分别要求大于零和大于等于零。物体通过 `material="名称"` 引用材质，同名引用共享实例。省略该属性时使用默认白色 Lambert 材质。材质定义可以放在物体之后。未知类型、重复名称、无效参数或不存在的材质引用会使加载失败，并保留原场景。

`<lights>` 还支持 `<directional direction="..." radiance="..." />` 和 `<spot>`；聚光灯使用 `direction`、`position`、`intensity`、`inner_angle`、`outer_angle` 以及三个具名衰减系数。`constant`、`linear`、`quadratic` 分别是距离衰减公式中的常数项、距离项、距离平方项。物体的 `position`、`euler`、`scale` 可省略，默认值分别为 `0 0 0`、`0 0 0`、`1`。旧版直接写在 `<scene>` 下的物体、光源和相机属性仍可加载。

渲染器从交点向光源发出阴影射线，跳过被几何体遮挡的光源，再将其余光源的衰减后颜色乘以材质 BRDF 和入射角余弦并相加。Lambert 材质使用单面反射，光源或观察方向位于表面背面时不贡献反射光。SSAA 在线性空间对辐射亮度进行平均。写入显示缓冲时，渲染器将颜色通道截断到 `[0, 1]`，再转换为 8 位 sRGB 颜色。

默认以 1920×1080 渲染红蓝墙康奈尔盒子，两个球体都使用折射率 1.52 的透明玻璃。[默认玻璃场景](scenes/cornell_box_glass.xml) · [双玻璃球截图](docs/rendering-history/20_cornell_box_glass.png) · [金属镜面场景](scenes/cornell_box_metal.xml) · [漫反射色溢场景](scenes/cornell_box_color_bleeding.xml)

```powershell
.\build\Release\FortuneRenderer.exe 640 360 scenes/cornell_box_glass.xml
```

仓库还提供了一个简化的 Dust2 风格场景，构建后可以直接加载：

```powershell
FortuneRenderer.exe scenes/dust2.xml
```

街景模型 `dust2_model.xml` 使用七种 Lambert 材质。赤陶和蓝灰抹灰墙区分了两排建筑，浅灰泥与石灰岩构成其余墙面，坡道、木箱和漆面金属构件分别绑定独立材质。可在同机位的[直接光照与间接光照对照图](docs/rendering-history/dust2-materials-comparison.png)中查看暗部的反射光。

镜面版沿用同一机位，银色导体镜面球悬浮在中央高平台前部上空。[Dust2 镜面场景](scenes/dust2_model_mirror.xml) · [Dust2 镜面截图](docs/rendering-history/19_dust2_model_mirror.png) · [Cornell Box 镜面截图](docs/rendering-history/18_cornell_box_metal.png)

玻璃版将同一位置的球设为折射率 1.52 的透明玻璃，可对照球内街景与球面倒影。[Dust2 玻璃球场景](scenes/dust2_model_glass.xml) · [玻璃球截图](docs/rendering-history/21_dust2_model_glass.png)

```powershell
FortuneRenderer.exe scenes/dust2_model.xml
```

## 光源截图对比

`scenes/` 提供两组独立的 XML 场景。每组四个文件共用相机与几何体，`all` 版使用另外三个单灯版的同一组光源参数。构建后这些文件会复制到可执行文件目录的 `scenes/` 子目录；运行时传入相对路径即可切换场景，并保持窗口尺寸一致截图。

| 场景 | 全部光源 | 仅平行光 | 仅点光源 | 仅聚光灯 |
| --- | --- | --- | --- | --- |
| Cornell box | `scenes/cornell_box_all.xml` | `scenes/cornell_box_directional.xml` | `scenes/cornell_box_point.xml` | `scenes/cornell_box_spot.xml` |
| Dust2 模型 | `scenes/dust2_model_all.xml` | `scenes/dust2_model_directional.xml` | `scenes/dust2_model_point.xml` | `scenes/dust2_model_spot.xml` |

例如：`FortuneRenderer.exe scenes/dust2_model_spot.xml`。平行光使用偏暖的颜色，点光源偏冷，聚光灯偏暖，便于在合并图中辨认各自的照明区域。Cornell 的点光位于左侧球体前方，聚光灯从右上方照向右侧球体与地面；Dust2 的点光在相机前方形成局部亮区，聚光灯照向道路中央。每组的 `all` 版与三个单灯版使用完全相同的对应光源参数，相机和几何体也一致；`scenes/cornell_box.xml` 与 `scenes/dust2_model.xml` 的光源配置分别与各自的 `all` 版一致。

简化场景 `dust2.xml` 使用三角形和球体搭建了 T 出生点、Mid 双门、A Long、A Short、B Tunnel 以及 A/B 点位。它是用于验证 XML 场景组织和射线求交的 blockout，使用统一的沙色漫反射材质，不包含纹理或完整的游戏地图细节。

Dust2 的 `<camera>` 元素设置了高空全景视角；可以调整 `position`、`forward` 和 `fov` 改变观察角度。没有 `<camera>` 的场景使用默认的原点摄像机。

OBJ 转换工具位于 `tools/Convert-ObjToScene.ps1`，它会把 OBJ 面自动三角化并生成 XML，同时创建和绑定默认灰色 Lambert 材质；当前版本不导入 OBJ 原有材质和纹理。

当前提供的 OBJ 模型是左右镜像的，转换时使用 `-MirrorX` 修正了 X 轴并同步修正三角形绕序。
