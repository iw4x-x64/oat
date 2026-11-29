#include "IObjLoader.h"

#include "Game/IW4/ObjLoaderIW4.h"
#include "Game/IW4MS/ObjLoaderIW4MS.h"

#include <cassert>

const IObjLoader* IObjLoader::GetObjLoaderForGame(GameId game)
{
    static const IObjLoader* zoneCreators[]{
        new IW4::ObjLoader(),
        new IW4MS::ObjLoader(),
    };
    static_assert(std::extent_v<decltype(zoneCreators)> == static_cast<unsigned>(GameId::COUNT));

    assert(static_cast<unsigned>(game) < static_cast<unsigned>(GameId::COUNT));
    const auto* result = zoneCreators[static_cast<unsigned>(game)];
    assert(result);

    return result;
}
