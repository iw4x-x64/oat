#include "IZoneLoaderFactory.h"

#include "Game/IW4/ZoneLoaderFactoryIW4.h"
#include "Game/IW4MS/ZoneLoaderFactoryIW4MS.h"

#include <cassert>

const IZoneLoaderFactory* IZoneLoaderFactory::GetZoneLoaderFactoryForGame(GameId game)
{
    static const IZoneLoaderFactory* zoneCreators[]{
        new IW4::ZoneLoaderFactory(),
        new IW4MS::ZoneLoaderFactory(),
    };
    static_assert(std::extent_v<decltype(zoneCreators)> == static_cast<unsigned>(GameId::COUNT));

    assert(static_cast<unsigned>(game) < static_cast<unsigned>(GameId::COUNT));
    const auto* result = zoneCreators[static_cast<unsigned>(game)];
    assert(result);

    return result;
}
