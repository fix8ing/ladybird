/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/AnyOf.h>
#include <LibWebView/KeybindingCommand.h>
#include <LibWebView/Settings.h>
#include <UI/Qt/Application.h>
#include <UI/Qt/Shortcuts.h>
#include <UI/Qt/StringUtils.h>

#include <QAction>
#include <QKeyEvent>
#include <QKeySequence>
#include <QPointer>

namespace Ladybird {

static constexpr auto SHORTCUT_COMMAND_PROPERTY = "LadybirdShortcutCommand";

enum class Rebindable : u8 {
    No,
    Yes,
};

enum class Reserved : u8 {
    No,
    Yes,
};

struct CommandDefinition {
    ShortcutCommand command;
    StringView id;
    StringView name;
    StringView category;
    Rebindable rebindable;
    Reserved reserved;
};

static constexpr auto TABS_AND_WINDOWS = "Tabs and windows"sv;
static constexpr auto NAVIGATION = "Navigation"sv;
static constexpr auto VIEW = "View"sv;
static constexpr auto BOOKMARKS_AND_HISTORY = "Bookmarks and history"sv;
static constexpr auto TOOLS = "Tools"sv;
static constexpr auto EDITING = "Editing"sv;

// NB: The IDs name the commands in the settings file, so they must not change.
static constexpr CommandDefinition COMMANDS[] = {
    { ShortcutCommand::NewTab, "newTab"sv, "New tab"sv, TABS_AND_WINDOWS, Rebindable::Yes, Reserved::Yes },
    { ShortcutCommand::NewWindow, "newWindow"sv, "New window"sv, TABS_AND_WINDOWS, Rebindable::Yes, Reserved::Yes },
    { ShortcutCommand::NewPrivateWindow, "newPrivateWindow"sv, "New private window"sv, TABS_AND_WINDOWS, Rebindable::Yes, Reserved::Yes },
    { ShortcutCommand::ReopenClosedTab, "reopenClosedTab"sv, "Reopen closed tab"sv, TABS_AND_WINDOWS, Rebindable::Yes, Reserved::Yes },
    { ShortcutCommand::CloseTab, "closeTab"sv, "Close tab"sv, TABS_AND_WINDOWS, Rebindable::Yes, Reserved::Yes },
    { ShortcutCommand::NextTab, "nextTab"sv, "Next tab"sv, TABS_AND_WINDOWS, Rebindable::Yes, Reserved::Yes },
    { ShortcutCommand::PreviousTab, "previousTab"sv, "Previous tab"sv, TABS_AND_WINDOWS, Rebindable::Yes, Reserved::Yes },
    { ShortcutCommand::SearchTabs, "searchTabs"sv, "Search tabs"sv, TABS_AND_WINDOWS, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::Quit, "quit"sv, "Quit Ladybird"sv, TABS_AND_WINDOWS, Rebindable::Yes, Reserved::Yes },

    { ShortcutCommand::FocusAddressBar, "focusAddressBar"sv, "Go to the address bar"sv, NAVIGATION, Rebindable::Yes, Reserved::Yes },
    { ShortcutCommand::MoveFocus, "moveFocus"sv, "Move focus between toolbar and page"sv, NAVIGATION, Rebindable::Yes, Reserved::Yes },
    { ShortcutCommand::NavigateBack, "navigateBack"sv, "Back"sv, NAVIGATION, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::NavigateForward, "navigateForward"sv, "Forward"sv, NAVIGATION, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::Reload, "reload"sv, "Reload"sv, NAVIGATION, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::ReloadBypassingCache, "reloadBypassingCache"sv, "Reload without the cache"sv, NAVIGATION, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::OpenFile, "openFile"sv, "Open file"sv, NAVIGATION, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::FindInPage, "findInPage"sv, "Find in page"sv, NAVIGATION, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::FindNext, "findNext"sv, "Find next"sv, NAVIGATION, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::FindPrevious, "findPrevious"sv, "Find previous"sv, NAVIGATION, Rebindable::Yes, Reserved::No },

    { ShortcutCommand::ToggleSidebar, "toggleSidebar"sv, "Show or hide the sidebar"sv, VIEW, Rebindable::Yes, Reserved::Yes },
    { ShortcutCommand::ToggleBookmarksBar, "toggleBookmarksBar"sv, "Show or hide the bookmarks bar"sv, VIEW, Rebindable::Yes, Reserved::Yes },
    { ShortcutCommand::ZoomIn, "zoomIn"sv, "Zoom in"sv, VIEW, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::ZoomOut, "zoomOut"sv, "Zoom out"sv, VIEW, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::ResetZoom, "resetZoom"sv, "Actual size"sv, VIEW, Rebindable::Yes, Reserved::No },

    { ShortcutCommand::ToggleBookmark, "toggleBookmark"sv, "Bookmark this page"sv, BOOKMARKS_AND_HISTORY, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::BookmarkAllTabs, "bookmarkAllTabs"sv, "Bookmark all tabs"sv, BOOKMARKS_AND_HISTORY, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::ManageBookmarks, "manageBookmarks"sv, "Manage bookmarks"sv, BOOKMARKS_AND_HISTORY, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::ViewHistory, "viewHistory"sv, "History"sv, BOOKMARKS_AND_HISTORY, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::ViewDownloads, "viewDownloads"sv, "Downloads"sv, BOOKMARKS_AND_HISTORY, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::ClearBrowsingData, "clearBrowsingData"sv, "Clear browsing data"sv, BOOKMARKS_AND_HISTORY, Rebindable::Yes, Reserved::No },

    { ShortcutCommand::OpenSettings, "openSettings"sv, "Settings"sv, TOOLS, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::OpenTaskManager, "openTaskManager"sv, "Task manager"sv, TOOLS, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::ToggleDevTools, "toggleDevTools"sv, "Developer tools"sv, TOOLS, Rebindable::Yes, Reserved::No },
    { ShortcutCommand::ViewSource, "viewSource"sv, "View source"sv, TOOLS, Rebindable::Yes, Reserved::No },

    { ShortcutCommand::Undo, "undo"sv, "Undo"sv, EDITING, Rebindable::No, Reserved::No },
    { ShortcutCommand::Redo, "redo"sv, "Redo"sv, EDITING, Rebindable::No, Reserved::No },
    { ShortcutCommand::Cut, "cut"sv, "Cut"sv, EDITING, Rebindable::No, Reserved::No },
    { ShortcutCommand::Copy, "copy"sv, "Copy"sv, EDITING, Rebindable::No, Reserved::No },
    { ShortcutCommand::Paste, "paste"sv, "Paste"sv, EDITING, Rebindable::No, Reserved::No },
    { ShortcutCommand::PasteAndMatchStyle, "pasteAndMatchStyle"sv, "Paste and match style"sv, EDITING, Rebindable::No, Reserved::No },
    { ShortcutCommand::SelectAll, "selectAll"sv, "Select all"sv, EDITING, Rebindable::No, Reserved::No },
};

static CommandDefinition const& definition(ShortcutCommand command)
{
    for (auto const& definition : COMMANDS) {
        if (definition.command == command)
            return definition;
    }
    VERIFY_NOT_REACHED();
}

static QList<QKeySequence> default_shortcuts(ShortcutCommand command)
{
    switch (command) {
    case ShortcutCommand::NewTab:
        return { QKeySequence(Qt::CTRL | Qt::Key_T) };
    case ShortcutCommand::NewWindow:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::New);
    case ShortcutCommand::NewPrivateWindow:
        return { QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N) };
    case ShortcutCommand::ReopenClosedTab:
        return { QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_T) };
    case ShortcutCommand::CloseTab: {
        auto shortcuts = QKeySequence::keyBindings(QKeySequence::StandardKey::Close);
#if !defined(AK_OS_MACOS)
        QKeySequence control_f4(Qt::CTRL | Qt::Key_F4);
        if (!shortcuts.contains(control_f4))
            shortcuts.append(control_f4);
#endif
        return shortcuts;
    }
    case ShortcutCommand::NextTab:
        return {
            QKeySequence(Qt::CTRL | Qt::Key_PageDown),
            QKeySequence(Qt::CTRL | Qt::Key_Tab),
#if defined(AK_OS_MACOS)
            QKeySequence(Qt::META | Qt::Key_Tab),
            QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_BracketRight),
            QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Right),
#endif
        };
    case ShortcutCommand::PreviousTab:
        return {
            QKeySequence(Qt::CTRL | Qt::Key_PageUp),
            QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Tab),
#if defined(AK_OS_MACOS)
            QKeySequence(Qt::META | Qt::SHIFT | Qt::Key_Tab),
            QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_BracketLeft),
            QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Left),
#endif
        };
    case ShortcutCommand::SearchTabs:
        return { QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_A) };
    case ShortcutCommand::Quit:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::Quit);

    case ShortcutCommand::FocusAddressBar:
        return { QKeySequence(Qt::CTRL | Qt::Key_L), QKeySequence(Qt::ALT | Qt::Key_D) };
    case ShortcutCommand::MoveFocus:
        return { QKeySequence(Qt::Key_F6) };
    case ShortcutCommand::NavigateBack:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::Back);
    case ShortcutCommand::NavigateForward:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::Forward);
    case ShortcutCommand::Reload:
        return { QKeySequence(Qt::CTRL | Qt::Key_R), QKeySequence(Qt::Key_F5) };
    case ShortcutCommand::ReloadBypassingCache:
#if defined(AK_OS_MACOS)
        return { QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_R), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R) };
#else
        return { QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R), QKeySequence(Qt::CTRL | Qt::Key_F5) };
#endif
    case ShortcutCommand::OpenFile:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::Open);
    case ShortcutCommand::FindInPage:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::Find);
    case ShortcutCommand::FindNext:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::FindNext);
    case ShortcutCommand::FindPrevious:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::FindPrevious);

    case ShortcutCommand::ToggleSidebar:
#if defined(AK_OS_MACOS)
        return { QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_S) };
#else
        return { QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S) };
#endif
    case ShortcutCommand::ToggleBookmarksBar:
        return { QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_B) };
    case ShortcutCommand::ZoomIn: {
        auto shortcuts = QKeySequence::keyBindings(QKeySequence::StandardKey::ZoomIn);
        QKeySequence control_equal(Qt::CTRL | Qt::Key_Equal);
        if (!shortcuts.contains(control_equal))
            shortcuts.append(control_equal);
        return shortcuts;
    }
    case ShortcutCommand::ZoomOut:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::ZoomOut);
    case ShortcutCommand::ResetZoom:
        return { QKeySequence(Qt::CTRL | Qt::Key_0) };

    case ShortcutCommand::ToggleBookmark:
        return { QKeySequence(Qt::CTRL | Qt::Key_D) };
    case ShortcutCommand::BookmarkAllTabs:
        return { QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_D) };
    case ShortcutCommand::ManageBookmarks:
#if defined(AK_OS_MACOS)
        return { QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_B) };
#else
        return { QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_O) };
#endif
    case ShortcutCommand::ViewHistory:
#if defined(AK_OS_MACOS)
        return { QKeySequence(Qt::CTRL | Qt::Key_Y) };
#else
        return { QKeySequence(Qt::CTRL | Qt::Key_H) };
#endif
    case ShortcutCommand::ViewDownloads:
#if defined(AK_OS_MACOS)
        return { QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_L) };
#else
        return { QKeySequence(Qt::CTRL | Qt::Key_J) };
#endif
    case ShortcutCommand::ClearBrowsingData:
#if defined(AK_OS_MACOS)
        return { QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Backspace) };
#else
        return { QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Delete) };
#endif

    case ShortcutCommand::OpenSettings:
#if defined(AK_OS_MACOS)
        return QKeySequence::keyBindings(QKeySequence::StandardKey::Preferences);
#else
        return { QKeySequence(Qt::CTRL | Qt::Key_Comma) };
#endif
    case ShortcutCommand::OpenTaskManager:
        return { QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_M) };
    case ShortcutCommand::ToggleDevTools:
        return {
            QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_I),
            QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C),
            QKeySequence(Qt::Key_F12),
        };
    case ShortcutCommand::ViewSource:
#if defined(AK_OS_MACOS)
        return { QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_U) };
#else
        return { QKeySequence(Qt::CTRL | Qt::Key_U) };
#endif

    case ShortcutCommand::Undo:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::Undo);
    case ShortcutCommand::Redo:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::Redo);
    case ShortcutCommand::Cut:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::Cut);
    case ShortcutCommand::Copy:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::Copy);
    case ShortcutCommand::Paste:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::Paste);
    case ShortcutCommand::PasteAndMatchStyle:
#if defined(AK_OS_MACOS)
        return { QKeySequence(Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_V), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V) };
#else
        return { QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V) };
#endif
    case ShortcutCommand::SelectAll:
        return QKeySequence::keyBindings(QKeySequence::StandardKey::SelectAll);
    }
    VERIFY_NOT_REACHED();
}

// A shortcut the user chose replaces the command's defaults, unless Qt can't read it.
static QList<QKeySequence> current_shortcuts(ShortcutCommand command)
{
    auto const& command_definition = definition(command);
    if (command_definition.rebindable == Rebindable::No)
        return default_shortcuts(command);

    auto keybinding = Application::settings().keybindings().get(command_definition.id);
    if (!keybinding.has_value())
        return default_shortcuts(command);
    if (keybinding->is_empty())
        return {};

    auto shortcut = QKeySequence::fromString(qstring_from_ak_string(*keybinding), QKeySequence::PortableText);
    if (shortcut.isEmpty())
        return default_shortcuts(command);
    return { shortcut };
}

static Vector<QPointer<QAction>>& actions_with_command_shortcuts()
{
    static Vector<QPointer<QAction>> actions;
    return actions;
}

void set_command_shortcuts(QAction& action, ShortcutCommand command)
{
    auto& actions = actions_with_command_shortcuts();
    actions.remove_all_matching([](auto const& tracked_action) { return tracked_action.isNull(); });
    if (!any_of(actions, [&](auto const& tracked_action) { return tracked_action == &action; }))
        actions.append(&action);

    action.setProperty(SHORTCUT_COMMAND_PROPERTY, to_underlying(command));
    action.setShortcuts(current_shortcuts(command));
}

void clear_command_shortcuts(QAction& action)
{
    action.setProperty(SHORTCUT_COMMAND_PROPERTY, QVariant {});
    action.setShortcuts({});
}

void update_command_shortcuts()
{
    auto& actions = actions_with_command_shortcuts();
    actions.remove_all_matching([](auto const& tracked_action) { return tracked_action.isNull(); });

    for (auto const& action : actions) {
        auto command = action->property(SHORTCUT_COMMAND_PROPERTY);
        if (command.isValid())
            action->setShortcuts(current_shortcuts(static_cast<ShortcutCommand>(command.toInt())));
    }
}

bool is_reserved_shortcut(QKeyEvent const& event)
{
    auto modifiers = event.modifiers() & (Qt::ControlModifier | Qt::ShiftModifier | Qt::AltModifier | Qt::MetaModifier);
    // Qt reports Shift+Tab as a key of its own.
    auto key = event.key() == Qt::Key_Backtab ? Qt::Key_Tab : static_cast<Qt::Key>(event.key());
    QKeySequence pressed(QKeyCombination(modifiers, key));

    for (auto const& command_definition : COMMANDS) {
        if (command_definition.reserved == Reserved::No)
            continue;
        if (current_shortcuts(command_definition.command).contains(pressed))
            return true;
    }
    return false;
}

// Qt's standard shortcuts include keys that only some keyboards have, such as a New or Zoom In key. They still work, but
// Settings leaves them out, as their names would read like words rather than keys.
static bool is_special_keyboard_key(QKeySequence const& shortcut)
{
    return shortcut[0].key() >= Qt::Key_Back;
}

Vector<WebView::KeybindingCommand> keybinding_commands()
{
    Vector<WebView::KeybindingCommand> commands;
    commands.ensure_capacity(array_size(COMMANDS));

    for (auto const& command_definition : COMMANDS) {
        Vector<String> shortcuts;
        for (auto const& shortcut : default_shortcuts(command_definition.command)) {
            if (!is_special_keyboard_key(shortcut))
                shortcuts.append(ak_string_from_qstring(shortcut.toString(QKeySequence::PortableText)));
        }

        commands.unchecked_append(WebView::KeybindingCommand {
            .id = MUST(String::from_utf8(command_definition.id)),
            .name = MUST(String::from_utf8(command_definition.name)),
            .category = MUST(String::from_utf8(command_definition.category)),
            .default_shortcuts = move(shortcuts),
            .rebindable = command_definition.rebindable == Rebindable::Yes,
        });
    }
    return commands;
}

}
