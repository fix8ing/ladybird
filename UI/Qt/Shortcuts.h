/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Vector.h>

class QAction;
class QKeyEvent;

namespace WebView {

struct KeybindingCommand;

}

namespace Ladybird {

enum class ShortcutCommand {
    NewTab,
    NewWindow,
    NewPrivateWindow,
    ReopenClosedTab,
    CloseTab,
    NextTab,
    PreviousTab,
    SearchTabs,
    Quit,

    FocusAddressBar,
    MoveFocus,
    NavigateBack,
    NavigateForward,
    Reload,
    ReloadBypassingCache,
    OpenFile,
    FindInPage,
    FindNext,
    FindPrevious,

    ToggleSidebar,
    ToggleBookmarksBar,
    ZoomIn,
    ZoomOut,
    ResetZoom,

    ToggleBookmark,
    BookmarkAllTabs,
    ManageBookmarks,
    ViewHistory,
    ViewDownloads,
    ClearBrowsingData,

    OpenSettings,
    OpenTaskManager,
    ToggleDevTools,
    ViewSource,

    Undo,
    Redo,
    Cut,
    Copy,
    Paste,
    PasteAndMatchStyle,
    SelectAll,
};

// The action takes the command's shortcuts, and takes them again whenever the user changes them in Settings.
void set_command_shortcuts(QAction&, ShortcutCommand);
void clear_command_shortcuts(QAction&);
void update_command_shortcuts();

// Some commands manage tabs, windows, or the browser's own controls, so their shortcuts reach the browser even while a
// page has focus, rather than after the page chose not to handle the key.
bool is_reserved_shortcut(QKeyEvent const&);

Vector<WebView::KeybindingCommand> keybinding_commands();

}
