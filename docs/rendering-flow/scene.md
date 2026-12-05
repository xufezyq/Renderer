# 场景加载

[返回渲染总览](README.md)

```mermaid
flowchart TD
    File["Scene::LoadSceneFromXML 读取文件"] --> Parse["XmlParser 解析元素树，校验 scene 根节点和版本"]
    Parse --> Materials["按 type 创建 Lambert、导体镜面或玻璃，加入命名材质表"]
    Materials --> Read["读取相机设置，遍历其余场景元素"]
    Read --> Camera["相机位置、朝向、上向量和垂直视场角"]
    Read --> Light["LoadLight 创建平行光、点光或聚光灯"]
    Read --> Obj["LoadObject 创建带变换的 SceneObject"]
    Obj --> Mat["按名称绑定材质，省略时沿用默认白色 Lambert"]
    Mat --> Prim["在物体中创建球、圆盘或三角形"]
    Camera --> Commit["全部解析成功后，替换当前场景的数据"]
    Light --> Commit
    Prim --> Commit
```

玻璃使用 `<material name="clear_glass" type="glass" ior="1.5" />`，`ior` 是相对于空气的正折射率。物体通过 `material="clear_glass"` 引用该材质。[玻璃球示例](../../scenes/refraction.xml)

材质先于物体加载，所以 XML 中的物体可以引用写在后面的材质定义。物体保存共享材质引用，每个图元都归属于一个物体。射线命中图元后，着色代码就能通过 `primitive → GetSceneObject() → GetMaterial()` 找到该表面的材质。解析期间出错会抛出异常，原场景仍可使用。[场景加载实现](../../source/Scene.cpp) · [物体与图元](../../source/SceneObject.h) · [双球镜面场景](../../scenes/cornell_box_metal.xml)
