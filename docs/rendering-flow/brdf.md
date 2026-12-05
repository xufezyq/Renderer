# BRDF、BTDF 与路径反弹

[返回渲染总览](README.md)

```mermaid
flowchart TD
    A["相机射线，初始权重为 1"] --> Hit{"射线命中哪种表面？"}
    Hit -->|镜面或玻璃| Branches["材质给出反射与透射各自的方向和 RGB 权重"]
    Branches -->|透射权重为零| R["追踪反射方向，乘反射权重"]
    Branches -->|透射有贡献| Split{"还有分支预算且反射有贡献？"}
    Split -->|是| Both["分别追踪反射和折射，累加两支的贡献"]
    Split -->|否| One["追踪唯一方向，或采样一支并除以选择概率"]
    Both --> Hit
    One --> Hit
    R --> Hit
    Hit -->|未命中| Stop["此路径结束"]
    Hit -->|漫反射| D["累加路径权重 × directRadiance"]
    D --> E{"继续漫反射采样？"}
    E -->|否| Stop
    E -->|是| F["按余弦加权采样，权重乘 π × BRDF，按设置使用俄罗斯轮盘"]
    F -->|存活| I["沿新方向继续，后续镜面分支预算为零"]
    F -->|终止| Stop
    I --> Hit
```

**镜面分支。** `Material::GetSpecularBranches` 给出反射、透射两个分支的方向及可直接乘的 RGB 权重。反射方向为 `reflect(-view, N)`，其权重为 `BRDF × |N · R|`。导体按通道计算反射率，玻璃在内外两侧都能反射。全反射时透射权重为零。`TraceToDiffuse` 按这些权重选择和追踪射线。[材质求值](../../source/Material.cpp) · [路径追踪](../../source/Renderer.cpp)

**理想折射。** 电介质的 `Refract` 用斯涅尔定律生成折射方向 T，并直接给出 `BTDF × |N · T| = (1 − F) × (n_view / n_other)²`。材质的 `BTDF` 查询共用这次折射求值。追踪方向从相机指向场景，完整穿过玻璃球时，两次界面的折射率平方因子相消。场景约定几何外侧为空气、内侧为材质指定的介质。[材质接口](../../source/Material.h) · [双色墙与玻璃球场景](../../scenes/refraction.xml)

**分支和光照。** 从相机到第一个漫反射表面，每条路径的前两个可分支界面同时计算反射与透射。更深的界面和漫反射反弹后的界面按菲涅尔反射率随机选择一支，权重除以实际选择概率。每段最多连续经过 64 个镜面或折射界面。抵达漫反射表面后，`shadeDiffuse` 累加此分支的加权直接光，开启间接采样时再求多条漫反射路径贡献的平均值。[路径追踪](../../source/Renderer.cpp) · [光源与阴影](lighting.md)

**漫反射采样。** 每盏可见灯逐通道贡献 `BRDF × Li × max(dot(N, L), 0)`。漫反射反弹的方向密度为 `cos(θ) / π`，路径权重乘以 `π × BRDF`，对 Lambert 材质即为表面反照率。俄罗斯轮盘从配置的漫反射次数开始，存活概率限制在 0.05 到 0.95 之间，存活路径的权重再除以该概率。[Lambert 实现](../../source/Material.cpp) · [Cornell Box 色溢场景](../../scenes/cornell_box_color_bleeding.xml)
