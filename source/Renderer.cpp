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
                   const std::string& scene_file_path, unsigned indirect_samples, unsigned indirect_bounces)
    : m_scene(),
      m_enableSsaa(enable_ssaa),
      m_samplesPerAxis(samples_per_axis),
      m_indirectSamples(indirect_samples),
      m_indirectBounces(indirect_bounces),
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
    if (m_indirectSamples != 0 && m_indirectBounces != 0)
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
    return GetRadiance(ray, rng, m_indirectSamples, m_indirectBounces);
}

Color Renderer::GetRadiance(const Ray& ray, std::minstd_rand& rng, unsigned indirect_samples,
                            unsigned remaining_bounces) const
{
    Intersection intersection{};
    if (!m_scene.Intersect(ray, intersection))
        return Color{0.0f, 0.0f, 0.0f};

    const Material& material = intersection.primitive->GetSceneObject()->GetMaterial();
    const glm::vec3 view_direction = glm::normalize(-ray.direction);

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

    if (indirect_samples == 0 || remaining_bounces == 0)
        return outgoing_radiance;

    const glm::vec3& normal = intersection.normal;
    const glm::vec3 axis = std::abs(normal.z) < 0.999f ? glm::vec3(0, 0, 1) : glm::vec3(1, 0, 0);
    const glm::vec3 tangent = glm::normalize(glm::cross(axis, normal));
    const glm::vec3 bitangent = glm::cross(normal, tangent);
    const glm::mat3 tangent_to_world(tangent, bitangent, normal);

    const float inverse_samples = 1.0f / static_cast<float>(indirect_samples);
    std::uniform_real_distribution<float> sample_offset(0.0f, 1.0f);
    std::uniform_real_distribution<float> sample_phi(0.0f, glm::two_pi<float>());
    Color indirect{};
    for (unsigned i = 0; i < indirect_samples; ++i)
    {
        // 在单位圆盘上按面积分层，再将样本投影到半球，得到 pdf = cos(theta) / pi。
        const float radius_squared = (static_cast<float>(i) + sample_offset(rng)) * inverse_samples;
        const float phi = sample_phi(rng);
        const float radius = std::sqrt(radius_squared);
        const float height = std::sqrt(std::max(0.0f, 1.0f - radius_squared));
        const glm::vec3 local_direction(radius * std::cos(phi), radius * std::sin(phi), height);
        const glm::vec3 direction = tangent_to_world * local_direction;
        const Color brdf = material.BRDF(normal, direction, view_direction);
        if (brdf.r == 0.0f && brdf.g == 0.0f && brdf.b == 0.0f)
            continue;

        // 后续每次命中只延伸一条射线，直到达到反弹深度上限。
        const Ray bounce_ray{intersection.position, direction};
        const Color incoming = GetRadiance(bounce_ray, rng, 1, remaining_bounces - 1);
        indirect.r += brdf.r * incoming.r;
        indirect.g += brdf.g * incoming.g;
        indirect.b += brdf.b * incoming.b;
    }

    // cos(theta) / pdf = pi，Lambert 材质每次反弹的路径权重恰好等于反照率。
    const float scale = glm::pi<float>() * inverse_samples;
    outgoing_radiance.r += indirect.r * scale;
    outgoing_radiance.g += indirect.g * scale;
    outgoing_radiance.b += indirect.b * scale;
    return outgoing_radiance;
}

Color Renderer::renderSample(float x, float y, std::minstd_rand& rng) const
{
    // 生成一条从摄像机出发并穿过当前像素的世界空间射线。
    return GetRadiance(m_camera.GetRay(x, y), rng, m_indirectSamples, m_indirectBounces);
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
