/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/StringView.h>

namespace Hub {

inline constexpr auto show_vim_link_hints_script = R"js(
((fields) => {
    const stateKey = Symbol.for('ladybird.vimLinkHints');
    document[stateKey]?.cancel();
    if (!document.documentElement)
        return;

    const alphabet = 'asdfghjklqwertyuiopzxcvbnm';
    const width = window.innerWidth;
    const height = window.innerHeight;
    const entries = new Map();
    const host = document.createElement('div');
    host.style.cssText = 'all: initial !important; position: fixed !important; inset: 0 !important; z-index: 2147483647 !important; pointer-events: none !important;';
    const overlay = host.attachShadow({mode: 'closed'});

    const textInputTypes = new Set(['text', 'search', 'url', 'tel', 'password']);
    function isEditable(element) {
        if (element.localName === 'input')
            return textInputTypes.has(element.type) && !element.matches(':disabled, [readonly]');
        if (element.localName === 'textarea')
            return !element.matches(':disabled, [readonly]');
        return element.isContentEditable && !element.parentElement?.isContentEditable;
    }

    function visiblePosition(link) {
        if (!link.isConnected || (fields ? !isEditable(link) : !['http:', 'https:', 'file:'].includes(link.protocol)))
            return null;
        if (getComputedStyle(link).visibility !== 'visible' || !link.checkVisibility({opacityProperty: true}))
            return null;
        for (const rect of link.getClientRects()) {
            const left = Math.max(rect.left, 0);
            const top = Math.max(rect.top, 0);
            const right = Math.min(rect.right, width);
            const bottom = Math.min(rect.bottom, height);
            if (left >= right || top >= bottom)
                continue;
            const hit = document.elementFromPoint((left + right) / 2, (top + bottom) / 2);
            if (link.contains(hit))
                return {left, top};
        }
        return null;
    }

    const selector = fields ? 'input, textarea, [contenteditable]' : 'a[href]';
    for (const link of document.querySelectorAll(selector)) {
        const index = entries.size;
        if (index >= alphabet.length ** 2)
            break;
        const position = visiblePosition(link);
        if (!position)
            continue;

        const code = alphabet[Math.floor(index / alphabet.length)] + alphabet[index % alphabet.length];
        const label = document.createElement('span');
        label.textContent = code;
        label.style.cssText = 'position: absolute; color: #211804; background: #ffda68; border: 1px solid #533b0b; border-radius: 3px; padding: 1px 3px; font: bold 13px monospace;';
        label.style.left = Math.max(0, Math.min(position.left, width - 26)) + 'px';
        label.style.top = Math.max(0, Math.min(position.top, height - 20)) + 'px';
        overlay.append(label);
        entries.set(code, {link, label});
    }

    const status = document.createElement('span');
    status.style.cssText = 'position: absolute; right: 12px; bottom: 12px; padding: 5px 8px; background: #201a10; color: #fff; border-radius: 4px; font: 13px sans-serif;';
    const prompt = fields ? 'Focus field' : 'Follow link';
    const empty = fields ? 'No visible editable fields' : 'No visible links';
    const initialStatus = (entries.size ? prompt : empty) + ' · Esc to cancel';
    status.textContent = initialStatus;
    overlay.append(status);

    function cancel() {
        window.removeEventListener('pagehide', cancel);
        host.remove();
        delete document[stateKey];
    }

    document[stateKey] = {
        cancel,
        filter(prefix) {
            for (const [code, {label}] of entries)
                label.hidden = !code.startsWith(prefix);
            status.textContent = prefix ? prompt + ': ' + prefix : initialStatus;
        },
        select(code) {
            const link = entries.get(code)?.link;
            cancel();
            if (!link || !visiblePosition(link))
                return undefined;
            if (fields) {
                link.focus({preventScroll: true});
                return undefined;
            }
            return link.href;
        },
    };

    window.addEventListener('pagehide', cancel, {once: true});
    document.documentElement.append(host);
})
)js"sv;

}
