/*
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

namespace Ladybird {

struct VimHintBinding {
    char prefix;
    char suffix;
    char action;
    char const* command;
    char const* description;
};

inline constexpr VimHintBinding vim_hint_bindings[] {
    { 'F', 'w', 'w', "hint --new-window", "Open a link in a new window" },
    { 'F', 't', 't', "hint --new-tab", "Open a link in a new tab" },
    { 'F', 'y', 'y', "hint --yank", "Copy a link URL" },
};

inline constexpr bool is_vim_hint_prefix(char key)
{
    for (auto const& binding : vim_hint_bindings) {
        if (binding.prefix == key)
            return true;
    }
    return false;
}

}
