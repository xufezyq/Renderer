#include "Renderer.h"

#include <cassert>
#include <cmath>
#include <stdexcept>

namespace
{
    void assert_near(float actual, float expected, float tolerance = 1.0e-3f)
    {
        assert(std::fabs(actual - expected) < tolerance);
    }

    void assert_color_near(const Color& actual, const Color& expected)
    {
        assert_near(actual.r, expected.r);
        assert_near(actual.g, expected.g);
        assert_near(actual.b, expected.b);
    }
}

int main()
{
    const float inverse_pi = 1.0f / std::acos(-1.0f);
    const float white_brdf = 0.8f * inverse_pi;
    const Renderer renderer(800, 600, false);
    const Ray top_ray{glm::vec3(0.0f, 2.0f, 3.0f), glm::vec3(0.0f, -1.0f, 0.0f)};
    const float distance = std::sqrt(1.3f * 1.3f + 2.0f * 2.0f);
    const float point_attenuation = 1.0f / (1.0f + 0.5f * distance + 0.25f * distance * distance);
    const Color top_radiance = renderer.GetRadiance(top_ray);
    assert_color_near(top_radiance, Color{white_brdf * (2.0f + 4.0f * point_attenuation * 1.3f / distance), white_brdf * (2.0f + 2.0f * point_attenuation * 1.3f / distance), white_brdf * (2.0f + point_attenuation * 1.3f / distance)});

    const Ray bottom_ray{glm::vec3(0.0f, -2.0f, 3.0f), glm::vec3(0.0f, 1.0f, 0.0f)};
    const Color bottom_radiance = renderer.GetRadiance(bottom_ray);
    assert_color_near(bottom_radiance, Color{0.0f, 0.0f, 0.0f});

    const Ray front_ray{glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, 1.0f)};
    const Color front_radiance = renderer.GetRadiance(front_ray);
    const float spot_contribution = 3.0f / (1.0f + 0.2f * 2.3f + 0.1f * 2.3f * 2.3f);
    assert_color_near(front_radiance, Color{white_brdf * (4.0f * point_attenuation * 1.3f / distance + spot_contribution), white_brdf * (2.0f * point_attenuation * 1.3f / distance + spot_contribution), white_brdf * (point_attenuation * 1.3f / distance + spot_contribution)});

    const Ray miss_ray{glm::vec3(0.0f), glm::vec3(-1.0f, 0.0f, 0.0f)};
    assert_color_near(renderer.GetRadiance(miss_ray), Color{0.0f, 0.0f, 0.0f});

    Scene scene;
    scene.LoadSceneFromXML("scenes/scene.xml");
    Camera camera;
    const SceneCameraSettings& settings = scene.GetCameraSettings();
    camera.Initialize(settings.position, settings.forward, settings.up, settings.verticalFov, 0.1f, 1000.0f, 800, 600);
    const Color center_pixel = renderer.RednerPixel(400, 300);
    assert_color_near(center_pixel, renderer.GetRadiance(camera.GetRay(400.5f, 300.5f)));
    assert(center_pixel.r > 0.0f);

    const Renderer renderer_with_one_sample(800, 600, true, 1);
    assert_color_near(renderer_with_one_sample.RednerPixel(400, 300), center_pixel);

    const Renderer renderer_with_ssaa(800, 600, true, 2);
    Color expected_ssaa{};
    for (unsigned sample_y = 0; sample_y < 2; ++sample_y)
    {
        for (unsigned sample_x = 0; sample_x < 2; ++sample_x)
        {
            const Color sample = renderer.GetRadiance(camera.GetRay(400.0f + (static_cast<float>(sample_x) + 0.5f) * 0.5f, 300.0f + (static_cast<float>(sample_y) + 0.5f) * 0.5f));
            expected_ssaa.r += sample.r * 0.25f;
            expected_ssaa.g += sample.g * 0.25f;
            expected_ssaa.b += sample.b * 0.25f;
        }
    }
    assert_color_near(renderer_with_ssaa.RednerPixel(400, 300), expected_ssaa);

    const Color background = renderer.RednerPixel(0, 0);
    assert_color_near(background, Color{0.0f, 0.0f, 0.0f});

    const Renderer cornell_renderer(800, 600, true, 2, "scenes/cornell_box.xml");
    const Color cornell_center = cornell_renderer.RednerPixel(400, 300);
    assert(std::isfinite(cornell_center.r) && std::isfinite(cornell_center.g) && std::isfinite(cornell_center.b));
    assert(cornell_center.r > 0.0f || cornell_center.g > 0.0f || cornell_center.b > 0.0f);

    const Renderer metal_renderer(1, 1, false, 1, "scenes/cornell_box_metal.xml");
    const auto assert_mirror_sphere = [&metal_renderer](const glm::vec3& origin, const Color& reflectance)
    {
        // 垂直向下命中球顶，沿原路向上反射到天花板。
        const glm::vec3 up(0.0f, 1.0f, 0.0f);
        const Color ceiling = metal_renderer.GetRadiance(Ray{origin, up});
        assert(ceiling.r > 0.0f && ceiling.g > 0.0f && ceiling.b > 0.0f);
        assert_color_near(metal_renderer.GetRadiance(Ray{origin, -up}),
                          Color{ceiling.r * reflectance.r, ceiling.g * reflectance.g, ceiling.b * reflectance.b});
    };
    assert_mirror_sphere(glm::vec3(-0.86f, 0.5f, 4.43f), Color{0.96194f, 0.96194f, 0.96194f});
    assert_mirror_sphere(glm::vec3(0.91f, 0.5f, 3.55f), Color{0.92380f, 0.61580f, 0.50113f});

    const Renderer glass_renderer(1, 1, false, 1, "scenes/refraction.xml");
    const glm::vec3 forward(0.0f, 0.0f, 1.0f);
    // 光线从球轴右方射入。无玻璃时命中蓝墙，经过两个折射面后命中左侧红墙。
    const Color through_sphere = glass_renderer.GetRadiance(Ray{glm::vec3(0.4f, 0, 0), forward});
    const Color behind_sphere = glass_renderer.GetRadiance(Ray{glm::vec3(0.4f, 0, 5), forward});
    assert(behind_sphere.b > 0.5f && behind_sphere.r == 0.0f);
    assert(through_sphere.r > 0.5f && through_sphere.b < 0.1f);
    // 正入射时，前表面把镜头后的绿盘按 F=0.04 反射，同时透出球后的墙。
    const Color green_disk = glass_renderer.GetRadiance(Ray{glm::vec3(0.0f), -forward});
    const Color glass_center = glass_renderer.GetRadiance(front_ray);
    assert(glass_center.g >= green_disk.g * 0.0399f);
    assert(glass_center.r + glass_center.b >= behind_sphere.b * 0.96f * 0.96f - 1.0e-4f);

    const Renderer shadow_renderer(800, 600, false, 1, "ShadowScene.xml");
    const Ray shadowed_ray{glm::vec3(0.0f, 0.0f, 2.5f), glm::vec3(0.0f, 0.0f, 1.0f)};
    const Color shadowed_color = shadow_renderer.GetRadiance(shadowed_ray);
    assert_color_near(shadowed_color, Color{0.0f, 0.0f, 0.3f * inverse_pi});

    const Ray lit_ray{glm::vec3(0.8f, 0.0f, 2.5f), glm::vec3(0.0f, 0.0f, 1.0f)};
    const Color lit_color = shadow_renderer.GetRadiance(lit_ray);
    assert(lit_color.r > 0.0f && lit_color.g > 0.0f && lit_color.b > 0.0f);

    const Renderer directional_shadow_renderer(800, 600, false, 1, "DirectionalShadowScene.xml");
    const Ray blocked_directional_ray{glm::vec3(2.0f, 0.0f, 3.4f), glm::vec3(-1.0f, 0.0f, 0.0f)};
    assert_color_near(directional_shadow_renderer.GetRadiance(blocked_directional_ray), Color{0.0f, 0.0f, 0.0f});
    const Ray unblocked_directional_ray{glm::vec3(-2.0f, 0.0f, 3.4f), glm::vec3(1.0f, 0.0f, 0.0f)};
    assert_color_near(directional_shadow_renderer.GetRadiance(unblocked_directional_ray), Color{0.3f * inverse_pi, 0.3f * inverse_pi, 0.3f * inverse_pi});

    const Renderer direct_renderer(1, 1, false, 1, "DirectLightingScene.xml");
    // 球体正面的交点为 (0, 0, 2)：点光距离为 2，聚光距离为 4，余弦均为 1。
    const Color expected_direct{
        0.8f * inverse_pi * (8.0f + 4.0f / 5.0f + 6.0f / 7.0f),
        0.2f * inverse_pi * (4.0f + 2.0f / 5.0f + 3.0f / 7.0f),
        0.1f * inverse_pi * (2.0f + 1.0f / 5.0f + 2.0f / 7.0f)};
    assert_color_near(direct_renderer.GetRadiance(front_ray), expected_direct);
    assert_color_near(direct_renderer.RednerPixel(0, 0), expected_direct);
    assert(expected_direct.r > 1.0f); // 线性辐射亮度在显示前保留 HDR 值。
    assert_color_near(direct_renderer.GetRadiance(Ray{glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, 2.0f)}), expected_direct);

    const Ray black_ray{glm::vec3(4.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)};
    assert_color_near(direct_renderer.GetRadiance(black_ray), Color{});
    // 同一块单面圆盘：光源在正面，观察者在背面时不能看到反射光。
    const Ray front_disk_ray{glm::vec3(0.0f, 4.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)};
    const Ray back_disk_ray{glm::vec3(0.0f, 4.0f, 5.0f), glm::vec3(0.0f, 0.0f, -1.0f)};
    assert(direct_renderer.GetRadiance(front_disk_ray).r > 0.0f);
    assert_color_near(direct_renderer.GetRadiance(back_disk_ray), Color{});

    const Ray white_disk_ray{glm::vec3(0.0f, 0.0f, 0.5f), glm::vec3(0.0f, 0.0f, -1.0f)};
    const Renderer glass_direct(1, 1, false, 1, "RefractedIndirectScene.xml");
    const Ray matched_ray{glm::vec3(4.2f, 0, 0), forward};
    const Color matched_background = glass_direct.GetRadiance(Ray{glm::vec3(4.2f, 0, 1.5f), forward});
    assert(matched_background.r > 0.0f);
    assert_color_near(glass_direct.GetRadiance(matched_ray), matched_background);
    const glm::vec3 diagonal = glm::normalize(glm::vec3(1, 0, 1));
    const Color internal_target = glass_direct.GetRadiance(Ray{glm::vec3(2.5f, 0, 1), -forward});
    assert(internal_target.r > 0.1f);
    assert_color_near(glass_direct.GetRadiance(Ray{glm::vec3(2, 0, 1), diagonal}), internal_target);

    assert_color_near(glass_direct.GetRadiance(white_disk_ray), Color{});
    const Renderer glass_indirect(1, 1, false, 1, "RefractedIndirectScene.xml", 4096, 2);
    const Color through_slab = glass_indirect.GetRadiance(white_disk_ray);
    assert(through_slab.r > 0.005f && through_slab.g == 0.0f && through_slab.b == 0.0f);
    const Renderer indirect_disabled(1, 1, false, 1, "IndirectLightingScene.xml");
    assert_color_near(indirect_disabled.GetRadiance(white_disk_ray), Color{});
    const Renderer disabled_by_start_bounce(1, 1, false, 1, "IndirectLightingScene.xml", 64, 0);
    assert_color_near(disabled_by_start_bounce.GetRadiance(white_disk_ray), Color{});
    const Renderer indirect_enabled(1, 1, false, 1, "IndirectLightingScene.xml", 32768, 1);

    // 半径 R、距离 1 的圆盘所覆盖的方向，其余弦积分为 pi * R² / (1 + R²)。
    // 下式给出首次反弹的贡献。红盘再命中小白盘的概率小于 1%，
    // 额外往返的总贡献小于 0.001，容差同时覆盖轮盘采样的统计误差。
    const float expected_indirect = 0.8f * inverse_pi * (0.5f - 0.01f / 1.01f);
    const Color bounced = indirect_enabled.GetRadiance(white_disk_ray);
    assert_near(bounced.r, expected_indirect, 0.004f);
    assert(bounced.g == 0.0f && bounced.b == 0.0f);
    const Color bounced_pixel = indirect_enabled.RednerPixel(0, 0);
    assert_near(bounced_pixel.r, expected_indirect, 0.004f);
    assert(bounced_pixel.r == indirect_enabled.RednerPixel(0, 0).r);

    // 红盘中心至少需要两次反弹才能收到红光，即使从第一次反弹就启用轮盘。
    const Ray red_disk_ray{white_disk_ray.origin, -white_disk_ray.direction};
    const Color reflected_back = indirect_enabled.GetRadiance(red_disk_ray);
    assert(reflected_back.r > 0.0f);
    assert(reflected_back.g == 0.0f && reflected_back.b == 0.0f);

    // 在有明显多次反射的房间中，提前或延后启用轮盘应收敛到相同的 RGB 亮度。
    const Ray back_wall_ray{glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, 1.0f)};
    const Renderer early_roulette(1, 1, false, 1, "scenes/cornell_box.xml", 8192, 1);
    const Renderer late_roulette(1, 1, false, 1, "scenes/cornell_box.xml", 8192, 20);
    const Color early = early_roulette.GetRadiance(back_wall_ray);
    const Color late = late_roulette.GetRadiance(back_wall_ray);
    assert_near(early.r, late.r, 0.025f);
    assert_near(early.g, late.g, 0.025f);
    assert_near(early.b, late.b, 0.025f);

    const Renderer unlit_renderer(1, 1, false, 1, "scenes/dust2.xml");
    const Ray ground_ray{glm::vec3(0.0f, 0.0f, 10.0f), glm::vec3(0.0f, -1.0f, 0.0f)};
    assert_color_near(unlit_renderer.GetRadiance(ground_ray), Color{});

    bool rejected_zero_samples = false;
    try
    {
        const Renderer invalid_renderer(800, 600, true, 0);
        (void)invalid_renderer;
    }
    catch (const std::invalid_argument&)
    {
        rejected_zero_samples = true;
    }
    assert(rejected_zero_samples);

    return 0;
}
