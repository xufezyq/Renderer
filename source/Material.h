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

class MirrorMaterial : public Material
{
public:
    // 理想镜面的连续 BRDF 为零，离散反射方向的权重由 Fresnel 给出。
    Color BRDF(const glm::vec3&, const glm::vec3&, const glm::vec3&) const final { return {}; }
    virtual Color Fresnel(float cosine) const = 0;
};

class DielectricMirrorMaterial final : public MirrorMaterial
{
public:
    explicit DielectricMirrorMaterial(float ior);
    Color Fresnel(float cosine) const override;

private:
    float m_ior;
};

class ConductorMirrorMaterial final : public MirrorMaterial
{
public:
    ConductorMirrorMaterial(const Color& eta, const Color& k);
    Color Fresnel(float cosine) const override;

private:
    Color m_eta;
    Color m_k;
};
