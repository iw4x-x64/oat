#include "Game/IW4/Weapon/InfoStringLoaderWeaponIW4.h"

#include "Game/IW4/GameIW4.h"
#include "Game/IW4/IW4.h"
#include "SearchPath/MockSearchPath.h"
#include "Utils/Logging/Log.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <string>
#include <utility>

using namespace IW4;
using namespace std::literals;

namespace
{
    class WeaponLoaderHelper
    {
    public:
        WeaponLoaderHelper()
            : m_zone("MockZone", 0, GameId::IW4, GamePlatform::PC),
              m_creator_collection(m_zone),
              m_context(m_zone, &m_creator_collection, &m_ignored_asset_lookup),
              m_loader(m_zone.Memory(), m_search_path, m_zone)
        {
        }

        AssetCreationResult Load(const std::string& key, const std::string& value)
        {
            InfoString infoString;
            infoString.SetValueForKey(key, value);

            return m_loader.CreateAsset("test_mp", infoString, m_context);
        }

        static const WeaponFullDef& GetWeapon(const AssetCreationResult& result)
        {
            return *reinterpret_cast<const WeaponFullDef*>(result.GetAssetInfo()->m_ptr);
        }

        [[nodiscard]] std::string GetString(const scr_string_t value) const
        {
            return m_zone.m_script_strings[value];
        }

    private:
        Zone m_zone;
        MockSearchPath m_search_path;
        AssetCreatorCollection m_creator_collection;
        IgnoredAssetLookup m_ignored_asset_lookup;
        AssetCreationContext m_context;
        weapon::InfoStringLoaderIW4 m_loader;
    };

    TEST_CASE("InfoStringLoaderWeaponIW4: Ignores case of enum values", "[iw4][weapon][assetloader]")
    {
        const auto value = GENERATE("crosshair"s, "Crosshair"s, "CROSSHAIR"s);
        CAPTURE(value);

        WeaponLoaderHelper helper;
        const auto result = helper.Load("adsOverlayReticle", value);

        REQUIRE(result.HasBeenSuccessful());
        CHECK(static_cast<int>(helper.GetWeapon(result).weapDef.overlayReticle) == 1);
    }

    TEST_CASE("InfoStringLoaderWeaponIW4: Rejects unknown enum values", "[iw4][weapon][assetloader]")
    {
        WeaponLoaderHelper helper;
        REQUIRE(helper.Load("adsOverlayReticle", "crosshairs").HasFailed());
    }

    TEST_CASE("InfoStringLoaderWeaponIW4: Keeps default for empty enum values", "[iw4][weapon][assetloader]")
    {
        WeaponLoaderHelper helper;
        const auto result = helper.Load("weaponClass", "");

        REQUIRE(result.HasBeenSuccessful());
        CHECK(static_cast<int>(helper.GetWeapon(result).weapDef.weapClass) == 0);
    }

    TEST_CASE("InfoStringLoaderWeaponIW4: Separates notetrack map values by any whitespace", "[iw4][weapon][assetloader]")
    {
        const auto value = GENERATE("a b\nc d"s, "a b\r\nc d\r\n"s, "a b c d"s, "a\nb\nc\nd"s, "\n a\tb  \r\n\r\n c d "s);
        CAPTURE(value);

        WeaponLoaderHelper helper;
        const auto result = helper.Load("notetrackSoundMap", value);
        REQUIRE(result.HasBeenSuccessful());

        const auto& weapon = helper.GetWeapon(result);
        CHECK(helper.GetString(weapon.notetrackSoundMapKeys[0]) == "a");
        CHECK(helper.GetString(weapon.notetrackSoundMapValues[0]) == "b");
        CHECK(helper.GetString(weapon.notetrackSoundMapKeys[1]) == "c");
        CHECK(helper.GetString(weapon.notetrackSoundMapValues[1]) == "d");
        CHECK(helper.GetString(weapon.notetrackSoundMapKeys[2]).empty());
    }

    TEST_CASE("InfoStringLoaderWeaponIW4: Ignores incomplete notetrack map entry", "[iw4][weapon][assetloader]")
    {
        const auto previousWarningCount = con::warning_count();

        WeaponLoaderHelper helper;
        const auto result = helper.Load("notetrackRumbleMap", "a b c");
        REQUIRE(result.HasBeenSuccessful());
        CHECK(con::warning_count() > previousWarningCount);

        const auto& weapon = helper.GetWeapon(result);
        CHECK(helper.GetString(weapon.notetrackRumbleMapKeys[0]) == "a");
        CHECK(helper.GetString(weapon.notetrackRumbleMapValues[0]) == "b");
        CHECK(helper.GetString(weapon.notetrackRumbleMapKeys[1]).empty());
    }

    TEST_CASE("InfoStringLoaderWeaponIW4: Limits notetrack map entries", "[iw4][weapon][assetloader]")
    {
        const auto [count, expected] = GENERATE(std::make_pair(16, true), std::make_pair(17, false));
        CAPTURE(count);

        std::string value;
        for (auto i = 0; i < count; i++)
            value += "key" + std::to_string(i) + " value" + std::to_string(i) + " ";

        WeaponLoaderHelper helper;
        CHECK(helper.Load("notetrackSoundMap", value).HasBeenSuccessful() == expected);
    }
} // namespace
