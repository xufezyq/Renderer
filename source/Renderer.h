#pragma once

#include "Camera.h"
#include "Color.h"
#include "Scene.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>

class Renderer
{
public:
    Renderer(unsigned width, unsigned height, bool enable_ssaa = true, unsigned samples_per_axis = 2,
             const std::string& scene_file_path = "scenes/scene.xml", unsigned indirect_samples = 0,
             unsigned indirect_bounces = 10);
    Color RednerPixel(int x, int y) const;
    // 计算直接光照和配置深度内的反弹光。未命中时返回黑色。
    Color GetRadiance(const Ray& ray) const;
    int run();

private:
    Color GetRadiance(const Ray& ray, std::minstd_rand& rng, unsigned indirect_samples,
                      unsigned remaining_bounces) const;
    Color renderSample(float x, float y, std::minstd_rand& rng) const;
    void renderWorker();

    Camera m_camera;
    Scene m_scene;
    bool m_enableSsaa;
    unsigned m_samplesPerAxis;
    unsigned m_indirectSamples;
    unsigned m_indirectBounces;
    unsigned m_viewportWidth;
    unsigned m_viewportHeight;
    std::vector<std::uint32_t> m_displayBuffer;
    std::vector<std::uint32_t> m_renderBuffer;
    std::mutex m_bufferMutex;
    std::vector<std::size_t> m_completedPixels;
    std::atomic<std::size_t> m_nextPixel{0};
    std::atomic<bool> m_stopRendering{false};
};
