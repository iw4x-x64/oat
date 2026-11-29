#include "IObjCompiler.h"

#include "Game/IW4/ObjCompilerIW4.h"
#include "Game/IW4MS/ObjCompilerIW4MS.h"

#include <cassert>

const IObjCompiler* IObjCompiler::GetObjCompilerForGame(GameId game)
{
    static const IObjCompiler* objCompilers[]{
        new IW4::ObjCompiler(),
        new IW4MS::ObjCompiler(),
    };
    static_assert(std::extent_v<decltype(objCompilers)> == static_cast<unsigned>(GameId::COUNT));

    assert(static_cast<unsigned>(game) < static_cast<unsigned>(GameId::COUNT));
    const auto* result = objCompilers[static_cast<unsigned>(game)];
    assert(result);

    return result;
}
