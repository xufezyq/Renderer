#include "Material.h"

#include <glm/gtc/constants.hpp>

#include <cmath>
#include <stdexcept>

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
