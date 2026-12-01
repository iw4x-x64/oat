#include "Game/IW4/Menu/LoaderMenuListIW4.h"

#include "Game/IW4/GameIW4.h"
#include "ObjLoading.h"
#include "Parsing/Menu/MenuFileReader.h"
#include "SearchPath/MockSearchPath.h"
#include "Utils/MemoryManager.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <iostream>
#include <string>

using namespace IW4;
using namespace std::literals;
using namespace Catch::Matchers;

namespace test::game::iw4::menu::parsing::it
{
    class MenuParsingItHelper
    {
        static constexpr const char* DEFAULT_ASSET_NAME = "test.txt";

        Zone m_zone;
        MockSearchPath m_search_path;
        std::unique_ptr<IAssetCreator> m_asset_creator;
        AssetCreatorCollection m_creator_collection;
        IgnoredAssetLookup m_ignored_asset_lookup;
        AssetCreationContext m_context;

    public:
        MenuParsingItHelper()
            : m_zone("MockZone", 0, GameId::IW4, GamePlatform::PC),
              m_creator_collection(m_zone),
              m_ignored_asset_lookup(),
              m_context(m_zone, &m_creator_collection, &m_ignored_asset_lookup)
        {
            m_asset_creator = ::menu::CreateMenuListLoaderIW4(m_zone.Memory(), m_search_path);
        }

        void AddFile(std::string fileName, std::string data)
        {
            m_search_path.AddFileData(std::move(fileName), std::move(data));
        }

        void AddFile(std::string data)
        {
            AddFile(DEFAULT_ASSET_NAME, std::move(data));
        }

        Material* AddMaterial(const std::string& name)
        {
            auto* material = m_zone.Memory().Alloc<Material>();
            material->info.name = m_zone.Memory().Dup(name.c_str());

            m_context.AddAsset<AssetMaterial>(name, material);

            return material;
        }

        AssetCreationResult RunIntegrationTest()
        {
            return m_asset_creator->CreateAsset(DEFAULT_ASSET_NAME, m_context);
        }

        AssetCreationResult CreateMenuList(const std::string& name)
        {
            return m_asset_creator->CreateAsset(name, m_context);
        }

        menuDef_t* GetMenuAsset(const std::string& menuName)
        {
            const auto addedAsset = m_zone.m_pools.GetAsset(ASSET_TYPE_MENU, menuName);
            REQUIRE(addedAsset);
            REQUIRE(addedAsset->m_type == ASSET_TYPE_MENU);

            return static_cast<menuDef_t*>(addedAsset->m_ptr);
        }
    };

    class PermissiveModeScope
    {
    public:
        explicit PermissiveModeScope(const bool enabled)
            : m_previous(ObjLoading::Configuration.MenuPermissiveParsing)
        {
            ObjLoading::Configuration.MenuPermissiveParsing = enabled;
        }

        ~PermissiveModeScope()
        {
            ObjLoading::Configuration.MenuPermissiveParsing = m_previous;
        }

        PermissiveModeScope(const PermissiveModeScope& other) = delete;
        PermissiveModeScope& operator=(const PermissiveModeScope& other) = delete;

    private:
        bool m_previous;
    };

    TEST_CASE("MenuParsingIW4IT: Can convert simple menu without properties", "[parsing][converting][menu][it]")
    {
        MenuParsingItHelper helper;

        helper.AddFile(R"testmenu(
{
	menuDef
	{
		name "Hello"
	}
}
			)testmenu");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menuList = (MenuList*)result.GetAssetInfo()->m_ptr;
        const auto* menu = helper.GetMenuAsset("Hello");

        REQUIRE(menuList->menuCount == 1);
        REQUIRE(menuList->menus);

        REQUIRE(menuList->menus[0] == menu);

        REQUIRE(menu->window.name == "Hello"s);
        REQUIRE(menu->itemCount == 0);
        REQUIRE(menu->items == nullptr);
    }

    TEST_CASE("MenuParsingIW4IT: Can convert simple menu", "[parsing][converting][menu][it]")
    {
        MenuParsingItHelper helper;

        helper.AddFile(R"testmenu(
#define COOL_STYLE 5
#define VISIBILITY_ENABLED 1
#define HIDE_STUPID_ELEMENTS 0
#define KEY_LEET 1337
{
	menuDef
	{
		name  "Bla"
		fullScreen 1
		screenSpace
		decoration
		rect (351 + 69) (1336 + 1) 12 64 1 2
		style COOL_STYLE
		visible when( VISIBILITY_ENABLED && !HIDE_STUPID_ELEMENTS )
		onOpen
		{
			focusFirst;
			play "fart_sound";
			exec "wait 1; set r_fullbright 1";
		}
		onClose
		{
			setBackground "cute_cat.jpg";
			if( anynewmappacks() && isreloading() )
			{
				exec "quit";
			}
			else
			{
				uiScript startSingleplayer;
			}
			setGameMode "dm"
		}
		onRequestClose
		{
			play "nope";
		}
		onESC
		{
			setColor backColor 1 0.5 0.1 1;
		}
		border 1
		borderSize 1.25
		backColor 1 0.8 0.4 0.95
		foreColor 0.7
		background	"funny_dog.png"
		execKey "q"
		{
			exec "quit"
		}
		execKeyInt KEY_LEET
		{
			exec "vid_restart"
		}
	}
}
			)testmenu");

        const auto* funnyDogMaterial = helper.AddMaterial("funny_dog.png");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menuList = (MenuList*)result.GetAssetInfo()->m_ptr;
        const auto* menu = helper.GetMenuAsset("Bla");

        REQUIRE(menuList->menuCount == 1);
        REQUIRE(menuList->menus);

        REQUIRE(menuList->menus[0] == menu);

        REQUIRE(menu->window.name == "Bla"s);
        REQUIRE(menu->fullScreen > 0);
        REQUIRE(menu->window.staticFlags & WINDOW_FLAG_SCREEN_SPACE);
        REQUIRE(menu->window.staticFlags & WINDOW_FLAG_DECORATION);
        REQUIRE_THAT(menu->window.rect.x, WithinRel(420.0f));
        REQUIRE_THAT(menu->window.rect.y, WithinRel(1337.0f));
        REQUIRE_THAT(menu->window.rect.w, WithinRel(12.0f));
        REQUIRE_THAT(menu->window.rect.h, WithinRel(64.0f));
        REQUIRE(menu->window.rect.horzAlign == 1);
        REQUIRE(menu->window.rect.vertAlign == 2);
        REQUIRE(menu->window.style == 5);

        REQUIRE(menu->visibleExp == nullptr);
        REQUIRE(menu->window.dynamicFlags[0] & WINDOW_FLAG_VISIBLE);

        REQUIRE(menu->onOpen != nullptr);
        REQUIRE(menu->onOpen->eventHandlerCount == 1);
        REQUIRE(menu->onOpen->eventHandlers[0]->eventType == EventType::EVENT_UNCONDITIONAL);
        REQUIRE(menu->onOpen->eventHandlers[0]->eventData.unconditionalScript != nullptr);
        REQUIRE(menu->onOpen->eventHandlers[0]->eventData.unconditionalScript
                == R"("focusFirst" ; "play" "fart_sound" ; "exec" "wait 1; set r_fullbright 1" ; )"s);

        REQUIRE(menu->onClose != nullptr);
        REQUIRE(menu->onClose->eventHandlerCount == 4);
        REQUIRE(menu->onClose->eventHandlers[0]->eventType == EventType::EVENT_UNCONDITIONAL);
        REQUIRE(menu->onClose->eventHandlers[0]->eventData.unconditionalScript != nullptr);
        REQUIRE(menu->onClose->eventHandlers[0]->eventData.unconditionalScript == R"("setBackground" "cute_cat.jpg" ; )"s);
        REQUIRE(menu->onClose->eventHandlers[1]->eventType == EventType::EVENT_IF);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript != nullptr);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventExpression != nullptr);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventExpression->numEntries == 5);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventExpression->entries[0].type == expressionEntryType::EET_OPERATOR);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventExpression->entries[0].data.op == 102); // anynewmappacks
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventExpression->entries[1].type == expressionEntryType::EET_OPERATOR);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventExpression->entries[1].data.op == OP_RIGHTPAREN);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventExpression->entries[2].type == expressionEntryType::EET_OPERATOR);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventExpression->entries[2].data.op == OP_AND);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventExpression->entries[3].type == expressionEntryType::EET_OPERATOR);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventExpression->entries[3].data.op == 118); // isreloading
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventExpression->entries[4].type == expressionEntryType::EET_OPERATOR);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventExpression->entries[4].data.op == OP_RIGHTPAREN);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventHandlerSet != nullptr);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventHandlerSet->eventHandlerCount == 1);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventHandlerSet->eventHandlers != nullptr);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventHandlerSet->eventHandlers[0] != nullptr);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventHandlerSet->eventHandlers[0]->eventType == EventType::EVENT_UNCONDITIONAL);
        REQUIRE(menu->onClose->eventHandlers[1]->eventData.conditionalScript->eventHandlerSet->eventHandlers[0]->eventData.unconditionalScript
                == R"("exec" "quit" ; )"s);
        REQUIRE(menu->onClose->eventHandlers[2]->eventType == EventType::EVENT_ELSE);
        REQUIRE(menu->onClose->eventHandlers[2]->eventData.elseScript != nullptr);
        REQUIRE(menu->onClose->eventHandlers[2]->eventData.elseScript->eventHandlerCount == 1);
        REQUIRE(menu->onClose->eventHandlers[2]->eventData.elseScript->eventHandlers != nullptr);
        REQUIRE(menu->onClose->eventHandlers[2]->eventData.elseScript->eventHandlers[0] != nullptr);
        REQUIRE(menu->onClose->eventHandlers[2]->eventData.elseScript->eventHandlers[0]->eventType == EventType::EVENT_UNCONDITIONAL);
        REQUIRE(menu->onClose->eventHandlers[2]->eventData.elseScript->eventHandlers[0]->eventData.unconditionalScript
                == R"("uiScript" "startSingleplayer" ; )"s);
        REQUIRE(menu->onClose->eventHandlers[3]->eventType == EventType::EVENT_UNCONDITIONAL);
        REQUIRE(menu->onClose->eventHandlers[3]->eventData.unconditionalScript != nullptr);
        REQUIRE(menu->onClose->eventHandlers[3]->eventData.unconditionalScript == R"("setGameMode" "dm" ; )"s);

        REQUIRE(menu->onCloseRequest != nullptr);
        REQUIRE(menu->onCloseRequest->eventHandlerCount == 1);
        REQUIRE(menu->onCloseRequest->eventHandlers[0]->eventType == EventType::EVENT_UNCONDITIONAL);
        REQUIRE(menu->onCloseRequest->eventHandlers[0]->eventData.unconditionalScript != nullptr);
        REQUIRE(menu->onCloseRequest->eventHandlers[0]->eventData.unconditionalScript == R"("play" "nope" ; )"s);

        REQUIRE(menu->onESC != nullptr);
        REQUIRE(menu->onESC->eventHandlerCount == 1);
        REQUIRE(menu->onESC->eventHandlers[0]->eventType == EventType::EVENT_UNCONDITIONAL);
        REQUIRE(menu->onESC->eventHandlers[0]->eventData.unconditionalScript != nullptr);
        REQUIRE(menu->onESC->eventHandlers[0]->eventData.unconditionalScript == R"("setColor" "backColor" "1" "0.5" "0.1" "1" ; )"s);

        REQUIRE(menu->window.border == 1);
        REQUIRE_THAT(menu->window.borderSize, WithinRel(1.25f));
        REQUIRE_THAT(menu->window.borderSize, WithinRel(1.25));
        REQUIRE_THAT(menu->window.backColor[0], WithinRel(1.0f));
        REQUIRE_THAT(menu->window.backColor[1], WithinRel(0.8f));
        REQUIRE_THAT(menu->window.backColor[2], WithinRel(0.4f));
        REQUIRE_THAT(menu->window.backColor[3], WithinRel(0.95f));
        REQUIRE_THAT(menu->window.foreColor[0], WithinRel(0.7f));
        REQUIRE_THAT(menu->window.foreColor[1], WithinRel(0.0f));
        REQUIRE_THAT(menu->window.foreColor[2], WithinRel(0.0f));
        REQUIRE_THAT(menu->window.foreColor[3], WithinRel(0.0f));
        REQUIRE(menu->window.background == funnyDogMaterial);

        REQUIRE(menu->onKey != nullptr);
        REQUIRE(menu->onKey->next != nullptr);
        REQUIRE(menu->onKey->next->next == nullptr);

        const auto keyHandler1 = menu->onKey;
        const auto keyHandler2 = menu->onKey->next;

        ItemKeyHandler* qKeyHandler;
        ItemKeyHandler* leetKeyHandler;
        if (keyHandler1->key == 'q')
        {
            qKeyHandler = keyHandler1;
            leetKeyHandler = keyHandler2;
        }
        else
        {
            leetKeyHandler = keyHandler1;
            qKeyHandler = keyHandler2;
        }

        REQUIRE(qKeyHandler->key == 'q');
        REQUIRE(qKeyHandler->action->eventHandlerCount == 1);
        REQUIRE(qKeyHandler->action->eventHandlers != nullptr);
        REQUIRE(qKeyHandler->action->eventHandlers[0] != nullptr);
        REQUIRE(qKeyHandler->action->eventHandlers[0]->eventType == EVENT_UNCONDITIONAL);
        REQUIRE(qKeyHandler->action->eventHandlers[0]->eventData.unconditionalScript == R"("exec" "quit" ; )"s);

        REQUIRE(leetKeyHandler->key == 1337);
        REQUIRE(leetKeyHandler->action->eventHandlerCount == 1);
        REQUIRE(leetKeyHandler->action->eventHandlers != nullptr);
        REQUIRE(leetKeyHandler->action->eventHandlers[0] != nullptr);
        REQUIRE(leetKeyHandler->action->eventHandlers[0]->eventType == EVENT_UNCONDITIONAL);
        REQUIRE(leetKeyHandler->action->eventHandlers[0]->eventData.unconditionalScript == R"("exec" "vid_restart" ; )"s);

        REQUIRE(menu->itemCount == 0);
        REQUIRE(menu->items == nullptr);
    }

    TEST_CASE("MenuParsingIW4IT: Can use numeric focus dvar values", "[parsing][converting][menu][it]")
    {
        MenuParsingItHelper helper;

        helper.AddFile(R"testmenu(
{
    menuDef
    {
        name "NumericFocusDvar"
        itemDef
        {
            focusDvar { 0; 1.5; -2 }
        }
    }
}
            )testmenu");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menu = helper.GetMenuAsset("NumericFocusDvar");
        REQUIRE(menu->itemCount == 1);
        REQUIRE(menu->items != nullptr);

        const auto* item = menu->items[0];
        REQUIRE(item != nullptr);
        REQUIRE(item->enableDvar == R"("0" "1.5" "-2" )"s);
        REQUIRE(item->dvarFlags == ITEM_DVAR_FLAG_FOCUS);
    }

    TEST_CASE("MenuParsingIW4IT: Can omit list box column alignment", "[parsing][converting][menu][it]")
    {
        MenuParsingItHelper helper;

        helper.AddFile(R"testmenu(
{
    menuDef
    {
        name "ListBoxColumns"
        itemDef
        {
            type 6
            // x, width, max chars
            columns 1 22 190 64
        }
        itemDef
        {
            type 6
            // x, width, max chars, alignment
            columns 2 0 18 3 2 18 25 10 1
        }
    }
}
            )testmenu");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menu = helper.GetMenuAsset("ListBoxColumns");
        REQUIRE(menu->itemCount == 2);
        REQUIRE(menu->items != nullptr);

        const auto* columnsWithoutAlignment = menu->items[0]->typeData.listBox;
        REQUIRE(columnsWithoutAlignment != nullptr);
        REQUIRE(columnsWithoutAlignment->numColumns == 1);
        CHECK(columnsWithoutAlignment->columnInfo[0].pos == 22);
        CHECK(columnsWithoutAlignment->columnInfo[0].width == 190);
        CHECK(columnsWithoutAlignment->columnInfo[0].maxChars == 64);
        CHECK(columnsWithoutAlignment->columnInfo[0].alignment == 0);

        const auto* columnsWithAlignment = menu->items[1]->typeData.listBox;
        REQUIRE(columnsWithAlignment != nullptr);
        REQUIRE(columnsWithAlignment->numColumns == 2);
        CHECK(columnsWithAlignment->columnInfo[0].pos == 0);
        CHECK(columnsWithAlignment->columnInfo[0].width == 18);
        CHECK(columnsWithAlignment->columnInfo[0].maxChars == 3);
        CHECK(columnsWithAlignment->columnInfo[0].alignment == 2);
        CHECK(columnsWithAlignment->columnInfo[1].pos == 18);
        CHECK(columnsWithAlignment->columnInfo[1].width == 25);
        CHECK(columnsWithAlignment->columnInfo[1].maxChars == 10);
        CHECK(columnsWithAlignment->columnInfo[1].alignment == 1);
    }

    TEST_CASE("MenuParsingIW4IT: Can specify event handler multiple times", "[parsing][converting][menu][it]")
    {
        MenuParsingItHelper helper;

        helper.AddFile(R"testmenu(
{
	menuDef
	{
		name  "Blab"
		onOpen
		{
			focusFirst;
		}
		onOpen
		{
			play "fart_sound";
		}
		onOpen
		{
			exec "wait 1; set r_fullbright 1";
		}

        itemDef
        {
            action
            {
                play "lmfao";
            }
            action
            {
                play "lol";
            }
        }
	}
}
			)testmenu");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menuList = (MenuList*)result.GetAssetInfo()->m_ptr;
        const auto* menu = helper.GetMenuAsset("Blab");

        REQUIRE(menuList->menuCount == 1);
        REQUIRE(menuList->menus);

        REQUIRE(menuList->menus[0] == menu);

        REQUIRE(menu->window.name == "Blab"s);

        REQUIRE(menu->onOpen != nullptr);
        REQUIRE(menu->onOpen->eventHandlerCount == 3);
        REQUIRE(menu->onOpen->eventHandlers[0]->eventType == EventType::EVENT_UNCONDITIONAL);
        REQUIRE(menu->onOpen->eventHandlers[0]->eventData.unconditionalScript != nullptr);
        REQUIRE(menu->onOpen->eventHandlers[0]->eventData.unconditionalScript == R"("focusFirst" ; )"s);
        REQUIRE(menu->onOpen->eventHandlers[1]->eventType == EventType::EVENT_UNCONDITIONAL);
        REQUIRE(menu->onOpen->eventHandlers[1]->eventData.unconditionalScript != nullptr);
        REQUIRE(menu->onOpen->eventHandlers[1]->eventData.unconditionalScript == R"("play" "fart_sound" ; )"s);
        REQUIRE(menu->onOpen->eventHandlers[2]->eventType == EventType::EVENT_UNCONDITIONAL);
        REQUIRE(menu->onOpen->eventHandlers[2]->eventData.unconditionalScript != nullptr);
        REQUIRE(menu->onOpen->eventHandlers[2]->eventData.unconditionalScript == R"("exec" "wait 1; set r_fullbright 1" ; )"s);

        REQUIRE(menu->itemCount == 1);
        REQUIRE(menu->items != nullptr);

        const auto* item = menu->items[0];
        REQUIRE(item != nullptr);

        REQUIRE(item->action != nullptr);
        REQUIRE(item->action->eventHandlerCount == 2);
        REQUIRE(item->action->eventHandlers[0]->eventType == EventType::EVENT_UNCONDITIONAL);
        REQUIRE(item->action->eventHandlers[0]->eventData.unconditionalScript != nullptr);
        REQUIRE(item->action->eventHandlers[0]->eventData.unconditionalScript == R"("play" "lmfao" ; )"s);
        REQUIRE(item->action->eventHandlers[1]->eventType == EventType::EVENT_UNCONDITIONAL);
        REQUIRE(item->action->eventHandlers[1]->eventData.unconditionalScript != nullptr);
        REQUIRE(item->action->eventHandlers[1]->eventData.unconditionalScript == R"("play" "lol" ; )"s);
    }

    TEST_CASE("MenuParsingIW4IT: Optimized exp rect considers parent pos", "[parsing][converting][menu][it]")
    {
        MenuParsingItHelper helper;

        helper.AddFile(R"testmenu(
{
    menuDef
    {
	name  "Blab"
        rect 10 10 70 70;

        itemDef
        {
            rect 20 20 40 40;
        }

        itemDef
        {
            rect 0 0 0 0;
            exp rect x 20;
            exp rect y 20;
            exp rect w 40;
            exp rect h 40;
        }
    }
})testmenu");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menuList = static_cast<MenuList*>(result.GetAssetInfo()->m_ptr);
        const auto* menu = helper.GetMenuAsset("Blab");

        REQUIRE(menuList->menuCount == 1);
        REQUIRE(menuList->menus);
        REQUIRE(menuList->menus[0] == menu);
        REQUIRE(menu->window.name == "Blab"s);
        CHECK_THAT(menu->window.rect.x, WithinRel(10.0f));
        CHECK_THAT(menu->window.rect.y, WithinRel(10.0f));
        CHECK_THAT(menu->window.rect.w, WithinRel(70.0f));
        CHECK_THAT(menu->window.rect.h, WithinRel(70.0f));

        REQUIRE(menu->itemCount == 2);
        REQUIRE(menu->items != nullptr);

        const auto* item0 = menu->items[0];
        REQUIRE(item0 != nullptr);
        CHECK_THAT(item0->window.rectClient.x, WithinRel(20.0f));
        CHECK_THAT(item0->window.rectClient.y, WithinRel(20.0f));
        CHECK_THAT(item0->window.rectClient.w, WithinRel(40.0f));
        CHECK_THAT(item0->window.rectClient.h, WithinRel(40.0f));
        CHECK_THAT(item0->window.rect.x, WithinRel(30.0f));
        CHECK_THAT(item0->window.rect.y, WithinRel(30.0f));
        CHECK_THAT(item0->window.rect.w, WithinRel(40.0f));
        CHECK_THAT(item0->window.rect.h, WithinRel(40.0f));

        const auto* item1 = menu->items[1];
        REQUIRE(item1 != nullptr);
        CHECK_THAT(item1->window.rectClient.x, WithinRel(20.0f));
        CHECK_THAT(item1->window.rectClient.y, WithinRel(20.0f));
        CHECK_THAT(item1->window.rectClient.w, WithinRel(40.0f));
        CHECK_THAT(item1->window.rectClient.h, WithinRel(40.0f));
        CHECK_THAT(item1->window.rect.x, WithinRel(30.0f));
        CHECK_THAT(item1->window.rect.y, WithinRel(30.0f));
        CHECK_THAT(item1->window.rect.w, WithinRel(40.0f));
        CHECK_THAT(item1->window.rect.h, WithinRel(40.0f));
    }

    TEST_CASE("MenuParsingIW4IT: Optimized exp rect considers parent optimized pos", "[parsing][converting][menu][it]")
    {
        MenuParsingItHelper helper;

        helper.AddFile(R"testmenu(
{
    menuDef
    {
	name  "Blab"
        rect 0 0 1 1;
        exp rect x 10;
        exp rect y 10;
        exp rect w 70;
        exp rect h 70;

        itemDef
        {
            rect 0 0 0 0;
            exp rect x 20;
            exp rect y 20;
            exp rect w 40;
            exp rect h 40;
        }
    }
})testmenu");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menuList = static_cast<MenuList*>(result.GetAssetInfo()->m_ptr);
        const auto* menu = helper.GetMenuAsset("Blab");

        REQUIRE(menuList->menuCount == 1);
        REQUIRE(menuList->menus);
        REQUIRE(menuList->menus[0] == menu);
        REQUIRE(menu->window.name == "Blab"s);
        CHECK_THAT(menu->window.rect.x, WithinRel(10.0f));
        CHECK_THAT(menu->window.rect.y, WithinRel(10.0f));
        CHECK_THAT(menu->window.rect.w, WithinRel(70.0f));
        CHECK_THAT(menu->window.rect.h, WithinRel(70.0f));

        REQUIRE(menu->itemCount == 1);
        REQUIRE(menu->items != nullptr);

        const auto* item0 = menu->items[0];
        REQUIRE(item0 != nullptr);
        CHECK_THAT(item0->window.rectClient.x, WithinRel(20.0f));
        CHECK_THAT(item0->window.rectClient.y, WithinRel(20.0f));
        CHECK_THAT(item0->window.rectClient.w, WithinRel(40.0f));
        CHECK_THAT(item0->window.rectClient.h, WithinRel(40.0f));
        CHECK_THAT(item0->window.rect.x, WithinRel(30.0f));
        CHECK_THAT(item0->window.rect.y, WithinRel(30.0f));
        CHECK_THAT(item0->window.rect.w, WithinRel(40.0f));
        CHECK_THAT(item0->window.rect.h, WithinRel(40.0f));
    }

    TEST_CASE("MenuParsingIW4IT: Keeps the menus of a menu list loaded by an earlier one", "[parsing][converting][menu][it]")
    {
        MenuParsingItHelper helper;

        helper.AddFile("ui_mp/ingame.txt", R"testmenu(
{
    loadMenu { "ui_mp/scriptmenus/killstreak.menu" }
}
)testmenu");

        helper.AddFile("ui_mp/scriptmenus/killstreak.menu", R"testmenu(
{
    loadMenu { "ui_mp/killstreak_hint.menu" }
    menuDef
    {
        name "killstreak"
    }
}
)testmenu");

        helper.AddFile("ui_mp/killstreak_hint.menu", R"testmenu(
{
    menuDef
    {
        name "killstreak_hint"
    }
}
)testmenu");

        REQUIRE(helper.CreateMenuList("ui_mp/ingame.txt").HasBeenSuccessful());

        const auto result = helper.CreateMenuList("ui_mp/scriptmenus/killstreak.menu");
        REQUIRE(result.HasBeenSuccessful());

        const auto* menuList = static_cast<const MenuList*>(result.GetAssetInfo()->m_ptr);
        REQUIRE(menuList->menuCount == 2);
        REQUIRE(menuList->menus[0] == helper.GetMenuAsset("killstreak"));
        REQUIRE(menuList->menus[1] == helper.GetMenuAsset("killstreak_hint"));
    }

    TEST_CASE("MenuParsingIW4IT: Plain visible keeps the visible condition", "[parsing][converting][menu][it]")
    {
        struct TestCase
        {
            std::string properties;
            bool hasExpression;
            bool isVisible;
        };

        const auto testCase = GENERATE(TestCase{"visible when( ui_active() )", true, true},
                                       TestCase{"visible when( ui_active() ) visible 1", true, true},
                                       TestCase{"visible when( ui_active() ) visible 0", true, true},
                                       TestCase{"visible 1 visible when( ui_active() )", true, true},
                                       TestCase{"visible 0 visible when( ui_active() )", true, true},
                                       TestCase{"visible when( 0 ) visible 1", false, false},
                                       TestCase{"visible when( 1 ) visible 0", false, true},
                                       TestCase{"visible when( ui_active() ) visible when( 0 )", false, false},
                                       TestCase{"visible when( 0 ) visible when( ui_active() )", true, true},
                                       TestCase{"visible 1", false, true},
                                       TestCase{"visible 0", false, false},
                                       TestCase{"visible 0 visible 1", false, true},
                                       TestCase{"visible 1 visible 0", false, true});
        CAPTURE(testCase.properties);

        MenuParsingItHelper helper;
        helper.AddFile("{ menuDef { name \"Bla\" " + testCase.properties + " itemDef { name \"Blub\" " + testCase.properties + " } } }");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menu = helper.GetMenuAsset("Bla");
        CHECK((menu->visibleExp != nullptr) == testCase.hasExpression);
        CHECK(((menu->window.dynamicFlags[0] & WINDOW_FLAG_VISIBLE) != 0) == testCase.isVisible);

        REQUIRE(menu->itemCount == 1);
        const auto* item = menu->items[0];
        CHECK((item->visibleExp != nullptr) == testCase.hasExpression);
        CHECK(((item->window.dynamicFlags[0] & WINDOW_FLAG_VISIBLE) != 0) == testCase.isVisible);
    }

    TEST_CASE("MenuParsingIW4IT: Can use feeder on any item type", "[parsing][converting][menu][it]")
    {
        struct TestCase
        {
            std::string properties;
            int type;
            float special;
        };

        const auto testCase = GENERATE(TestCase{"feeder 4", ITEM_TYPE_TEXT, 4.0f},
                                       TestCase{"type 0 feeder 0", ITEM_TYPE_TEXT, 0.0f},
                                       TestCase{"type 1 feeder 4", ITEM_TYPE_BUTTON, 4.0f},
                                       TestCase{"type 6 feeder 4", ITEM_TYPE_LISTBOX, 4.0f},
                                       TestCase{"feeder 4 type 6", ITEM_TYPE_LISTBOX, 4.0f},
                                       TestCase{"type 6", ITEM_TYPE_LISTBOX, 0.0f});
        CAPTURE(testCase.properties);

        MenuParsingItHelper helper;
        helper.AddFile("{ menuDef { name \"Bla\" itemDef { name \"Blub\" " + testCase.properties + " } } }");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menu = helper.GetMenuAsset("Bla");
        REQUIRE(menu->itemCount == 1);
        const auto* item = menu->items[0];
        CHECK(item->type == testCase.type);
        CHECK(item->special == testCase.special);
    }

    TEST_CASE("MenuParsingIW4IT: Rejects list box properties on other item types", "[parsing][converting][menu][it]")
    {
        const auto property = GENERATE("elementheight 10", "elementwidth 10", "elementtype 1", "notselectable");
        CAPTURE(property);

        MenuParsingItHelper helper;
        helper.AddFile("{ menuDef { name \"Bla\" itemDef { name \"Blub\" type 1 " + std::string(property) + " } } }");

        REQUIRE(!helper.RunIntegrationTest().HasBeenSuccessful());
    }

    TEST_CASE("MenuParsingIW4IT: Uses first character of execKey", "[parsing][converting][menu][it]")
    {
        struct TestCase
        {
            std::string key;
            int value;
        };

        const auto testCase = GENERATE(TestCase{"q", 'q'}, TestCase{"BUTTON_START", 'B'}, TestCase{"", 0});
        CAPTURE(testCase.key);

        const auto handler = "execKey \"" + testCase.key + "\" { exec \"quit\" }";

        MenuParsingItHelper helper;
        helper.AddFile("{ menuDef { name \"Bla\" " + handler + " itemDef { name \"Blub\" " + handler + " } } }");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menu = helper.GetMenuAsset("Bla");
        REQUIRE(menu->onKey != nullptr);
        CHECK(menu->onKey->key == testCase.value);
        CHECK(menu->onKey->next == nullptr);

        REQUIRE(menu->itemCount == 1);
        const auto* item = menu->items[0];
        REQUIRE(item->onKey != nullptr);
        CHECK(item->onKey->key == testCase.value);
        CHECK(item->onKey->next == nullptr);
    }

    TEST_CASE("MenuParsingIW4IT: Truncates floating point values of int properties", "[parsing][converting][menu][it]")
    {
        struct TestCase
        {
            std::string value;
            int expected;
        };

        const auto testCase = GENERATE(TestCase{"2", 2}, TestCase{"2.3", 2}, TestCase{"2.9", 2}, TestCase{"-2.9", -2}, TestCase{"(1 + 1)", 2});
        CAPTURE(testCase.value);

        MenuParsingItHelper helper;
        helper.AddFile("{ menuDef { name \"Bla\" itemDef { name \"Blub\" textfont " + testCase.value + " textstyle " + testCase.value + " textscale 0.5 } } }");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menu = helper.GetMenuAsset("Bla");
        REQUIRE(menu->itemCount == 1);
        const auto* item = menu->items[0];
        CHECK(item->fontEnum == testCase.expected);
        CHECK(item->textStyle == testCase.expected);
        CHECK(item->textscale == 0.5f);
    }

    TEST_CASE("MenuParsingIW4IT: Joins strings of scriptMenuResponse", "[parsing][converting][menu][it]")
    {
        struct TestCase
        {
            std::string script;
            std::string expected;
        };

        const auto testCase = GENERATE(TestCase{R"(scriptMenuResponse "cast_vote:" "0";)", R"("scriptMenuResponse" "cast_vote:0" ; )"},
                                       TestCase{R"(scriptMenuResponse "cast_vote:" "0")", R"("scriptMenuResponse" "cast_vote:0" ; )"},
                                       TestCase{R"(scriptMenuResponse "a" "b" "c"; play "d";)", R"("scriptMenuResponse" "abc" ; "play" "d" ; )"},
                                       TestCase{R"(scriptMenuResponse "back";)", R"("scriptMenuResponse" "back" ; )"},
                                       TestCase{R"(scriptMenuResponse back;)", R"("scriptMenuResponse" "back" ; )"},
                                       TestCase{R"(setDvar "a" "b";)", R"("setDvar" "a" "b" ; )"});
        CAPTURE(testCase.script);

        MenuParsingItHelper helper;
        helper.AddFile("{ menuDef { name \"Bla\" onOpen { " + testCase.script + " } } }");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menu = helper.GetMenuAsset("Bla");
        REQUIRE(menu->onOpen != nullptr);
        REQUIRE(menu->onOpen->eventHandlerCount == 1);
        REQUIRE(menu->onOpen->eventHandlers[0]->eventType == EventType::EVENT_UNCONDITIONAL);
        CHECK(menu->onOpen->eventHandlers[0]->eventData.unconditionalScript == testCase.expected);
    }

    TEST_CASE("MenuParsingIW4IT: Can include empty file", "[parsing][converting][menu][it]")
    {
        MenuParsingItHelper helper;
        helper.AddFile("empty.inc", "");
        helper.AddFile("#include \"empty.inc\"\n{ menuDef { name \"Bla\" style 1 } }");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());
        CHECK(helper.GetMenuAsset("Bla")->window.style == 1);
    }

    TEST_CASE("MenuParsingIW4IT: Skips unknown menu keywords in permissive mode", "[parsing][converting][menu][it]")
    {
        const PermissiveModeScope permissiveMode(true);

        MenuParsingItHelper helper;
        helper.AddFile("{ menuDef { name \"Bla\" LOGO_GAME itemDef { name \"Blub\" } style 1 UNKNOWN } }");

        const auto result = helper.RunIntegrationTest();
        REQUIRE(result.HasBeenSuccessful());

        const auto* menu = helper.GetMenuAsset("Bla");
        CHECK(menu->window.style == 1);
        REQUIRE(menu->itemCount == 1);
        CHECK(menu->items[0]->window.name == "Blub"s);
    }

    TEST_CASE("MenuParsingIW4IT: Rejects unknown menu keywords outside of permissive mode", "[parsing][converting][menu][it]")
    {
        const PermissiveModeScope permissiveMode(false);

        MenuParsingItHelper helper;
        helper.AddFile("{ menuDef { name \"Bla\" LOGO_GAME } }");

        REQUIRE(helper.RunIntegrationTest().HasFailed());
    }

    TEST_CASE("MenuParsingIW4IT: Rejects invalid menu keyword values in permissive mode", "[parsing][converting][menu][it]")
    {
        const auto property = GENERATE("style abc"s, "FULLSCREEN abc"s, "rect abc"s, "rect480 abc"s);
        CAPTURE(property);

        const PermissiveModeScope permissiveMode(true);

        MenuParsingItHelper helper;
        helper.AddFile("{ menuDef { name \"Bla\" " + property + " } }");

        REQUIRE(helper.RunIntegrationTest().HasFailed());
    }
} // namespace test::game::iw4::menu::parsing::it
