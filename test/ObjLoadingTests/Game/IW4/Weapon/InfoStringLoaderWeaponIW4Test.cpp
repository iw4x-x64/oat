#include "Game/IW4/Weapon/InfoStringLoaderWeaponIW4.h"

#include "Game/IW4/GameIW4.h"
#include "Game/IW4/IW4.h"
#include "SearchPath/MockSearchPath.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <string>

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
} // namespace
