#include "CommonAsset.h"

#include "IW4/CommonAssetIW4.h"
#include "IW4MS/CommonAssetIW4MS.h"

#include <cassert>

ICommonAssetTypeMapper* ICommonAssetTypeMapper::GetCommonAssetMapperByGame(GameId gameId)
{
    static ICommonAssetTypeMapper* assetTypeMappers[]{
        new IW4::CommonAssetTypeMapper(),
        new IW4MS::CommonAssetTypeMapper(),
    };
    static_assert(std::extent_v<decltype(assetTypeMappers)> == static_cast<unsigned>(GameId::COUNT));

    assert(static_cast<unsigned>(gameId) < static_cast<unsigned>(GameId::COUNT));
    auto* result = assetTypeMappers[static_cast<unsigned>(gameId)];
    assert(result);

    return result;
}
