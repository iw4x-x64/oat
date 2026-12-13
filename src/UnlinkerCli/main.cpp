#include "Unlinker.h"
#include "Utils/Logging/Log.h"

#include <exception>

int main(const int argc, const char** argv)
{
    con::init();

    UnlinkerArgs args;
    auto shouldContinue = true;
    if (!args.ParseArgs(argc, argv, shouldContinue))
        return 1;

    if (!shouldContinue)
        return 0;

    // Catching here unwinds the stack, so open files such as the stream trace are flushed and closed.
    try
    {
        const auto unlinker = Unlinker::Create(std::move(args));

        return unlinker->Start() ? 0 : 1;
    }
    catch (const std::exception& e)
    {
        con::error("Unlinker failed: {}", e.what());
        return 1;
    }
}
