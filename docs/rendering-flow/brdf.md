# BRDF 在直接光照和间接反弹中的作用

[返回渲染总览](README.md)

```mermaid
flowchart TD
    A["相机射线，初始权重为 1"] --> Mirror["沿确定的镜面方向追踪，每次乘 BRDF × 入射余弦"]
    Mirror -->|到达漫反射表面 A| B["① 在 A 调用 directRadiance，用累计镜面权重乘以直接光照"]
    Mirror -->|未到达| Black["样本返回黑色"]
    B --> C{"开启间接采样？"}
    C -->|否| D["返回加权直接光照"]
    C -->|是| E["在 A 开始一条路径，继承累计镜面权重"]
    E --> Kind{"材质的 IsSpecular() 返回 true？"}
    Kind -->|是| Reflect["沿镜面方向追踪，权重乘以菲涅尔反射率"]
    Reflect -->|到达漫反射表面| Kind
    Reflect -->|未到达| J
    Kind -->|否| I["后续命中点调用 ①，累加路径权重 × 该点直接光照"]
    I --> F["按余弦加权在当前表面的半球采样方向"]
    F --> G["② 求当前表面的 BRDF，路径权重乘以 π × BRDF"]
    G --> H{"路径存活且射线命中下一表面？"}
    H -->|是| Kind
    H -->|否| J{"还有待采样路径？"}
    J -->|是| E
    J -->|否| K["返回加权直接光照 + 各路径间接贡献的平均值"]
```

**① 在已知光源方向上求值。** `directRadiance` 把指向光源的 `light_direction` 和指回上一顶点的 `view_direction` 交给漫反射材质。每盏可见灯逐通道贡献 `BRDF × Li × max(dot(N, L), 0)`。[光源与阴影流程](lighting.md) · [directRadiance 实现](../../source/Renderer.cpp)

**② 在采样方向上求值。** `GetRadiance` 先选出反弹方向，再调用 `material.BRDF(hit.normal, direction, view)`。方向密度为 `cos(θ) / π`，一次反弹的权重 `BRDF × cos(θ) / pdf` 因此化为 `π × BRDF`。Lambert 正面的 BRDF 是 `albedo / π`，所以这一步等价于让路径的每个颜色通道乘以该表面的反照率。[材质接口](../../source/Material.h) · [Lambert 实现](../../source/Material.cpp) · [GetRadiance 实现](../../source/Renderer.cpp)

**镜面方向求值。** 命中镜面时跳过直接光照，用 `reflect(-view, normal)` 得到朝向入射光的方向，再把该方向和 `view` 传给镜面材质的 `BRDF()`。乘上入射余弦后，路径权重正好乘以菲涅尔反射率 `F`。相机射线和漫反射后的射线都走这条分支，每段最多连续反射 64 次。[材质实现](../../source/Material.cpp) · [GetRadiance 实现](../../source/Renderer.cpp)

**材质的折射能力。** 电介质镜面的 `IsSpecular()` 和 `IsRefractable()` 都返回真，导体镜面只支持镜面反射，Lambert 两项都返回假。电介质的 `BTDF(normal, incoming, outgoing)` 以外法线区分玻璃和空气。在理想折射方向上，辐亮度传输系数为 `(1 − F) × (n_view / n_other)² / |N · incoming|`，全反射或方向不匹配时为零。当前渲染流程使用 `IsSpecular()` 选择反射路径，折射求值在材质层提供。[材质接口](../../source/Material.h) · [BTDF 实现](../../source/Material.cpp)

当 `m_indirectSamples` 或 `m_rouletteStartBounce` 为零时，仍然追踪相机射线的镜面反射。启用漫反射间接采样时，从指定的漫反射次数开始使用俄罗斯轮盘。将路径权重的最大 RGB 分量限制到 0.05 至 0.95 作为存活概率，存活路径的权重再除以这个概率。

例如，相机射线命中白球，反弹射线命中受灯光照射的红墙。红墙在 ① 中给出朝白球反射的红光，白球在 ② 中给出的权重决定这份红光对相机的贡献。[Cornell Box 色溢场景](../../scenes/cornell_box_color_bleeding.xml)
