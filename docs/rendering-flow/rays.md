# 相机采样与场景求交

[返回渲染总览](README.md)

## 从像素到射线

```mermaid
flowchart TD
    Pixel["RednerPixel 接收像素坐标"] --> SSAA{"启用 SSAA？"}
    SSAA -->|否| Center["取像素中心"]
    SSAA -->|是| Grid["划分 N × N 子格，各取中心"]
    Center --> Sample["每个采样点调用 renderSample"]
    Grid --> Sample
    Sample --> Unproject["Camera::GetRay 用组合矩阵的逆把屏幕点变换到近裁剪面"]
    Unproject --> Ray["从相机位置出发，朝世界空间采样点发射单位方向射线"]
    Ray --> Trace["GetRadiance 返回该样本的线性 RGB"]
    Trace --> Average["对该像素的所有样本等权平均"]
```

`RednerPixel` 是源码中的函数拼写。SSAA 从同一相机位置向像素内的不同采样点发射射线。间接采样在每条相机射线命中表面后选择多个反弹方向。两个平均发生在不同层级。[像素采样](../../source/Renderer.cpp) · [相机初始化与反投影](../../source/Camera.cpp)

## 从射线到最近交点

```mermaid
flowchart TD
    Scene["Scene::Intersect 遍历物体"] --> Local["SceneObject::Intersect 将射线变换到物体局部空间"]
    Local --> Each["遍历该物体的图元，按实际类型求交"]
    Each --> Sphere["球：解二次方程，取射线范围内最近的根"]
    Each --> Disk["圆盘：与局部 z=0 平面求交，再检查半径"]
    Each --> Triangle["三角形：检查重心坐标和射线参数 t"]
    Sphere --> ObjectHit["取物体内最近的有效交点"]
    Disk --> ObjectHit
    Triangle --> ObjectHit
    ObjectHit --> World["若命中，位置变回世界空间，法线用逆转置变换并归一化"]
    World --> Closest["场景在所有命中的物体中选最小 t"]
    Closest --> Result["返回 Intersection；全部未命中则返回 false"]
```

变换到局部空间时保留方向向量的长度变化以及射线的 `minT`、`maxT`，所以各物体返回的参数 `t` 可以直接比较。相机射线、反弹射线和阴影射线共用这套求交逻辑。[Ray](../../source/Ray.h) · [场景最近交点](../../source/Scene.cpp) · [物体局部变换](../../source/SceneObject.cpp) · [球](../../source/Sphere.cpp) · [圆盘](../../source/Disk.cpp) · [三角形](../../source/Triangle.cpp)
