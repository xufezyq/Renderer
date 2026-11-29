#include "Material.h"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <stdexcept>

namespace
{
    float MirrorCosine(const glm::vec3& normal, const glm::vec3& incoming, const glm::vec3& outgoing)
    {
        const float cosine = glm::dot(normal, incoming);
        if (cosine <= 0.0f || glm::dot(normal, outgoing) <= 0.0f)
            return 0.0f;

        // 容差只用于比较浮点单位方向，不表示材质粗糙度。
        constexpr float direction_tolerance = 1.0e-6f;
        const glm::vec3 difference = incoming - glm::reflect(-outgoing, normal);
        if (glm::dot(difference, difference) > direction_tolerance * direction_tolerance)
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
    const float cosine = MirrorCosine(normal, incoming, outgoing);
    if (cosine == 0.0f)
        return {};

    const float coefficient = FresnelReflectance(cosine, m_ior, 0.0) / cosine;
    return {coefficient, coefficient, coefficient};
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
