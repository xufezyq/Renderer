#include "Renderer.h"
#include "RenderTiming.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

#include <MiniFB.h>
#include <glm/gtc/constants.hpp>

namespace
{
    bool IsMirror(const Intersection& hit)
    {
        const Material& material = hit.primitive->GetSceneObject()->GetMaterial();
        return dynamic_cast<const DielectricMirrorMaterial*>(&material) != nullptr ||
               dynamic_cast<const ConductorMirrorMaterial*>(&material) != nullptr;
    }

    glm::mat3 HemisphereFrame(const glm::vec3& normal)
    {
        const glm::vec3 axis = std::abs(normal.z) < 0.999f ? glm::vec3(0, 0, 1) : glm::vec3(1, 0, 0);
        const glm::vec3 tangent = glm::normalize(glm::cross(axis, normal));
        return glm::mat3(tangent, glm::cross(normal, tangent), normal);
    }

    std::uint8_t ToSrgbByte(float value)
    {
        const float linear = std::clamp(value, 0.0f, 1.0f);
        const float srgb = linear <= 0.0031308f
            ? 12.92f * linear
            : 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
        return static_cast<std::uint8_t>(srgb * 255.0f + 0.5f);
    }

    std::uint32_t PackColor(const Color& color)
    {
        return (0xFFu << 24) |
               (static_cast<std::uint32_t>(ToSrgbByte(color.r)) << 16) |
               (static_cast<std::uint32_t>(ToSrgbByte(color.g)) << 8) |
               static_cast<std::uint32_t>(ToSrgbByte(color.b));
    }
}

Renderer::Renderer(unsigned width, unsigned height, bool enable_ssaa, unsigned samples_per_axis,
                   const std::string& scene_file_path, unsigned indirect_samples, unsigned roulette_start_bounce)
    : m_scene(),
      m_enableSsaa(enable_ssaa),
      m_samplesPerAxis(samples_per_axis),
      m_indirectSamples(indirect_samples),
      m_rouletteStartBounce(roulette_start_bounce),
      m_viewportWidth(width),
      m_viewportHeight(height),
      m_displayBuffer(static_cast<std::size_t>(width) * height),
      m_renderBuffer(static_cast<std::size_t>(width) * height)
{
    if (width == 0 || height == 0)
        throw std::invalid_argument("Renderer dimensions must be greater than zero");
    if (samples_per_axis == 0)
        throw std::invalid_argument("SSAA samples per axis must be greater than zero");

    m_scene.LoadSceneFromXML(scene_file_path);

    const SceneCameraSettings& camera_settings = m_scene.GetCameraSettings();
    m_camera.Initialize(camera_settings.position, camera_settings.forward, camera_settings.up, camera_settings.verticalFov, 0.1f, 1000.0f, width, height);
}

Color Renderer::RednerPixel(int x, int y) const
{
    std::minstd_rand rng;
    if (m_indirectSamples != 0 && m_rouletteStartBounce != 0)
    {
        std::seed_seq seed{static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)};
        rng.seed(seed);
    }

    if (!m_enableSsaa)
    {
        return renderSample(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, rng);
    }

    const float samples_per_axis = static_cast<float>(m_samplesPerAxis);
    const float sample_scale = 1.0f / samples_per_axis;
    const float sample_weight = 1.0f / (samples_per_axis * samples_per_axis);

    Color accumulated_color{};
    for (unsigned sample_y = 0; sample_y < m_samplesPerAxis; ++sample_y)
    {
        for (unsigned sample_x = 0; sample_x < m_samplesPerAxis; ++sample_x)
        {
            const float offset_x = (static_cast<float>(sample_x) + 0.5f) * sample_scale;
            const float offset_y = (static_cast<float>(sample_y) + 0.5f) * sample_scale;
            const Color sample_color = renderSample(static_cast<float>(x) + offset_x, static_cast<float>(y) + offset_y, rng);

            accumulated_color.r += sample_color.r * sample_weight;
            accumulated_color.g += sample_color.g * sample_weight;
            accumulated_color.b += sample_color.b * sample_weight;
        }
    }

    return accumulated_color;
}

Color Renderer::GetRadiance(const Ray& ray) const
{
    std::minstd_rand rng;
    return GetRadiance(ray, rng);
}

Color Renderer::directRadiance(const Intersection& intersection, const glm::vec3& view_direction) const
{
    const Material& material = intersection.primitive->GetSceneObject()->GetMaterial();
    Color outgoing_radiance{};
    for (const std::unique_ptr<Light>& light : m_scene.GetLights())
    {
        glm::vec3 source_pos(0.0f);
        const Color radiance = light->GetRadiance(intersection.position, source_pos);
        if (radiance.r == 0.0f && radiance.g == 0.0f && radiance.b == 0.0f)
            continue;

        glm::vec3 light_direction(0.0f);
        float distance_to_light = std::numeric_limits<float>::infinity();

        if (const auto* directional = dynamic_cast<const DirectionalLight*>(light.get()))
        {
            // 平行光的光源位置位于无穷远处，直接使用光线方向的反方向。
            light_direction = -directional->GetDirection();
        }
        else
        {
            const glm::vec3 to_light = source_pos - intersection.position;
            distance_to_light = glm::length(to_light);
            if (distance_to_light == 0.0f)
                continue;
            light_direction = to_light / distance_to_light;
        }

        const float cosine = std::max(0.0f, glm::dot(intersection.normal, light_direction));
        if (cosine == 0.0f)
            continue;

        const Color brdf = material.BRDF(intersection.normal, light_direction, view_direction);
        if (brdf.r == 0.0f && brdf.g == 0.0f && brdf.b == 0.0f)
            continue;

        // 阴影射线只检查交点到光源之间的几何体；平行光检查到无穷远处。
        Ray shadow_ray{intersection.position, light_direction};
        shadow_ray.minT = 0.001f;
        shadow_ray.maxT = distance_to_light;
        Intersection blocker{};
        if (m_scene.Intersect(shadow_ray, blocker))
            continue;

        // Lo = sum(可见光源的 BRDF * Li * max(dot(N, L), 0))。
        outgoing_radiance.r += brdf.r * radiance.r * cosine;
        outgoing_radiance.g += brdf.g * radiance.g * cosine;
        outgoing_radiance.b += brdf.b * radiance.b * cosine;
    }

    return outgoing_radiance;
}

bool Renderer::followMirrorReflections(Intersection& hit, glm::vec3& view, glm::vec3& throughput) const
{
    // 相对的镜面可能形成闭合路径。
    constexpr unsigned max_mirror_bounces = 64;
    for (unsigned bounce = 0; bounce < max_mirror_bounces; ++bounce)
    {
        const glm::vec3 incoming = glm::normalize(glm::reflect(-view, hit.normal));
        const float cosine = std::max(0.0f, glm::dot(hit.normal, incoming));
        const Material& material = hit.primitive->GetSceneObject()->GetMaterial();
        const Color brdf = material.BRDF(hit.normal, incoming, view);
        // 镜面 BRDF 返回 F / cos(theta_i)，乘入射余弦后就是反射率。
        throughput *= glm::vec3(brdf.r, brdf.g, brdf.b) * cosine;

        if (throughput == glm::vec3(0.0f) || !m_scene.Intersect(Ray{hit.position, incoming}, hit))
            return false;
        view = -incoming;
        if (!IsMirror(hit))
            return true;
    }
    return false;
}

Color Renderer::GetRadiance(const Ray& ray, std::minstd_rand& rng) const
{
    Intersection first_hit{};
    if (!m_scene.Intersect(ray, first_hit))
        return {};

    glm::vec3 first_view = glm::normalize(-ray.direction);
    glm::vec3 first_weight(1.0f);
    Color outgoing{};

    // 直接光照：漫反射表面求该点的灯光贡献，镜面把求值点移到反射射线命中的漫反射表面。
    if (IsMirror(first_hit))
    {
        if (!followMirrorReflections(first_hit, first_view, first_weight))
            return {};
        const Color reflected = directRadiance(first_hit, first_view);
        outgoing = Color{first_weight.r * reflected.r, first_weight.g * reflected.g, first_weight.b * reflected.b};
    }
    else
    {
        outgoing = directRadiance(first_hit, first_view);
    }

    // 间接光照：对漫反射方向做蒙特卡洛采样，沿途镜面只追踪唯一的反射方向。
    if (m_indirectSamples == 0 || m_rouletteStartBounce == 0)
        return outgoing;

    const glm::mat3 first_frame = HemisphereFrame(first_hit.normal);
    const float inverse_samples = 1.0f / static_cast<float>(m_indirectSamples);
    std::uniform_real_distribution<float> uniform(0.0f, 1.0f);
    glm::dvec3 indirect_sum(0.0);
    for (unsigned i = 0; i < m_indirectSamples; ++i)
    {
        Intersection hit = first_hit;
        glm::vec3 view = first_view;
        glm::mat3 frame = first_frame;
        glm::vec3 throughput = first_weight;
        unsigned guaranteed_bounces = m_rouletteStartBounce - 1;
        bool first_diffuse_bounce = true;
        while (true)
        {
            if (IsMirror(hit))
            {
                // 镜面间接光照：沿确定的反射方向追踪，权重乘以菲涅尔反射率。
                if (!followMirrorReflections(hit, view, throughput))
                    break;
            }
            else
            {
                // 路径起点的直接光照已在上面计算。后续命中点的灯光贡献计入间接光照。
                if (!first_diffuse_bounce)
                {
                    const Color direct = directRadiance(hit, view);
                    indirect_sum += glm::dvec3(throughput * glm::vec3(direct.r, direct.g, direct.b));
                    frame = HemisphereFrame(hit.normal);
                }

                // 漫反射间接光照：首次按圆盘面积分层，后续从整个圆盘采样。
                const float disk_sample = uniform(rng);
                const float radius_squared = first_diffuse_bounce
                    ? (static_cast<float>(i) + disk_sample) * inverse_samples
                    : disk_sample;
                first_diffuse_bounce = false;
                const float phi = glm::two_pi<float>() * uniform(rng);
                const float radius = std::sqrt(radius_squared);
                const float height = std::sqrt(std::max(0.0f, 1.0f - radius_squared));
                const glm::vec3 direction = frame * glm::vec3(radius * std::cos(phi), radius * std::sin(phi), height);
                const Material& material = hit.primitive->GetSceneObject()->GetMaterial();
                const Color brdf = material.BRDF(hit.normal, direction, view);
                // 余弦加权采样使每段的 BRDF * cos(theta) / pdf 等于 pi * BRDF。
                throughput *= glm::pi<float>() * glm::vec3(brdf.r, brdf.g, brdf.b);
                const float max_weight = std::max({throughput.r, throughput.g, throughput.b});
                if (max_weight == 0.0f)
                    break;

                if (guaranteed_bounces > 0)
                    --guaranteed_bounces;
                else
                {
                    const float survival = std::clamp(max_weight, 0.05f, 0.95f);
                    if (uniform(rng) >= survival)
                        break;
                    throughput /= survival;
                }

                const Ray bounce_ray{hit.position, direction};
                if (!m_scene.Intersect(bounce_ray, hit))
                    break;
                view = glm::normalize(-direction);
            }
        }
    }

    const glm::vec3 indirect(indirect_sum / static_cast<double>(m_indirectSamples));
    outgoing.r += indirect.r;
    outgoing.g += indirect.g;
    outgoing.b += indirect.b;
    return outgoing;
}

Color Renderer::renderSample(float x, float y, std::minstd_rand& rng) const
{
    // 生成一条从摄像机出发并穿过当前像素的世界空间射线。
    return GetRadiance(m_camera.GetRay(x, y), rng);
}

void Renderer::renderWorker()
{
    const std::size_t pixelCount = m_renderBuffer.size();
    while (!m_stopRendering.load())
    {
        const std::size_t index = m_nextPixel.fetch_add(1);
        if (index >= pixelCount)
            return;

        const unsigned x = static_cast<unsigned>(index % m_viewportWidth);
        const unsigned y = static_cast<unsigned>(index / m_viewportWidth);
        const Color color = RednerPixel(static_cast<int>(x), static_cast<int>(y));
        if (m_stopRendering.load())
            return;

        std::lock_guard<std::mutex> lock(m_bufferMutex);
        m_renderBuffer[index] = PackColor(color);
        m_completedPixels.push_back(index);
    }
}

int Renderer::run()
{
    mfb_window* window = mfb_open_ex("FortuneRenderer - Rendering...", m_viewportWidth, m_viewportHeight, MFB_WF_RESIZABLE);
    if (window == nullptr)
        return 0;

    const auto render_start_time = std::chrono::steady_clock::now();
	const unsigned availableThreads = std::thread::hardware_concurrency() - 2; // 留出两个线程用于系统和窗口管理
    const std::size_t workerCount = std::min<std::size_t>(availableThreads == 0 ? 1 : availableThreads, m_renderBuffer.size());
    std::vector<std::thread> renderThreads;
    renderThreads.reserve(workerCount);
    try
    {
        for (std::size_t i = 0; i < workerCount; ++i)
            renderThreads.emplace_back(&Renderer::renderWorker, this);
    }
    catch (...)
    {
        m_stopRendering.store(true);
        for (auto& thread : renderThreads)
            thread.join();
        mfb_close(window);
        throw;
    }

    mfb_update_state state = MFB_STATE_OK;
    std::vector<std::size_t> completedPixels;
    std::size_t displayed_pixel_count = 0;
    bool render_time_displayed = false;

    do
    {
        {
            std::lock_guard<std::mutex> lock(m_bufferMutex);
            completedPixels.swap(m_completedPixels);
        }
        displayed_pixel_count += completedPixels.size();
        for (const std::size_t index : completedPixels)
            m_displayBuffer[index] = m_renderBuffer[index];
        completedPixels.clear();

        state = mfb_update_ex(window, m_displayBuffer.data(), m_viewportWidth, m_viewportHeight);
        if (state != MFB_STATE_OK)
            break;

        if (!render_time_displayed && displayed_pixel_count >= m_displayBuffer.size())
        {
            const auto render_end_time = std::chrono::steady_clock::now();
            const double elapsed_milliseconds =
                std::chrono::duration<double, std::milli>(render_end_time - render_start_time).count();
            const std::string title = FormatRenderTime(elapsed_milliseconds);
            mfb_set_title(window, title.c_str());
            render_time_displayed = true;
        }
    } while (mfb_wait_sync(window));

    m_stopRendering.store(true);
    for (auto& thread : renderThreads)
        thread.join();
    mfb_close(window);
    return 0;
}
