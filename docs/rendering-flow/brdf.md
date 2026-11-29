# BRDF 在直接光照和间接反弹中的作用

[返回渲染总览](README.md)

```mermaid
flowchart TD
    A["相机射线，初始权重为 1"] --> T["traceThroughMirrors 沿镜面方向追踪，每次乘以菲涅尔反射率 F"]
    T -->|到达漫反射表面 A| B["① 在 A 调用 directRadiance，以累计镜面权重乘直接光照"]
    T -->|未到达| Z["样本返回黑色"]
    B --> C{"开启间接采样？"}
    C -->|否| D["返回加权直接光照"]
    C -->|是| E["从 A 开始一条路径，继承此前的镜面权重"]
    E --> F["按余弦加权在当前表面的半球采样方向"]
    F --> G["② 求当前表面的 BRDF，路径权重乘以 π × BRDF"]
    G --> H{"权重非零、通过轮盘且经零次或多次镜面反射到达下一漫反射表面？"}
    H -->|是| I["在新命中点再次执行 ①，把路径权重 × 该点直接光照累加到间接光"]
    I --> F
    H -->|否| J{"还有待采样路径？"}
    J -->|是| E
    J -->|否| K["返回加权直接光照 + 各路径间接贡献的平均值"]
```

**① 在已知光源方向上求值。** `directRadiance` 把指向光源的 `light_direction` 和指回上一顶点的 `view_direction` 交给漫反射材质。每盏可见灯逐通道贡献 `BRDF × Li × max(dot(N, L), 0)`。[光源与阴影流程](lighting.md) · [directRadiance 实现](../../source/Renderer.cpp)

**② 在采样方向上求值。** `GetRadiance` 先选出反弹方向，再调用 `material.BRDF(hit.normal, direction, view)`。方向密度为 `cos(θ) / π`，一次反弹的权重 `BRDF × cos(θ) / pdf` 因此化为 `π × BRDF`。Lambert 正面的 BRDF 是 `albedo / π`，所以这一步等价于让路径的每个颜色通道乘以该表面的反照率。[材质接口](../../source/Material.h) · [Lambert 实现](../../source/Material.cpp) · [GetRadiance 实现](../../source/Renderer.cpp)

**镜面反射。** 相机射线和漫反射采样射线共用 `traceThroughMirrors`。命中镜面正面时沿 `reflect(-view, normal)` 发出唯一的反射射线，权重逐通道乘以 `Fresnel(dot(normal, view))`。绝缘体使用标量折射率，导体使用 RGB 复折射率。每段最多追踪 64 次连续镜面反射；射线离开场景、遇到镜面背面、反射权重归零或超过此上限时，该段贡献为零。[镜面材质](../../source/Material.cpp) · [双球对照场景](../../scenes/cornell_box_mirrors.xml)

当 `m_indirectSamples` 或 `m_rouletteStartBounce` 为零时，相机射线仍追踪镜面倒影，在到达漫反射表面后只计算直接光照。启用间接采样时，从指定的漫反射反弹次数起使用俄罗斯轮盘。将累计权重的最大 RGB 分量限制到 0.05 至 0.95 作为存活概率，存活路径的权重再除以这个概率。

例如，相机射线命中白球，反弹射线命中受灯光照射的红墙。红墙在 ① 中给出朝白球反射的红光，白球在 ② 中给出的权重决定这份红光对相机的贡献。[Cornell Box 色溢场景](../../scenes/cornell_box_color_bleeding.xml)
