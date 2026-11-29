#include "LoadedSoundDumperIW4.h"

#include "Sound/WavTypes.h"
#include "Sound/WavWriter.h"
#include "Utils/Logging/Log.h"

#include <format>

using namespace IW4;

namespace
{
    void DumpWavPcm(const LoadedSound* asset, std::ostream& stream)
    {
        const WavWriter writer(stream);

        const WavMetaData metaData{.channelCount = static_cast<unsigned>(asset->sound.info.channels),
                                   .samplesPerSec = static_cast<unsigned>(asset->sound.info.rate),
                                   .bitsPerSample = static_cast<unsigned>(asset->sound.info.bits)};

        writer.WritePcmHeader(metaData, asset->sound.info.data_len);
        writer.WritePcmData(asset->sound.data, asset->sound.info.data_len);
    }

    bool DumpWavImaAdpcm(const LoadedSound* asset, std::ostream& stream)
    {
        const auto channels = static_cast<unsigned>(asset->sound.info.channels);
        const auto blockAlign = asset->sound.info.block_size;
        if (channels == 0u || channels > 2u || blockAlign <= 4u * channels || (blockAlign - 4u * channels) % (4u * channels) != 0u)
            return false;

        const WavWriter writer(stream);

        const WavImaAdpcmMetaData metaData{.channelCount = channels,
                                           .samplesPerSec = asset->sound.info.rate,
                                           .blockAlign = blockAlign,
                                           .samplesPerBlock = (blockAlign - 4u * channels) * 2u / channels + 1u,
                                           .sampleCount = asset->sound.info.samples};

        writer.WriteImaAdpcmHeader(metaData, asset->sound.info.data_len);
        writer.WritePcmData(asset->sound.data, asset->sound.info.data_len);

        return true;
    }
} // namespace

namespace sound
{
    void LoadedSoundDumperIW4::DumpAsset(AssetDumpingContext& context, const XAssetInfo<AssetLoadedSound::Type>& asset)
    {
        const auto* loadedSound = asset.Asset();
        const auto assetFile = context.OpenAssetFile(std::format("sound/{}", asset.m_name));

        if (!assetFile)
            return;

        auto& stream = *assetFile;
        switch (static_cast<WavFormat>(loadedSound->sound.info.format))
        {
        case WavFormat::PCM:
            DumpWavPcm(loadedSound, stream);
            break;

        case WavFormat::IMA_ADPCM:
            if (!DumpWavImaAdpcm(loadedSound, stream))
                con::error("Invalid IMA ADPCM layout for loaded sound: {}", loadedSound->name);
            break;

        default:
            con::error("Unknown format {} for loaded sound: {}", loadedSound->sound.info.format, loadedSound->name);
            break;
        }
    }
} // namespace sound
