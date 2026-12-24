// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

// Kirigami message types and the tooltip of the KDE style show text that looks like HTML as rich text and have no plain-text option.
export function literalText(text) {
	return text.includes("<")
		? `<span>${text.replace(/&/g, "&amp;").replace(/</g, "&lt;")}</span>`
		: text;
}
