/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/StringView.h>

namespace Hub {

inline constexpr auto show_vim_link_hints_script = R"js(
((action, browserPage) => {
    const includeFields = action === 'f';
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

    const includeControls = includeFields || browserPage;
    const controls = 'button, select, summary, label, input[type=checkbox], input[type=radio], input[type=button], input[type=submit], input[type=reset], [role=button], [role=tab], [role=switch]';
    const linkProtocols = new Set(['http:', 'https:', 'file:']);
    function isCandidate(element) {
        if (includeFields && isEditable(element))
            return true;
        if (element.matches('a[href]'))
            return linkProtocols.has(element.protocol) || (browserPage && element.protocol === 'about:');
        if (!includeControls || !element.matches(controls) || element.matches(':disabled, [aria-disabled=true]'))
            return false;
        if (element.localName === 'label') {
            const control = element.control;
            return control?.matches('input[type=checkbox], input[type=radio]')
                && !control.matches(':disabled, [aria-disabled=true]') && !visiblePosition(control);
        }
        return true;
    }

    function visiblePosition(link) {
        if (!link.isConnected || !isCandidate(link))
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

    let selector = 'a[href]';
    if (includeControls)
        selector += ', ' + controls;
    if (includeFields)
        selector += ', input, textarea, [contenteditable]';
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
    const prompt = {
        f: 'Select item',
        w: 'Open link in new window',
        t: 'Open link in new tab',
        y: 'Copy link URL',
    }[action];
    const empty = includeFields || browserPage ? 'No visible items' : 'No visible links';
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
            if ((includeFields && isEditable(link)) || link.localName === 'select') {
                link.focus({preventScroll: true});
                return undefined;
            }
            if (link.matches('a[href]') && linkProtocols.has(link.protocol))
                return link.href;
            // Controls activate in the current page without a Hub navigation.
            link.click();
            return undefined;
        },
    };

    window.addEventListener('pagehide', cancel, {once: true});
    document.documentElement.append(host);
})
)js"sv;

}
