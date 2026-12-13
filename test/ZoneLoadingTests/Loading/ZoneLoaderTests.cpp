#include "Loading/ZoneLoader.h"

#include "Loading/ILoadingStep.h"

#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <sstream>
#include <stdexcept>

namespace
{
    class ThrowingStep final : public ILoadingStep
    {
    public:
        void PerformStep(ZoneLoader& zoneLoader, ILoadingStream& stream) override
        {
            throw std::runtime_error("step failed");
        }
    };

    TEST_CASE("ZoneLoader: Reports a standard exception thrown by a loading step as a failed load", "[zoneloading][zoneloader]")
    {
        auto zone = std::make_unique<Zone>("test_zone", 0, GameId::IW4, GamePlatform::PC);
        ZoneLoader loader(std::move(zone));
        loader.AddLoadingStep(std::make_unique<ThrowingStep>());

        std::istringstream input;
        std::unique_ptr<Zone> loadedZone;

        REQUIRE_NOTHROW(loadedZone = loader.LoadZone(input));
        REQUIRE(loadedZone == nullptr);
    }
} // namespace
