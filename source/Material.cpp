#include "Material.h"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <stdexcept>

namespace
{
    bool SameDirection(const glm::vec3& first, const glm::vec3& second)
    {
        // 容差只用于比较浮点单位方向，不表示材质粗糙度。
        constexpr float direction_tolerance = 1.0e-6f;
        const glm::vec3 difference = first - second;
        return glm::dot(difference, difference) <= direction_tolerance * direction_tolerance;
    }

    float MirrorCosine(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing)
    {
        const float cosine = glm::dot(normal, incoming);
        if (cosine <= 0.0f || glm::dot(normal, outgoing) <= 0.0f)
            return 0.0f;

        if (!SameDirection(incoming, glm::reflect(-outgoing, normal)))
            return 0.0f;
        return cosine;
    }

    // 空气入射。q 是介质内波矢的法向分量，复数平方根同时涵盖全反射。
    float FresnelReflectance(float cosine, double eta, double k)
    {
        if (eta == 1.0 && k == 0.0)
            return 0.0f;
        const double c = std::clamp<double>(cosine, 0.0, 1.0);
        const std::complex<double> index(eta, k);
        const auto q = std::sqrt((index - 1.0) * (index + 1.0) + c * c);
        const auto p = index * index * c;
        const double power_s = std::norm((c - q) / (c + q));
        const double power_p = std::norm((p - q) / (p + q));
        return static_cast<float>(std::clamp(0.5 * (power_s + power_p), 0.0, 1.0));
    }
}

SpecularBranches Material::GetSpecularBranches(const glm::vec3& normal, const glm::vec3& outgoing) const
{
    SpecularBranches branches;
    if (IsSpecular())
    {
        const glm::vec3 reflected = glm::normalize(glm::reflect(-outgoing, normal));
        const Color brdf = BRDF(normal, reflected, outgoing);
        const float cosine = std::abs(glm::dot(normal, reflected));
        branches.reflection = {reflected, glm::vec3(brdf.r, brdf.g, brdf.b) * cosine};
    }

    glm::vec3 transmitted;
    Color weight;
    if (IsRefractable() && Refract(normal, outgoing, transmitted, weight))
        branches.transmission = {transmitted, glm::vec3(weight.r, weight.g, weight.b)};
    return branches;
}

LambertMaterial::LambertMaterial(const Color& albedo)
    : m_albedo(albedo)
{
    const auto is_valid = [](float value)
    {
        return std::isfinite(value) && value >= 0.0f && value <= 1.0f;
    };
    if (!is_valid(albedo.r) || !is_valid(albedo.g) || !is_valid(albedo.b))
        throw std::invalid_argument("Material albedo must be finite and within [0, 1]");
}

const Color& LambertMaterial::GetAlbedo() const
{
    return m_albedo;
}

Color LambertMaterial::BRDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const
{
    // 单面材质只在法线所在的半球内反射光线。
    if (glm::dot(normal, incoming) <= 0.0f || glm::dot(normal, outgoing) <= 0.0f)
        return Color{0.0f, 0.0f, 0.0f};

    const float inverse_pi = glm::one_over_pi<float>();
    return Color{m_albedo.r * inverse_pi, m_albedo.g * inverse_pi, m_albedo.b * inverse_pi};
}

DielectricMirrorMaterial::DielectricMirrorMaterial(float ior) : m_ior(ior)
{
    if (!std::isfinite(ior) || ior <= 0.0f)
        throw std::invalid_argument("Dielectric ior must be finite and positive");
}

Color DielectricMirrorMaterial::BRDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const
{
    // 球内的观察方向位于外法线背面，此处的菲涅尔比值是 n_other / n_view。
    const bool outside = glm::dot(normal, outgoing) >= 0.0f;
    const float cosine = MirrorCosine(outside ? normal : -normal, incoming, outgoing);
    if (cosine == 0.0f)
        return {};

    const float coefficient = FresnelReflectance(cosine, outside ? m_ior : 1.0 / m_ior, 0.0) / cosine;
    return {coefficient, coefficient, coefficient};
}

Color DielectricMirrorMaterial::BTDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const
{
    const double incoming_cosine = glm::dot(glm::dvec3(normal), glm::dvec3(incoming));
    if (incoming_cosine * glm::dot(normal, outgoing) >= 0.0)
        return {};
    glm::vec3 transmitted;
    Color weight;
    if (!Refract(normal, outgoing, transmitted, weight) || !SameDirection(incoming, transmitted))
        return {};
    const float coefficient = static_cast<float>(weight.r / std::abs(incoming_cosine));
    return {coefficient, coefficient, coefficient};
}

bool DielectricMirrorMaterial::Refract(const glm::vec3& normal, const glm::vec3& outgoing,
                                       glm::vec3& transmitted, Color& weight) const
{
    const glm::dvec3 n = glm::normalize(glm::dvec3(normal));
    const glm::dvec3 view = glm::normalize(glm::dvec3(outgoing));
    const double view_cosine = glm::dot(n, view);
    if (view_cosine == 0.0)
        return false;

    if (m_ior == 1.0f)
    {
        transmitted = -outgoing;
        weight = {1.0f, 1.0f, 1.0f};
        return true;
    }

    // 从观察者一侧追踪 -outgoing。折射方向的切向分量按 n_view / n_other 缩放。
    const double eta = view_cosine > 0.0 ? 1.0 / m_ior : m_ior;
    const glm::dvec3 facing_normal = view_cosine > 0.0 ? n : -n;
    const glm::dvec3 tangent = -eta * glm::cross(glm::cross(n, view), n);
    const double sin2_t = glm::dot(tangent, tangent);
    if (sin2_t >= 1.0)
        return false;  // 达到临界角，透射功率为零。
    const double cos_t = std::sqrt(1.0 - sin2_t);
    transmitted = glm::vec3(tangent - cos_t * facing_normal);

    // 直接求两个偏振的菲涅尔功率透射率，避免 F 接近 1 时在 1 - F 中损失精度。
    const double cos_v = std::abs(view_cosine);
    const double s = eta * cos_v + cos_t;
    const double p = cos_v + eta * cos_t;
    const double transmittance = 2.0 * eta * cos_v * cos_t * (1.0 / (s * s) + 1.0 / (p * p));
    // 相机回溯辐亮度时带 eta²，穿过同一物体的入、出界面后两次换算相消。
    const float transmission_weight = static_cast<float>(transmittance * eta * eta);
    weight = {transmission_weight, transmission_weight, transmission_weight};
    return true;
}

ConductorMirrorMaterial::ConductorMirrorMaterial(const Color& eta, const Color& k)
    : m_eta(eta), m_k(k)
{
    for (float value : {eta.r, eta.g, eta.b})
        if (!std::isfinite(value) || value <= 0.0f)
            throw std::invalid_argument("Conductor eta must be finite and positive");
    for (float value : {k.r, k.g, k.b})
        if (!std::isfinite(value) || value < 0.0f)
            throw std::invalid_argument("Conductor k must be finite and nonnegative");
}

Color ConductorMirrorMaterial::BRDF(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing) const
{
    const float cosine = MirrorCosine(normal, incoming, outgoing);
    if (cosine == 0.0f)
        return {};

    return {FresnelReflectance(cosine, m_eta.r, m_k.r) / cosine,
            FresnelReflectance(cosine, m_eta.g, m_k.g) / cosine,
            FresnelReflectance(cosine, m_eta.b, m_k.b) / cosine};
}
