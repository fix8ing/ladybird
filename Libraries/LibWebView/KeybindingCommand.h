/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/String.h>
#include <AK/Vector.h>

namespace WebView {

// A browser command that Settings lists with its keyboard shortcuts. Shortcuts are in Qt's portable text, such as
// "Ctrl+Shift+S", where Ctrl is the Command key on macOS.
struct KeybindingCommand {
    String id;
    String name;
    String category;
    Vector<String> default_shortcuts;
    // The user can't change the shortcuts of some commands, but no other command can take them either.
    bool rebindable { true };
};

}
