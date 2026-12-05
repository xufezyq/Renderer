# 光源、BRDF 与阴影

[返回渲染总览](README.md) · [查看 BRDF 在整条路径中的位置](brdf.md)

`shadeDiffuse` 在漫反射命中点调用 `directRadiance`。到达该点之前的镜面反射和玻璃折射权重都计入最终亮度。下图中的直线阴影检测把玻璃也视为遮挡物。

```mermaid
flowchart TD
    Begin["directRadiance 从命中图元取得材质，累加器置零"] --> Next{"还有光源？"}
    Next -->|否| Done["返回直接出射辐射亮度"]
    Next -->|是| Light["Light::GetRadiance 计算该灯在命中点的入射辐射亮度 Li"]
    Light -->|Li 为零| Next
    Light -->|Li 非零| Dir["确定指向灯的方向 L 和阴影射线的最大距离"]
    Dir --> Eval["检查入射余弦，再求材质 BRDF"]
    Eval -->|零贡献| Next
    Eval -->|有贡献| Shadow{"朝灯发射的射线被遮挡？"}
    Shadow -->|是| Next
    Shadow -->|否| Add["逐 RGB 通道累加 BRDF × Li × cosθ"]
    Add --> Next
```

| 光源 | 命中点处的光照 | 阴影检测的终点 |
| --- | --- | --- |
| 平行光 | 使用给定辐射亮度，朝光方向为光线传播方向的反方向 | 无穷远 |
| 点光源 | 强度乘以距离衰减 | 光源位置 |
| 聚光灯 | 强度乘以距离衰减和光锥角度衰减 | 光源位置 |

距离衰减为 `1 / (constant + linear × d + quadratic × d²)`。聚光灯在外锥之外没有贡献。求和时，只要入射光为零、入射余弦为零、BRDF 为零或阴影射线被挡住，就跳过当前光源。[三类光源](../../source/Light.cpp) · [directRadiance 与阴影射线](../../source/Renderer.cpp)
