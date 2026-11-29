#include "XModelToCommonConverter.h"

#include "Game/IW4/XModel/XModelToCommonConverterIW4.h"
#include "Game/IW4MS/XModel/XModelToCommonConverterIW4MS.h"

#include <cassert>
#include <utility>

namespace xmodel
{
    ToCommonConverter* ToCommonConverter::GetForGame(const GameId gameId)
    {
        static ToCommonConverter* toCommonConverters[]{
            new ToCommonConverterIW4(),
            new ToCommonConverterIW4MS(),
        };
        static_assert(std::extent_v<decltype(toCommonConverters)> == static_cast<unsigned>(GameId::COUNT));
        assert(static_cast<unsigned>(gameId) < static_cast<unsigned>(GameId::COUNT));

        return toCommonConverters[std::to_underlying(gameId)];
    }
} // namespace xmodel
