// Shortcuts are in Qt's portable text, such as "Ctrl+Shift+S". On macOS, Ctrl is the Command key and Meta is Control.
const tabButton = document.querySelector("#tab-button-shortcuts");
const panel = document.querySelector("#tab-shortcuts");

const MODIFIERS = ["Ctrl", "Alt", "Shift", "Meta"];

const KEYS_BY_CODE = {
    Minus: "-",
    Equal: "=",
    BracketLeft: "[",
    BracketRight: "]",
    Backslash: "\\",
    Semicolon: ";",
    Quote: "'",
    Comma: ",",
    Period: ".",
    Slash: "/",
    Backquote: "`",
    ArrowLeft: "Left",
    ArrowRight: "Right",
    ArrowUp: "Up",
    ArrowDown: "Down",
    PageUp: "PgUp",
    PageDown: "PgDown",
    Home: "Home",
    End: "End",
    Insert: "Ins",
    Delete: "Del",
    Backspace: "Backspace",
    Enter: "Return",
    Tab: "Tab",
    Space: "Space",
};

const KEY_LABELS = {
    PgUp: "Page Up",
    PgDown: "Page Down",
    Del: "Delete",
    Ins: "Insert",
    Return: "Enter",
};

const MAC_KEY_LABELS = {
    Left: "←",
    Right: "→",
    Up: "↑",
    Down: "↓",
    Backspace: "⌫",
    Del: "⌦",
    Return: "↩",
    Tab: "⇥",
};

let COMMANDS = [];
let KEYBINDINGS = {};
let MAC_OS = false;
let recording = null;

function parseShortcut(shortcut) {
    // NB: The key itself can be "+", as in "Ctrl++".
    const parts = shortcut.endsWith("++") ? [...shortcut.slice(0, -2).split("+"), "+"] : shortcut.split("+");
    const key = parts.pop();
    const modifiers = MODIFIERS.filter(modifier => parts.includes(modifier));
    return { modifiers, key };
}

function normalizeShortcut(shortcut) {
    const { modifiers, key } = parseShortcut(shortcut);
    return [...modifiers, key].join("+");
}

function formatShortcut(shortcut) {
    if (!shortcut) {
        return "None";
    }

    const { modifiers, key } = parseShortcut(shortcut);
    if (MAC_OS) {
        const symbols = { Meta: "⌃", Alt: "⌥", Shift: "⇧", Ctrl: "⌘" };
        const prefix = ["Meta", "Alt", "Shift", "Ctrl"]
            .filter(modifier => modifiers.includes(modifier))
            .map(modifier => symbols[modifier])
            .join("");
        return prefix + (MAC_KEY_LABELS[key] ?? KEY_LABELS[key] ?? key);
    }
    return [...modifiers, KEY_LABELS[key] ?? key].join("+");
}

function currentShortcuts(command) {
    if (command.rebindable && Object.hasOwn(KEYBINDINGS, command.id)) {
        const shortcut = KEYBINDINGS[command.id];
        return shortcut ? [shortcut] : [];
    }
    return command.defaultShortcuts;
}

function commandUsingShortcut(shortcut, exceptCommand) {
    const normalized = normalizeShortcut(shortcut);
    return COMMANDS.find(
        command =>
            command !== exceptCommand &&
            currentShortcuts(command).some(existing => normalizeShortcut(existing) === normalized)
    );
}

function shortcutFromEvent(event) {
    let key;
    if (/^Key[A-Z]$/.test(event.code)) {
        key = event.code.slice(3);
    } else if (/^Digit\d$/.test(event.code)) {
        key = event.code.slice(5);
    } else if (/^F\d{1,2}$/.test(event.code)) {
        key = event.code;
    } else {
        key = KEYS_BY_CODE[event.code];
    }
    if (!key) {
        return null;
    }

    const pressed = {
        Ctrl: MAC_OS ? event.metaKey : event.ctrlKey,
        Alt: event.altKey,
        Shift: event.shiftKey,
        Meta: MAC_OS ? event.ctrlKey : event.metaKey,
    };
    const modifiers = MODIFIERS.filter(modifier => pressed[modifier]);
    return { modifiers, key, shortcut: [...modifiers, key].join("+") };
}

function stopRecording() {
    if (!recording) {
        return;
    }
    const { button, command } = recording;
    recording = null;
    button.setAttribute("aria-pressed", "false");
    button.textContent = currentShortcuts(command).map(formatShortcut).join(", ") || formatShortcut("");
}

function showRowMessage(row, message) {
    const description = row.querySelector(".description");
    description.textContent = message;
}

function saveKeybinding(command, shortcut) {
    ladybird.sendMessage("setKeybinding", { command: command.id, shortcut });
}

function handleRecordingKey(event, row) {
    const { command } = recording;
    event.preventDefault();
    event.stopPropagation();

    if (["Control", "Shift", "Alt", "Meta"].includes(event.key)) {
        return;
    }

    const noModifiers = !event.ctrlKey && !event.altKey && !event.shiftKey && !event.metaKey;
    if (noModifiers && event.key === "Escape") {
        stopRecording();
        return;
    }
    if (noModifiers && (event.key === "Backspace" || event.key === "Delete")) {
        stopRecording();
        showRowMessage(row, "");
        saveKeybinding(command, "");
        return;
    }

    const pressed = shortcutFromEvent(event);
    if (!pressed) {
        return;
    }

    // A shortcut without Ctrl, Alt, or Command would take a key that is needed for typing.
    const typesText = !pressed.modifiers.some(modifier => modifier !== "Shift") && !/^F\d{1,2}$/.test(pressed.key);
    if (typesText) {
        showRowMessage(row, `Include ${MAC_OS ? "⌘, ⌥, or ⌃" : "Ctrl or Alt"} in the shortcut, or use a function key.`);
        return;
    }

    stopRecording();
    const conflict = commandUsingShortcut(pressed.shortcut, command);
    if (conflict) {
        showRowMessage(row, `${formatShortcut(pressed.shortcut)} is already the shortcut for “${conflict.name}”.`);
        return;
    }

    showRowMessage(row, "");
    saveKeybinding(command, pressed.shortcut);
}

function createRow(command) {
    const row = document.createElement("div");
    row.className = "card-group inline-container control-row";

    const buttonID = `keybinding-${command.id}`;
    const label = document.createElement("label");
    label.htmlFor = buttonID;
    label.textContent = command.name;
    const description = document.createElement("p");
    description.className = "description";
    description.setAttribute("role", "status");
    label.append(description);

    const controls = document.createElement("div");
    controls.className = "keybinding-controls";

    const button = document.createElement("button");
    button.id = buttonID;
    button.className = "secondary-button keybinding-shortcut";
    button.setAttribute("aria-pressed", "false");
    button.title = "Press a new shortcut. Escape cancels, and Backspace removes the shortcut.";

    const reset = document.createElement("button");
    reset.className = "secondary-button row-action";
    reset.textContent = "Reset";
    reset.title = "Use the default shortcut";
    reset.addEventListener("click", () => {
        stopRecording();
        showRowMessage(row, "");
        saveKeybinding(command, null);
    });

    if (command.rebindable) {
        button.addEventListener("click", () => {
            if (recording?.button === button) {
                stopRecording();
                return;
            }
            stopRecording();
            recording = { button, command };
            button.setAttribute("aria-pressed", "true");
            button.textContent = "Press a shortcut…";
        });
        button.addEventListener("keydown", event => {
            if (recording?.button === button) {
                handleRecordingKey(event, row);
            }
        });
        button.addEventListener("blur", () => {
            if (recording?.button === button) {
                stopRecording();
            }
        });
    } else {
        button.disabled = true;
        button.classList.add("row-action");
        reset.hidden = true;
        description.textContent = "This shortcut can’t be changed.";
    }

    controls.append(button, reset);
    row.append(label, controls);
    return { row, button, reset };
}

const rows = new Map();

// NB: Each category's title and card are children of the panel, as other settings are, so searching finds them.
function renderCommands() {
    panel.querySelectorAll(".keybinding-category").forEach(element => element.remove());
    rows.clear();

    const categories = new Map();
    for (const command of COMMANDS) {
        if (!categories.has(command.category)) {
            categories.set(command.category, []);
        }
        categories.get(command.category).push(command);
    }

    for (const [category, commands] of categories) {
        const title = document.createElement("h3");
        title.className = "card-title keybinding-category";
        title.textContent = category;

        const card = document.createElement("div");
        card.className = "card keybinding-category";
        const body = document.createElement("div");
        body.className = "card-body";
        card.append(body);

        for (const command of commands) {
            const { row, button, reset } = createRow(command);
            rows.set(command.id, { command, button, reset });
            body.append(row);
        }
        panel.append(title, card);
    }
    updateRows();
}

function updateRows() {
    for (const { command, button, reset } of rows.values()) {
        if (recording?.command !== command) {
            button.textContent = currentShortcuts(command).map(formatShortcut).join(", ") || formatShortcut("");
        }
        if (command.rebindable) {
            reset.hidden = !Object.hasOwn(KEYBINDINGS, command.id);
        }
    }
}

const loadKeybindingCommands = data => {
    COMMANDS = data.commands || [];
    MAC_OS = !!data.macOS;

    // Only a browser that lets the user change its shortcuts lists them.
    const available = COMMANDS.some(command => command.rebindable);
    tabButton.hidden = !available;
    if (!available) {
        panel.hidden = true;
    }
    renderCommands();
};

const loadSettings = settings => {
    if (!Object.hasOwn(settings, "keybindings")) {
        return;
    }
    KEYBINDINGS = settings.keybindings || {};
    updateRows();
};

document.addEventListener("WebUILoaded", () => {
    ladybird.sendMessage("loadKeybindingCommands");
});

document.addEventListener("WebUIMessage", event => {
    if (event.detail.name === "loadKeybindingCommands") {
        loadKeybindingCommands(event.detail.data);
    } else if (event.detail.name === "loadSettings") {
        loadSettings(event.detail.data);
    }
});
