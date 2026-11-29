#pragma once

#include "Utils/FileUtils.h"

#include <cstdint>

constexpr uint32_t WAV_WAVE_ID = utils::MakeMagic32('W', 'A', 'V', 'E');
constexpr uint32_t WAV_CHUNK_ID_RIFF = utils::MakeMagic32('R', 'I', 'F', 'F');
constexpr uint32_t WAV_CHUNK_ID_FMT = utils::MakeMagic32('f', 'm', 't', ' ');
constexpr uint32_t WAV_CHUNK_ID_DATA = utils::MakeMagic32('d', 'a', 't', 'a');
constexpr uint32_t WAV_CHUNK_ID_FACT = utils::MakeMagic32('f', 'a', 'c', 't');

struct WavChunkHeader
{
    uint32_t chunkID;
    uint32_t chunkSize;
};

enum class WavFormat : int16_t
{
    PCM = 1,
    IMA_ADPCM = 0x11
};

struct WavFormatChunkPcm
{
    WavFormat wFormatTag;
    uint16_t nChannels;
    uint32_t nSamplesPerSec;
    uint32_t nAvgBytesPerSec;
    uint16_t nBlockAlign;
    uint16_t wBitsPerSample;
};

struct WavFormatChunkImaAdpcm
{
    WavFormat wFormatTag;
    uint16_t nChannels;
    uint32_t nSamplesPerSec;
    uint32_t nAvgBytesPerSec;
    uint16_t nBlockAlign;
    uint16_t wBitsPerSample;
    uint16_t cbSize;
    uint16_t wSamplesPerBlock;
};

static_assert(sizeof(WavFormatChunkImaAdpcm) == 20);

struct WavMetaData
{
    unsigned channelCount;
    unsigned samplesPerSec;
    unsigned bitsPerSample;
};

struct WavImaAdpcmMetaData
{
    unsigned channelCount;
    unsigned samplesPerSec;
    unsigned blockAlign;
    unsigned samplesPerBlock;
    unsigned sampleCount;
};

struct WavFileInfo
{
    WavFormat format;
    unsigned channelCount;
    unsigned samplesPerSec;
    unsigned bitsPerSample;
    unsigned blockAlign;
    unsigned sampleCount;
};

struct WavHeader
{
    unsigned int chunkIdRiff;
    unsigned int chunkIdSize;
    unsigned int format;
    WavChunkHeader chunkHeader;
    WavFormatChunkPcm formatChunk;
    WavChunkHeader subChunkHeader;
};
