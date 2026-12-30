// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/QuantizePill.h"

QuantizePill::QuantizePill(PhraseSheet &of) : MenuPill("Quantize"), sheet(of)
{
	setTooltip("Quantize: brings the notes played by hand to a grid, as they are recorded or after. What was played is kept.");
	onClick = [this]
	{
		auto content = std::make_unique<QuantizePanel>(sheet);
		panel = content.get();
		popover = std::make_unique<Popover>(*this, std::move(content), Popover::Side::Above); // the notes stay in sight
	};
}

void QuantizePill::refresh()
{
	const auto &phrase = sheet.drawn();
	setChoice(QuantizePanel::nameOf(phrase.quantize), "phrase-quantize.svg");
	setEnabled(!sheet.isLocked(instrument::NOTE_LANE));
	if (panel != nullptr && popover->isVisible())
		panel->refresh();
}
