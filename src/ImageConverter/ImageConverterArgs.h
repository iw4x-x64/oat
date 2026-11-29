#pragma once

#include "Utils/Arguments/ArgumentParser.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

enum class IwiTargetVersion : std::uint8_t
{
    IWI6,
    IWI8,
    IWI13,
    IWI27
};

class ImageConverterArgs
{
public:
    ImageConverterArgs();
    bool ParseArgs(int argc, const char** argv, bool& shouldContinue);

    std::vector<std::string> m_files_to_convert;
    std::optional<IwiTargetVersion> m_iwi_version_to_convert_to;

private:
    /**
     * \brief Prints a command line usage help text for the ImageConverter tool to stdout.
     */
    static void PrintUsage();
    static void PrintVersion();

    ArgumentParser m_argument_parser;
};
