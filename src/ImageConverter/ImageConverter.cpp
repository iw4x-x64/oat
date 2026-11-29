#include "ImageConverter.h"

#include "Image/DdsLoader.h"
#include "Image/DdsWriter.h"
#include "Image/IwiLoader.h"
#include "Image/IwiWriter13.h"
#include "Image/IwiWriter27.h"
#include "Image/IwiWriter6.h"
#include "Image/IwiWriter8.h"
#include "ImageConverterArgs.h"
#include "Utils/Logging/Log.h"
#include "Utils/StringUtils.h"

#include <assert.h>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>

namespace fs = std::filesystem;
using namespace image;

namespace
{
    constexpr auto EXTENSION_IWI = ".iwi";
    constexpr auto EXTENSION_DDS = ".dds";

    class ImageConverter
    {
    public:
        explicit ImageConverter(const ImageConverterArgs& args)
            : m_iwi_version_to_convert_to(args.m_iwi_version_to_convert_to)
        {
        }

        void HandleFile(const std::string& file)
        {
            const fs::path filePath(file);
            auto extension = filePath.extension().string();
            utils::MakeStringLowerCase(extension);

            if (extension == EXTENSION_IWI)
                ConvertIwi(filePath);
            else if (extension == EXTENSION_DDS)
                ConvertDds(filePath);
            else
                con::error("Unsupported extension {}", extension);
        }

    private:
        bool ConvertIwi(const fs::path& iwiPath)
        {
            std::ifstream file(iwiPath, std::ios::in | std::ios::binary);
            if (!file.is_open())
            {
                con::error("Failed to open input file {}", iwiPath.string());
                return false;
            }

            auto loadResult = image::LoadIwi(file);
            if (!loadResult)
                return false;

            auto texture(std::move(loadResult->m_texture));

            auto convertedTexture = ConvertTextureForDdsFileOutputIfNecessary(texture.get());
            if (convertedTexture)
                texture = std::move(convertedTexture);

            auto outPath = iwiPath;
            outPath.replace_extension(".dds");

            std::ofstream outFile(outPath, std::ios::out | std::ios::binary);
            if (!outFile.is_open())
            {
                con::error("Failed to open output file {}", outPath.string());
                return false;
            }

            m_dds_writer.DumpImage(outFile, texture.get());
            return true;
        }

        bool ConvertDds(const fs::path& ddsPath)
        {
            std::ifstream file(ddsPath, std::ios::in | std::ios::binary);
            if (!file.is_open())
            {
                con::error("Failed to open input file {}", ddsPath.string());
                return false;
            }

            const auto texture = image::LoadDds(file);
            if (!texture)
                return false;

            if (!EnsureIwiWriterIsPresent())
                return false;

            auto outPath = ddsPath;
            outPath.replace_extension(".iwi");

            std::ofstream outFile(outPath, std::ios::out | std::ios::binary);
            if (!outFile.is_open())
            {
                con::error("Failed to open output file {}", outPath.string());
                return false;
            }

            m_iwi_writer->DumpImage(outFile, texture.get());
            return true;
        }

        bool EnsureIwiWriterIsPresent()
        {
            if (m_iwi_writer)
                return true;

            if (!m_iwi_version_to_convert_to && !ShowGameTui())
                return false;

            switch (*m_iwi_version_to_convert_to)
            {
            case IwiTargetVersion::IWI6:
                m_iwi_writer = std::make_unique<image::iwi6::IwiWriter>();
                break;
            case IwiTargetVersion::IWI8:
                m_iwi_writer = std::make_unique<image::iwi8::IwiWriter>();
                break;
            case IwiTargetVersion::IWI13:
                m_iwi_writer = std::make_unique<image::iwi13::IwiWriter>();
                break;
            case IwiTargetVersion::IWI27:
                m_iwi_writer = std::make_unique<image::iwi27::IwiWriter>();
                break;
            default:
                assert(false);
                return false;
            }

            return true;
        }

        bool ShowGameTui()
        {
            con::info("Select the game to convert to:");
            con::info("  1 - Call Of Duty 4: Modern Warfare (IW3)");
            con::info("  2 - Call Of Duty: Modern Warfare 2 (IW4)");
            con::info("  3 - Call Of Duty: Modern Warfare 3 (IW5)");
            con::info("  4 - Call Of Duty: Black Ops (T5)");
            con::info("  5 - Call Of Duty: Black Ops 2 (T6)");

            unsigned num;
            std::cin >> num;

            switch (num)
            {
            case 1:
                m_iwi_version_to_convert_to = IwiTargetVersion::IWI6;
                break;
            case 2:
            case 3:
                m_iwi_version_to_convert_to = IwiTargetVersion::IWI8;
                break;
            case 4:
                m_iwi_version_to_convert_to = IwiTargetVersion::IWI13;
                break;
            case 5:
                m_iwi_version_to_convert_to = IwiTargetVersion::IWI27;
                break;
            default:
                con::error("Invalid input");
                return false;
            }

            return true;
        }

        ImageConverterArgs m_args;
        std::optional<IwiTargetVersion> m_iwi_version_to_convert_to;
        DdsWriter m_dds_writer;
        std::unique_ptr<ImageWriter> m_iwi_writer;
    };
} // namespace

bool RunImageConverter(const int argc, const char** argv)
{
    con::init();

    auto shouldContinue = true;
    ImageConverterArgs args;
    if (!args.ParseArgs(argc, argv, shouldContinue))
        return false;

    if (!shouldContinue)
        return true;

    ImageConverter imageConverter(args);
    for (const auto& file : args.m_files_to_convert)
        imageConverter.HandleFile(file);

    return true;
}
