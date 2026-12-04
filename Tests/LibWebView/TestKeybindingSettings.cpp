/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/LexicalPath.h>
#include <LibCore/StandardPaths.h>
#include <LibCore/System.h>
#include <LibFileSystem/FileSystem.h>
#include <LibTest/TestCase.h>
#include <LibWebView/Settings.h>

static ByteString settings_path(StringView name)
{
    auto path = LexicalPath::join(Core::StandardPaths::tempfile_directory(), ByteString::formatted("test-keybindings-{}-{}.json", name, Core::System::getpid())).string();
    if (FileSystem::exists(path))
        MUST(FileSystem::remove(path, FileSystem::RecursionMode::Disallowed));
    return path;
}

TEST_CASE(keybindings_survive_restart_until_reset)
{
    auto path = settings_path("restart"sv);
    {
        auto settings = WebView::Settings::create(path);
        EXPECT(settings.keybindings().is_empty());
        settings.set_keybinding("toggleSidebar"_string, "Ctrl+S"_string);
        settings.set_keybinding("viewSource"_string, String {});
    }
    {
        auto settings = WebView::Settings::create(path);
        EXPECT_EQ(settings.keybindings().size(), 2u);
        EXPECT_EQ(settings.keybindings().get("toggleSidebar"sv), "Ctrl+S"sv);
        EXPECT_EQ(settings.keybindings().get("viewSource"sv), ""sv);
        settings.set_keybinding("toggleSidebar"_string, {});
    }
    auto settings = WebView::Settings::create(path);
    EXPECT(!settings.keybindings().contains("toggleSidebar"sv));
    EXPECT_EQ(settings.keybindings().size(), 1u);
    MUST(FileSystem::remove(path, FileSystem::RecursionMode::Disallowed));
}

TEST_CASE(keybindings_ignore_invalid_saved_shortcuts)
{
    auto json = MUST(JsonValue::from_string(R"({"zoomIn":"Ctrl+I","reload":5,"quit":null,"find":["Ctrl+F"],"":"Ctrl+E"})"sv));
    auto keybindings = WebView::Settings::parse_keybindings(json);
    EXPECT_EQ(keybindings.size(), 1u);
    EXPECT_EQ(keybindings.get("zoomIn"sv), "Ctrl+I"sv);

    EXPECT(WebView::Settings::parse_keybindings(MUST(JsonValue::from_string("[]"sv))).is_empty());
}

TEST_CASE(keybindings_notify_only_when_a_shortcut_changes)
{
    auto path = settings_path("observer"sv);
    auto settings = WebView::Settings::create(path);
    struct Observer : WebView::SettingsObserver {
        explicit Observer(WebView::Settings& settings)
            : SettingsObserver(settings)
        {
        }
        virtual void keybindings_changed() override { ++changes; }
        size_t changes { 0 };
    } observer(settings);

    settings.set_keybinding("toggleSidebar"_string, "Ctrl+S"_string);
    EXPECT_EQ(observer.changes, 1u);
    settings.set_keybinding("toggleSidebar"_string, "Ctrl+S"_string);
    settings.set_keybinding("reload"_string, {});
    settings.set_keybinding(String {}, "Ctrl+E"_string);
    EXPECT_EQ(observer.changes, 1u);
    settings.set_keybinding("toggleSidebar"_string, {});
    EXPECT_EQ(observer.changes, 2u);

    settings.replace_with_json(MUST(JsonValue::from_string(R"({"keybindings":{"reload":"F9"}})"sv)), WebView::Settings::PersistChange::No);
    EXPECT_EQ(observer.changes, 3u);
    EXPECT_EQ(settings.keybindings().get("reload"sv), "F9"sv);
    MUST(FileSystem::remove(path, FileSystem::RecursionMode::Disallowed));
}
