#include "TestRegistry.hpp"

#include "TestInstances/SponzaRenderTest.hpp"

namespace Performance {

std::vector<TestCase> getPerformanceTests() {
    return {
        {"sponza_10spp_render", TestInstances::sponza10SppRender}
    };
}

} // namespace Performance
