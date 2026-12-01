#pragma once

#include "Asset/AssetCreationContext.h"
#include "Asset/AssetRegistration.h"
#include "InfoString/InfoString.h"
#include "Pool/XAssetInfo.h"
#include "Utils/Logging/Log.h"
#include "Utils/MemoryManager.h"
#include "Zone/ZoneScriptStrings.h"

#include <array>
#include <format>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_set>
#include <utility>

class InfoStringToStructConverterBase
{
public:
    InfoStringToStructConverterBase(const InfoString& infoString,
                                    void* structure,
                                    ZoneScriptStrings& zoneScriptStrings,
                                    MemoryManager& memory,
                                    AssetCreationContext& context,
                                    GenericAssetRegistration& registration);
    virtual ~InfoStringToStructConverterBase() = default;
    InfoStringToStructConverterBase(const InfoStringToStructConverterBase& other) = delete;
    InfoStringToStructConverterBase(InfoStringToStructConverterBase&& other) noexcept = delete;
    InfoStringToStructConverterBase& operator=(const InfoStringToStructConverterBase& other) = delete;
    InfoStringToStructConverterBase& operator=(InfoStringToStructConverterBase&& other) noexcept = delete;

    virtual bool Convert() = 0;

protected:
    static bool ParseAsArray(const std::string& value, std::vector<std::string>& valueArray);

    template<size_t ARRAY_SIZE> static bool ParseAsArray(const std::string& value, std::vector<std::array<std::string, ARRAY_SIZE>>& valueArray)
    {
        static_assert(ARRAY_SIZE >= 1);

        std::istringstream stream(value);
        std::array<std::string, ARRAY_SIZE> currentEntry;
        auto currentEntryOffset = 0u;

        while (stream >> currentEntry[currentEntryOffset])
        {
            if (++currentEntryOffset == ARRAY_SIZE)
            {
                valueArray.emplace_back(std::move(currentEntry));
                currentEntryOffset = 0u;
            }
        }

        if (currentEntryOffset > 0)
            con::warn("Ignoring incomplete entry \"{}\": Expected {} values but got {}", currentEntry[0], ARRAY_SIZE, currentEntryOffset);

        return true;
    }

    bool ConvertString(const std::string& value, size_t offset);
    bool ConvertStringBuffer(const std::string& value, size_t offset, size_t bufferSize);
    bool ConvertInt(const std::string& value, size_t offset);
    bool ConvertUint(const std::string& value, size_t offset);
    bool ConvertBool(const std::string& value, size_t offset);
    bool ConvertQBoolean(const std::string& value, size_t offset);
    bool ConvertFloat(const std::string& value, size_t offset);
    bool ConvertMilliseconds(const std::string& value, size_t offset);
    bool ConvertScriptString(const std::string& value, size_t offset);
    bool ConvertEnumInt(const std::string& fieldName, const std::string& value, size_t offset, const char** enumValues, size_t enumSize);

    const InfoString& m_info_string;
    void* m_structure;
    ZoneScriptStrings& m_zone_script_strings;
    MemoryManager& m_memory;
    AssetCreationContext& m_context;
    GenericAssetRegistration& m_registration;
};
