#include "IZoneWriterFactory.h"

#include "Game/IW4/ZoneWriterFactoryIW4.h"
#include "Game/IW4MS/ZoneWriterFactoryIW4MS.h"

#include <cassert>

const IZoneWriterFactory* IZoneWriterFactory::GetZoneWriterFactoryForGame(GameId game)
{
    static const IZoneWriterFactory* zoneCreators[]{
        new IW4::ZoneWriterFactory(),
        new IW4MS::ZoneWriterFactory(),
    };
    static_assert(std::extent_v<decltype(zoneCreators)> == static_cast<unsigned>(GameId::COUNT));

    assert(static_cast<unsigned>(game) < static_cast<unsigned>(GameId::COUNT));
    const auto* result = zoneCreators[static_cast<unsigned>(game)];
    assert(result);

    return result;
}
