#pragma once

#include "Color.h"

#include <glm/glm.hpp>

// 两种镜面分支都给出从交点出发的方向，以及已含入射余弦的 RGB 路径权重。
struct SpecularBranch
{
    glm::vec3 direction{0.0f};
    glm::vec3 weight{0.0f};

    bool HasContribution() const { return weight != glm::vec3(0.0f); }
};

struct SpecularBranches
{
    SpecularBranch reflection;
    SpecularBranch transmission;
};

class Material
{
public:
    virtual ~Material() = default;

    // 描述材质支持的理想反射和折射；单次命中仍可能发生全反射。
    virtual bool IsSpecular() const { return false; }
    virtual bool IsRefractable() const { return false; }
    SpecularBranches GetSpecularBranches(const glm::vec3& normal, const glm::vec3& outgoing) const;

    // normal、incoming、outgoing 均为单位向量，使用同一坐标空间。
    // incoming 从表面指向光源，outgoing 从表面指向观察者。
    // 返回 BRDF，不包含入射辐射亮度或入射角余弦。
    virtual Color BRDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const = 0;

    // 与 BRDF 使用相同的方向约定。默认材质不透光。
    virtual Color BTDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const { return {}; }
    // 生成理想折射方向及沿该方向的路径权重 BTDF × |N·T|。全反射时返回 false。
    virtual bool Refract(const glm::vec3& normal, const glm::vec3& outgoing,
                         glm::vec3& transmitted, Color& weight) const { return false; }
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
    bool IsSpecular() const override { return true; }
    bool IsRefractable() const override { return true; }
    Color BRDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const override;
    // normal 指向外部空气。返回辐亮度传输约定下理想折射方向的 delta 项系数。
    Color BTDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const override;
    bool Refract(const glm::vec3& normal, const glm::vec3& outgoing,
                 glm::vec3& transmitted, Color& weight) const override;

private:
    float m_ior;
};

class ConductorMirrorMaterial final : public Material
{
public:
    ConductorMirrorMaterial(const Color& eta, const Color& k);
    bool IsSpecular() const override { return true; }
    Color BRDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const override;

private:
    Color m_eta;
    Color m_k;
};
