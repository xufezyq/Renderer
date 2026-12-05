#include "Material.h"
#include "Scene.h"
#include "SceneObject.h"
#include "Sphere.h"

#include <cassert>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

namespace
{
    class SceneXmlFile
    {
    public:
        SceneXmlFile()
            : path(std::filesystem::temp_directory_path() /
                   ("FortuneMaterialTests_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".xml"))
        {}

        ~SceneXmlFile()
        {
            std::error_code error;
            std::filesystem::remove(path, error);
        }

        void Write(const std::string& xml) const
        {
            std::ofstream file(path);
            if (!(file << xml))
                throw std::runtime_error("Unable to write material test scene");
        }

        const std::filesystem::path path;
    };

    void assert_color_near(const Color& actual, const Color& expected)
    {
        assert(std::fabs(actual.r - expected.r) < 1.0e-6f);
        assert(std::fabs(actual.g - expected.g) < 1.0e-6f);
        assert(std::fabs(actual.b - expected.b) < 1.0e-6f);
    }

    void test_dielectric_btdf()
    {
        const glm::vec3 normal(0.0f, 1.0f, 0.0f);
        const DielectricMirrorMaterial glass(1.5f);
        const Material& material = glass;
        assert(material.IsSpecular() && material.IsRefractable());
        const auto check = [&](const glm::vec3& incoming, const glm::vec3& outgoing, float expected)
        {
            assert_color_near(material.BTDF(normal, incoming, outgoing), Color{expected, expected, expected});
        };

        // 垂直入射时 F = 0.04，进出玻璃使用互为倒数的折射率比。
        check(-normal, normal, 0.96f / 2.25f);
        check(normal, -normal, 0.96f * 2.25f);

        // 布儒斯特角：两侧的正切分别为 3/2 和 2/3，F_p = 0，F_s = (5/13)^2。
        const glm::vec3 air = glm::normalize(glm::vec3(3.0f, 2.0f, 0.0f));
        const glm::vec3 inside = glm::normalize(glm::vec3(-2.0f, -3.0f, 0.0f));
        const float transmission = 1.0f - 25.0f / 338.0f;
        check(inside, air, transmission / (2.25f * std::abs(inside.y)));
        check(air, inside, transmission * 2.25f / air.y);
        check(-air, air, 0.0f);  // 偏离折射方向
        check(normal, normal, 0.0f);
        check(glm::vec3(1.0f, 0.0f, 0.0f), -normal, 0.0f);
        check(normal, glm::normalize(glm::vec3(1.0f, -1.0f, 0.0f)), 0.0f);  // 玻璃内 45°，全反射

        const glm::vec3 internal_view = glm::normalize(glm::vec3(1.0f, -1.0f, 0.0f));
        const glm::vec3 reflected = glm::reflect(-internal_view, normal);
        glm::vec3 transmitted;
        Color weight;
        assert(!glass.Refract(normal, internal_view, transmitted, weight));
        const float total_reflection = 1.0f / std::abs(reflected.y);
        assert_color_near(glass.BRDF(normal, reflected, internal_view),
                          Color{total_reflection, total_reflection, total_reflection});

        const float straight = 1.0f / air.y;
        assert_color_near(DielectricMirrorMaterial(1.0f).BTDF(normal, -air, air), Color{straight, straight, straight});
        const LambertMaterial diffuse;
        assert(!diffuse.IsSpecular() && !diffuse.IsRefractable());
        assert_color_near(diffuse.BTDF(normal, -normal, normal), Color{});
        const ConductorMirrorMaterial metal(Color{1, 1, 1}, Color{2, 2, 2});
        assert(metal.IsSpecular() && !metal.IsRefractable());
        assert_color_near(metal.BTDF(normal, -normal, normal), Color{});
    }

    void test_scene_material_lifetime()
    {
        Scene scene;
        auto material = scene.CreateMaterial<LambertMaterial>("orange", Color{0.5f, 0.25f, 0.0f});
        std::weak_ptr<const Material> lifetime = material;
        assert(scene.GetMaterials().size() == 1);
        assert(scene.GetMaterials().at("orange").get() == material.get());
        assert(scene.GetMaterial("orange") == material);
        assert(scene.GetMaterial("missing") == nullptr);
        assert(scene.GetMaterials().size() == 1);

        // 重复名称不能覆盖原有实例，空名称也不能注册。
        for (const char* invalid_name : {"orange", ""})
        {
            bool rejected_name = false;
            try
            {
                scene.CreateMaterial<LambertMaterial>(invalid_name);
            }
            catch (const std::invalid_argument&)
            {
                rejected_name = true;
            }
            assert(rejected_name);
            assert(scene.GetMaterials().size() == 1);
            assert(scene.GetMaterial("orange") == material);
        }

        // 调用者释放引用后，场景仍持有材质。
        material.reset();
        assert(!lifetime.expired());

        auto shared = scene.GetMaterial("orange");
        Scene other_scene;
        auto other_material = other_scene.CreateMaterial<LambertMaterial>("orange", Color{});
        assert(other_scene.GetMaterial("orange") != shared);
        assert(other_scene.GetMaterial("orange") == other_material);
        assert(scene.GetMaterials().size() == 1);
        assert(scene.GetMaterial("orange") == shared);

        SceneObject* object = scene.CreateSceneObject(glm::vec3(0.0f), glm::vec3(0.0f), 1.0f);
        object->SetMaterial(shared);
        lifetime = shared;
        shared.reset();
        assert(!lifetime.expired());
        const glm::vec3 up(0.0f, 1.0f, 0.0f);
        const float inverse_pi = 1.0f / std::acos(-1.0f);
        assert_color_near(object->GetMaterial().BRDF(up, up, up), Color{0.5f * inverse_pi, 0.25f * inverse_pi, 0.0f});
        object->SetMaterial(std::make_shared<LambertMaterial>());
        // 即使物体改用另一材质，场景的 map 仍保留原材质。
        assert(!lifetime.expired());

        // 构造失败不能向场景注册无效材质。
        bool rejected_invalid = false;
        try
        {
            scene.CreateMaterial<LambertMaterial>("invalid", Color{2.0f, 0.0f, 0.0f});
        }
        catch (const std::invalid_argument&)
        {
            rejected_invalid = true;
        }
        assert(rejected_invalid);
        assert(scene.GetMaterials().size() == 1);
        assert(scene.GetMaterial("invalid") == nullptr);

        std::weak_ptr<const Material> reload_lifetime = scene.CreateMaterial<LambertMaterial>("reload");
        bool failed_load = false;
        try
        {
            scene.LoadSceneFromXML("");
        }
        catch (const std::runtime_error&)
        {
            failed_load = true;
        }
        assert(failed_load);
        assert(scene.GetMaterials().size() == 2);
        assert(!lifetime.expired());
        assert(!reload_lifetime.expired());

        scene.LoadSceneFromXML("scenes/scene.xml");
        assert(scene.GetMaterial("white") != nullptr);
        assert(scene.GetMaterial("orange") == nullptr);
        assert(scene.GetMaterial("reload") == nullptr);
        assert(lifetime.expired());
        assert(reload_lifetime.expired());

        std::shared_ptr<LambertMaterial> external;
        std::weak_ptr<const Material> scene_owned;
        std::weak_ptr<const Material> bound_lifetime;
        {
            Scene temporary_scene;
            external = temporary_scene.CreateMaterial<LambertMaterial>("external");
            lifetime = external;
            scene_owned = temporary_scene.CreateMaterial<LambertMaterial>("scene_owned");
            auto bound = temporary_scene.CreateMaterial<LambertMaterial>("bound");
            temporary_scene.CreateSceneObject(glm::vec3(0.0f), glm::vec3(0.0f), 1.0f)->SetMaterial(bound);
            // 物体与场景一起销毁，不会延长材质生命周期。
            bound_lifetime = bound;
            bound.reset();
            assert(!bound_lifetime.expired());
        }
        assert(scene_owned.expired());
        assert(bound_lifetime.expired());
        assert(!lifetime.expired());
        external.reset();
        assert(lifetime.expired());
    }

    void test_scene_material_xml()
    {
        SceneXmlFile file;
        // 材质可以放在物体之后，同名引用必须绑定同一个实例。
        file.Write(R"(<scene version="2">
            <objects>
                <object position="-2 0 3" material="paint"><sphere radius="0.5" /></object>
                <object position="0 0 3" material="paint"><sphere radius="0.5" /></object>
                <object position="2 0 3"><sphere radius="0.5" /></object>
            </objects>
            <materials>
                <material name="paint" type="lambert" albedo="0.6 0.2 0.1" />
            </materials>
        </scene>)");
        Scene scene;
        scene.LoadSceneFromXML(file.path.string());
        const auto paint = scene.GetMaterial("paint");
        const auto* lambert = dynamic_cast<const LambertMaterial*>(paint.get());
        assert(lambert != nullptr);
        assert_color_near(lambert->GetAlbedo(), Color{0.6f, 0.2f, 0.1f});
        assert(scene.GetMaterials().size() == 1);

        for (float x : {-2.0f, 0.0f, 2.0f})
        {
            Intersection intersection{};
            const bool hit = scene.Intersect(Ray{glm::vec3(x, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)}, intersection);
            assert(hit);
            const Material& bound = intersection.primitive->GetSceneObject()->GetMaterial();
            if (x < 2.0f)
                assert(&bound == paint.get());
            else
            {
                const auto* default_material = dynamic_cast<const LambertMaterial*>(&bound);
                assert(default_material != nullptr);
                assert_color_near(default_material->GetAlbedo(), Color{1.0f, 1.0f, 1.0f});
            }
        }

        for (const char* invalid_xml : {
            R"(<scene><materials /><materials /></scene>)",
            R"(<scene><materials><unknown /></materials></scene>)",
            R"(<scene><materials><material name="paint" type="unknown" albedo="1 1 1" /></materials></scene>)",
            R"(<scene><materials><material name="bad" type="conductor_mirror" eta="1 1 1" /></materials></scene>)",
            R"(<scene><materials><material name="bad" type="conductor_mirror" eta="1 1 1" k="1 -1 1" /></materials></scene>)",
            R"(<scene><materials><material type="lambert" albedo="1 1 1" /></materials></scene>)",
            R"(<scene><materials><material name="" type="lambert" albedo="1 1 1" /></materials></scene>)",
            R"(<scene><materials><material name="paint" albedo="1 1 1" /></materials></scene>)",
            R"(<scene><materials><material name="paint" type="lambert" /></materials></scene>)",
            R"(<scene><materials><material name="paint" type="lambert" albedo="-0.1 0 0" /></materials></scene>)",
            R"(<scene><materials><material name="paint" type="lambert" albedo="0 1.1 0" /></materials></scene>)",
            R"(<scene><materials><material name="paint" type="lambert" albedo="nan 0 0" /></materials></scene>)",
            R"(<scene><materials><material name="paint" type="lambert" albedo="1 1" /></materials></scene>)",
            R"(<scene><materials><material name="paint" type="lambert" albedo="1 1 1 1" /></materials></scene>)",
            R"(<scene><materials><material name="paint" type="lambert" albedo="1 1 1"><sphere /></material></materials></scene>)",
            R"(<scene><materials><material name="paint" type="lambert" albedo="1 1 1" /><material name="paint" type="lambert" albedo="0 0 0" /></materials></scene>)",
            R"(<scene><object material="missing"><sphere radius="1" /></object></scene>)",
            R"(<scene><object material=""><sphere radius="1" /></object></scene>)"})
        {
            file.Write(invalid_xml);
            bool rejected = false;
            try
            {
                scene.LoadSceneFromXML(file.path.string());
            }
            catch (const std::runtime_error&)
            {
                rejected = true;
            }
            assert(rejected);
            // 失败时保留原来的材质绑定和几何体。
            assert(scene.GetMaterial("paint") == paint);
            assert(scene.GetMaterials().size() == 1);
            Intersection intersection{};
            const bool hit = scene.Intersect(Ray{glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, 1.0f)}, intersection);
            assert(hit);
            assert(&intersection.primitive->GetSceneObject()->GetMaterial() == paint.get());
        }

        // 旧版直接写在 scene 下且不含材质的物体仍可加载。
        file.Write(R"(<scene><object position="0 0 3"><sphere radius="1" /></object></scene>)");
        scene.LoadSceneFromXML(file.path.string());
        assert(scene.GetMaterials().empty());
        assert(scene.GetMaterial("paint") == nullptr);
        assert_color_near(lambert->GetAlbedo(), Color{0.6f, 0.2f, 0.1f});
    }

    void test_bundled_material_scenes()
    {
        for (const char* name : {"scene.xml", "cornell_box.xml", "cornell_box_all.xml",
                                 "cornell_box_directional.xml", "cornell_box_point.xml", "cornell_box_spot.xml",
                                 "dust2.xml", "dust2_model.xml", "dust2_model_all.xml",
                                 "dust2_model_directional.xml", "dust2_model_point.xml", "dust2_model_spot.xml"})
        {
            Scene scene;
            scene.LoadSceneFromXML(std::string("scenes/") + name);
            assert(!scene.GetMaterials().empty());
        }
    }
}

int main()
{
    test_dielectric_btdf();
    test_scene_material_lifetime();
    test_scene_material_xml();
    test_bundled_material_scenes();
    const glm::vec3 normal(0.0f, 1.0f, 0.0f);
    const glm::vec3 oblique = glm::normalize(glm::vec3(1.0f, 1.0f, 0.0f));
    const float pi = std::acos(-1.0f);
    const LambertMaterial red(Color{0.8f, 0.2f, 0.0f});
    const Material& material = red;
    const Color expected{0.8f / pi, 0.2f / pi, 0.0f};

    assert_color_near(red.GetAlbedo(), Color{0.8f, 0.2f, 0.0f});
    assert_color_near(material.BRDF(normal, normal, normal), expected);
    // Lambert BRDF 不包含余弦项，也不随同一半球内的观察方向变化。
    assert_color_near(material.BRDF(normal, oblique, normal), expected);
    assert_color_near(material.BRDF(normal, normal, oblique), expected);
    assert_color_near(material.BRDF(normal, -normal, normal), Color{});
    assert_color_near(material.BRDF(normal, normal, -normal), Color{});
    assert_color_near(material.BRDF(normal, glm::vec3(1.0f, 0.0f, 0.0f), normal), Color{});
    assert_color_near(LambertMaterial(Color{}).BRDF(normal, normal, normal), Color{});

    // 数值积分验证半球反射能量等于反照率，且不会超过入射能量。
    Color reflected{};
    constexpr int samples = 256;
    for (int i = 0; i < samples; ++i)
    {
        const float cosine = (static_cast<float>(i) + 0.5f) / samples;
        const glm::vec3 incoming(std::sqrt(1.0f - cosine * cosine), cosine, 0.0f);
        const Color brdf = material.BRDF(normal, incoming, normal);
        const float weight = cosine * 2.0f * pi / samples;
        reflected.r += brdf.r * weight;
        reflected.g += brdf.g * weight;
        reflected.b += brdf.b * weight;
    }
    assert_color_near(reflected, red.GetAlbedo());

    for (const Color invalid : {Color{-0.1f, 0.0f, 0.0f}, Color{0.0f, 1.1f, 0.0f},
                               Color{0.0f, 0.0f, std::numeric_limits<float>::infinity()},
                               Color{std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f}})
    {
        bool rejected = false;
        try
        {
            const LambertMaterial invalid_material(invalid);
        }
        catch (const std::invalid_argument&)
        {
            rejected = true;
        }
        assert(rejected);
    }

    SceneObject first(glm::vec3(0.0f, 0.0f, 3.0f), glm::vec3(0.0f), 1.0f);
    SceneObject second(glm::vec3(0.0f), glm::vec3(0.0f), 1.0f);
    assert_color_near(first.GetMaterial().BRDF(normal, normal, normal), Color{1.0f / pi, 1.0f / pi, 1.0f / pi});

    auto shared_material = std::make_shared<LambertMaterial>(Color{0.8f, 0.2f, 0.0f});
    first.SetMaterial(shared_material);
    second.SetMaterial(shared_material);
    shared_material.reset();
    assert(&first.GetMaterial() == &second.GetMaterial());
    assert_color_near(first.GetMaterial().BRDF(normal, normal, normal), expected);

    bool rejected_null = false;
    try
    {
        first.SetMaterial(nullptr);
    }
    catch (const std::invalid_argument&)
    {
        rejected_null = true;
    }
    assert(rejected_null);
    assert(&first.GetMaterial() == &second.GetMaterial());

    first.CreatePrimitive<Sphere>(1.0f);
    Intersection intersection{};
    assert(first.Intersect(Ray{glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, 1.0f)}, intersection));
    assert(&intersection.primitive->GetSceneObject()->GetMaterial() == &first.GetMaterial());
    return 0;
}
