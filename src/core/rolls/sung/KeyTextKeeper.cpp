// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/sung/KeyTextKeeper.h"
#include <utility>
#include "core/rolls/sung/SongText.h"
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	KeyTexts::Shared KeyTextKeeper::read(const Phrase &phrase, double bar)
	{
		auto text = std::make_shared<KeyText>();
		int line = -1;
		const SongText song(phrase, bar);
		for (const auto &one : song.all())
			text->syllables.push_back({one.word, std::exchange(line, one.line) != one.line, one.note == SongText::WAITS});
		return text;
	}

	void KeyTextKeeper::follow(bool recording)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			auto &old = seen[static_cast<std::size_t>(m)];
			const auto heard = data.heardOn(m), pattern = heard.valid() ? heard : data.shown(m);
			if (recording && pattern == old.pattern)
				continue;
			const auto phrase = data.phrases.get(pattern);
			const double bar = data.trackGrid(pattern).barQuarters();
			if (pattern == old.pattern && phrase == old.phrase && bar == old.bar)
				continue;
			old = {pattern, phrase, bar};
			texts.set(m, phrase != nullptr ? read(*phrase, bar) : nullptr);
		}
	}
}
