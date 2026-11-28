#include "Light.h"

#include <cassert>
#include <cmath>
#include <stdexcept>

namespace
{
    void AssertNear(float actual, float expected)
    {
        assert(std::fabs(actual - expected) < 1.0e-5f);
    }

    void AssertVectorNear(const glm::vec3& actual, const glm::vec3& expected)
    {
        AssertNear(actual.x, expected.x);
        AssertNear(actual.y, expected.y);
        AssertNear(actual.z, expected.z);
    }

    void AssertColorNear(const Color& actual, const Color& expected)
    {
        AssertNear(actual.r, expected.r);
        AssertNear(actual.g, expected.g);
        AssertNear(actual.b, expected.b);
    }

    template <typename Factory>
    void AssertInvalid(Factory&& factory)
    {
        bool threw = false;
        try
        {
            factory();
        }
        catch (const std::invalid_argument&)
        {
            threw = true;
        }
        assert(threw);
    }
}

int main()
{
    const DirectionalLight sun(glm::vec3(0.0f, -2.0f, 0.0f), Color{4.0f, 2.0f, 1.0f});
    const Light& light = sun;
    glm::vec3 sunlight_source(0.0f);
    AssertColorNear(light.GetRadiance(glm::vec3(100.0f), sunlight_source), Color{4.0f, 2.0f, 1.0f});
    AssertNear(sunlight_source.x, 100.0f);
    assert(std::isinf(sunlight_source.y) && sunlight_source.y > 0.0f);
    AssertNear(sunlight_source.z, 100.0f);
    AssertVectorNear(sun.GetDirection(), glm::vec3(0.0f, -1.0f, 0.0f));

    const DirectionalLight angled(glm::vec3(1.0f, -1.0f, 0.0f), Color{1.0f, 1.0f, 1.0f});
    glm::vec3 angled_source(0.0f);
    angled.GetRadiance(glm::vec3(2.0f, 3.0f, 4.0f), angled_source);
    assert(std::isinf(angled_source.x) && angled_source.x < 0.0f);
    assert(std::isinf(angled_source.y) && angled_source.y > 0.0f);
    AssertNear(angled_source.z, 4.0f);

    const PointLight bulb(glm::vec3(0.0f, 0.0f, 2.0f), Color{8.0f, 4.0f, 2.0f}, glm::vec3(0.25f, 0.5f, 2.0f));
    glm::vec3 source(10.0f, 0.0f, 0.0f);
    AssertColorNear(bulb.GetRadiance(glm::vec3(0.0f), source), Color{2.0f, 1.0f, 0.5f});
    AssertVectorNear(source, glm::vec3(0.0f, 0.0f, 2.0f));
    AssertColorNear(bulb.GetRadiance(glm::vec3(0.0f, 0.0f, -2.0f), source), Color{1.0f, 0.5f, 0.25f});
    AssertColorNear(bulb.GetRadiance(source, source), Color{4.0f, 2.0f, 1.0f});
    AssertVectorNear(bulb.GetPosition(), glm::vec3(0.0f, 0.0f, 2.0f));
    AssertColorNear(bulb.GetIntensity(), Color{8.0f, 4.0f, 2.0f});
    AssertVectorNear(bulb.GetAttenuations(), glm::vec3(0.25f, 0.5f, 2.0f));

    const SpotLight spot(glm::vec3(0.0f, 0.0f, 3.0f), glm::vec3(2.0f, 0.0f, 0.0f), Color{9.0f, 9.0f, 9.0f}, 20.0f, 40.0f, glm::vec3(1.0f / 9.0f, 1.0f / 3.0f, 2.0f));
    glm::vec3 spot_source(100.0f);
    AssertColorNear(spot.GetRadiance(glm::vec3(2.0f, 0.0f, 3.0f), spot_source), Color{2.25f, 2.25f, 2.25f});
    AssertColorNear(spot.GetRadiance(glm::vec3(2.0f, 0.0f, 6.0f), spot_source), Color{1.125f, 1.125f, 1.125f});
    AssertVectorNear(spot_source, glm::vec3(2.0f, 0.0f, 0.0f));
    AssertVectorNear(spot.GetPosition(), spot_source);
    AssertVectorNear(spot.GetDirection(), glm::vec3(0.0f, 0.0f, 1.0f));
    AssertColorNear(spot.GetIntensity(), Color{9.0f, 9.0f, 9.0f});
    AssertNear(spot.GetInnerAngleDegrees(), 20.0f);
    AssertNear(spot.GetOuterAngleDegrees(), 40.0f);
    AssertVectorNear(spot.GetAttenuations(), glm::vec3(1.0f / 9.0f, 1.0f / 3.0f, 2.0f));
    const float angle = glm::radians(30.0f);
    const Color penumbra = spot.GetRadiance(glm::vec3(2.0f + 3.0f * std::sin(angle), 0.0f, 3.0f * std::cos(angle)), spot_source);
    assert(penumbra.r > 0.0f && penumbra.r < 2.25f);
    AssertColorNear(spot.GetRadiance(glm::vec3(5.0f, 0.0f, 0.0f), spot_source), Color{0.0f, 0.0f, 0.0f});
    AssertColorNear(spot.GetRadiance(spot_source, spot_source), Color{0.0f, 0.0f, 0.0f});

    AssertInvalid([] { DirectionalLight(glm::vec3(0.0f), Color{1.0f, 1.0f, 1.0f}); });
    AssertInvalid([] { PointLight(glm::vec3(0.0f), Color{-1.0f, 1.0f, 1.0f}, glm::vec3(0.25f, 0.5f, 1.0f)); });
    AssertInvalid([] { PointLight(glm::vec3(0.0f), Color{1.0f, 1.0f, 1.0f}, glm::vec3(-0.25f, 0.5f, 1.0f)); });
    AssertInvalid([] { PointLight(glm::vec3(0.0f), Color{1.0f, 1.0f, 1.0f}, glm::vec3(0.25f, 0.5f, 0.0f)); });
    AssertInvalid([] { SpotLight(glm::vec3(0.0f), glm::vec3(0.0f), Color{1.0f, 1.0f, 1.0f}, 20.0f, 40.0f, glm::vec3(0.1f, 0.0f, 1.0f)); });
    AssertInvalid([] { SpotLight(glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(0.0f), Color{1.0f, 1.0f, 1.0f}, 40.0f, 20.0f, glm::vec3(0.1f, 0.0f, 1.0f)); });
    AssertInvalid([] { SpotLight(glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(0.0f), Color{1.0f, 1.0f, 1.0f}, 20.0f, 40.0f, glm::vec3(-0.1f, 0.0f, 1.0f)); });
    AssertInvalid([] { SpotLight(glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(0.0f), Color{1.0f, 1.0f, 1.0f}, 20.0f, 40.0f, glm::vec3(0.1f, 0.0f, 0.0f)); });

    return 0;
}
