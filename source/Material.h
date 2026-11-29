#pragma once

#include "Color.h"

#include <glm/glm.hpp>

class Material
{
public:
    virtual ~Material() = default;

    // normal、incoming、outgoing 均为单位向量，使用同一坐标空间。
    // incoming 从表面指向光源，outgoing 从表面指向观察者。
    // 返回 BRDF，不包含入射辐射亮度或入射角余弦。
    virtual Color BRDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const = 0;
};

class LambertMaterial final : public Material
{
public:
    // albedo 是线性 RGB 反照率，每个分量必须位于 [0, 1]。
    explicit LambertMaterial(const Color& albedo = Color{1.0f, 1.0f, 1.0f});

    const Color& GetAlbedo() const;
    Color BRDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const override;

private:
    Color m_albedo;
};

// 两种理想镜面的 BRDF 在反射方向返回立体角 delta 项的系数 F / cos(theta_i)。
// 该系数只能与离散镜面方向配合使用，其他方向返回零。
class DielectricMirrorMaterial final : public Material
{
public:
    explicit DielectricMirrorMaterial(float ior);
    Color BRDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const override;

private:
    float m_ior;
};

class ConductorMirrorMaterial final : public Material
{
public:
    ConductorMirrorMaterial(const Color& eta, const Color& k);
    Color BRDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const override;

private:
    Color m_eta;
    Color m_k;
};
