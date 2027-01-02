// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/SingerPanel.h"
#include "PluginProcessor.h"
#include "core/player/speech/MouthTable.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/player/speech/VowelMap.h"
#include "core/player/speech/WordReader.h"
#include "models/window/ui.hpp"
#include "models/speech/Pronunciation.hpp"

using instrument::MouthTable;
using instrument::SpokenSounds;
using instrument::SungWord;
using instrument::Syllable;
using instrument::VowelMap;
using instrument::WordReader;

namespace
{
	constexpr int GAP = 6, CHIPS = 32, WORD = 32, BUTTON = 20, TABLE_LEAST = 104, TABLE_MOST = 176, MAP_LEAST = 110, MAP_MOST = 190, MOUTH_LEAST = 120, KNOB = 58;
	constexpr double LEANS = 0.01; // the least a stress moves
}

SingerPanel::SingerPanel(UiContext &context) : ui(context), stress("Stress", {0.0, 1.0, LEANS}, 0.0, [](double v) { return juce::String(juce::roundToInt(100.0 * v)) + " %"; }),
	shape("Shape", {-1.0, 100.0, 1.0}, -1.0, [](double value) { return value < 0.0 ? juce::String("Voice") : juce::String(juce::roundToInt(value)) + "%"; })
{
	setName("Singer");
	const auto &p = ui::palette();
	for (auto *button : {&cords, &puffed, &drawn, &nose, &less})
	{
		button->setName(button->getButtonText());
		button->setMouseClickGrabsKeyboardFocus(false);
		button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(p.goldLight));
		button->setColour(juce::TextButton::textColourOnId, juce::Colour(p.obsidian));
		addAndMakeVisible(button);
	}
	cords.setTooltip("The table shows the consonants during which the cords beat, or those made of air alone.");
	cords.onClick = [this]
	{
		cords.setToggleState(!cords.getToggleState(), juce::dontSendNotification);
		consonants->setNarrow(cords.getToggleState());
	};
	puffed.setTooltip("It lets go with a breath");
	puffed.onClick = [this] { change([this](SungWord &w) { if (auto *s = sound(w)) s->puffed = !s->puffed; }); };
	drawn.setTooltip("Twice as long");
	drawn.onClick = [this] { change([this](SungWord &w) { if (auto *s = sound(w)) s->drawn = !s->drawn; }); };
	nose.setTooltip("The air of the vowel goes by the nose too");
	nose.onClick = [this]
	{
		const auto &table = MouthTable::all();
		change([&](SungWord &w)
		{
			if (auto *s = sound(w))
				if (const int key = table.vowelKey(s->which); key != MouthTable::NONE)
				{
					s->which = static_cast<std::int8_t>(table.vowel(key, s->which == table.vowel(key, false)));
					s->placed = false;
					s->shape = -1;
				}
		});
	};
	less.setTooltip("Takes this sound out of the syllable");
	less.onClick = [this] { remove(); };
	stress.setHelp("How much more breath this syllable gets. The melody keeps its height.");
	stress.onTurn = [this](double v) { change([v](SungWord &w) { w.stress = static_cast<float>(v); }, false); };
	stress.onRelease = [this] { change([](SungWord &) {}); };
	addAndMakeVisible(stress);
	shape.onTurn = [this](double v)
	{
		change([this, v](SungWord &w) { if (auto *s = sound(w)) s->shape = static_cast<std::int8_t>(juce::roundToInt(v)); }, !pulling);
	};
	shape.onGrab = [this] { pulling = true; };
	shape.onRelease = [this] { change([](SungWord &) {}); };
	addAndMakeVisible(shape);
}

void SingerPanel::setModule(int wanted)
{
	if (std::exchange(module, wanted) == wanted)
		return;
	const auto ink = ui::moduleColour(module);
	mouth = std::make_unique<MouthView>(ui, module);
	chips = std::make_unique<SoundChips>(ink);
	consonants = std::make_unique<ConsonantTable>(ink);
	vowels = std::make_unique<VowelBoard>(ink);
	consonants->setNarrow(cords.getToggleState());
	chips->onChoose = [this](Place place) { choosePlace(place); };
	consonants->onPress = [this](int which) { if (which >= 0) setSound(which); };
	vowels->onDrag = [this](instrument::VowelSpot at) { setVowel(at, false); };
	vowels->onLeave = [this] { change([](SungWord &) {}); };
	for (auto *part : std::initializer_list<juce::Component *>{mouth.get(), chips.get(), consonants.get(), vowels.get()})
		addAndMakeVisible(part);
	own.reset();
	sung.reset();
	resized();
	refresh();
}

void SingerPanel::choose(const SungWord *now, bool isLocked)
{
	if (own.has_value() == (now != nullptr) && locked == isLocked && (now == nullptr || *own == *now))
		return;
	const bool other = !pulling && (!own || now == nullptr || own->text != now->text);
	own = now != nullptr ? std::make_optional(*now) : std::nullopt;
	locked = isLocked;
	if (other)
		chosen = {};
	refresh();
}

void SingerPanel::choosePlace(Place place)
{
	chosen = place;
	if (own)
		if (auto *s = sound(*own); s != nullptr && s->which >= 0 && !SpokenSounds::at(s->which).vowel)
		{
			cords.setToggleState(SpokenSounds::at(s->which).voiced, juce::dontSendNotification);
			consonants->setNarrow(cords.getToggleState());
		}
	refresh();
}

Syllable::Sound *SingerPanel::sound(SungWord &w) const
{
	auto &group = SoundChips::group(w.sounds, chosen.part);
	return chosen.index >= 0 && chosen.index < Syllable::MOST ? &group[static_cast<std::size_t>(chosen.index)] : nullptr;
}

void SingerPanel::change(const std::function<void(SungWord &)> &how, bool done)
{
	if (!own || locked || live)
		return;
	const auto before = *own;
	how(*own);
	pulling = !done;
	if (own->holds && !(own->sounds == before.sounds)) // it has a sound of its own from now on
		own->holds = own->sounds.tied = false;
	own->chosen |= !(own->sounds == before.sounds);
	if (own->text.empty() && !own->sounds.silent() && !(own->sounds == before.sounds))
		own->text = WordReader::spell(own->sounds).toStdString();
	if (onChange)
		onChange(*own, done);
	refresh();
}

void SingerPanel::setSound(int which)
{
	const auto put = Syllable::Sound{static_cast<std::int8_t>(which)};
	change([&](SungWord &w)
	{
		if (chosen.part == Part::Vowel) // no place asks for a consonant: the first one opens the syllable, the next shuts it
			chosen = {w.sounds.before[0].which < 0 ? Part::Before : Part::After, 0};
		if (auto *s = sound(w))
			*s = put;
	});
}

void SingerPanel::setVowel(instrument::VowelSpot at, bool done)
{
	change([&](SungWord &w)
	{
		if (chosen.part != Part::Vowel)
			chosen = {};
		if (auto *s = sound(w))
		{
			s->which = static_cast<std::int8_t>(VowelMap::nearest(at));
			s->spot = at;
			s->shape = -1;
			s->placed = !(VowelMap::spotOf(s->which) == at);
			s->puffed = false;
		}
	}, done);
}

void SingerPanel::remove()
{
	change([this](SungWord &w)
	{
		auto &group = SoundChips::group(w.sounds, chosen.part);
		for (auto i = static_cast<std::size_t>(chosen.index); i < group.size(); ++i)
			group[i] = i + 1 < group.size() ? group[i + 1] : Syllable::Sound{};
		chosen = {};
	});
}

void SingerPanel::refresh()
{
	if (chips == nullptr)
		return;
	const auto *now = shown();
	chips->show(now != nullptr ? &now->sounds : nullptr, live ? Place{Part::Vowel, -1} : chosen);
	int which = -1;
	bool vowel = false, there = false, puffs = false, longs = false;
	if (!live && own)
		if (const auto *s = sound(*own); s != nullptr && s->which >= 0)
		{
			which = s->which;
			vowel = SpokenSounds::at(which).vowel;
			there = true;
			puffs = s->puffed;
			longs = s->drawn;
		}
	const bool free = there && !locked;
	const auto &table = MouthTable::all();
	const int key = vowel ? table.vowelKey(which) : MouthTable::NONE;
	puffed.setEnabled(free && !vowel);
	drawn.setEnabled(free);
	nose.setEnabled(free && key != MouthTable::NONE && table.vowel(key, true) != MouthTable::NONE);
	less.setEnabled(free && (!vowel || chosen.index > 0));
	puffed.setToggleState(puffs, juce::dontSendNotification);
	drawn.setToggleState(longs, juce::dontSendNotification);
	nose.setToggleState(key != MouthTable::NONE && which == table.vowel(key, true), juce::dontSendNotification);
	const int path = SpokenSounds::path(which);
	const auto *selected = there ? sound(*own) : nullptr;
	shape.setEnabled(selected && free && path >= 0 && !selected->placed);
	shape.show(selected ? selected->shape : -1);
	shape.setHelp(path < 0 ? "This sound has no alternate gesture." : juce::String(instrument::PRONUNCIATIONS[path].help) + " Double-click to follow the voice.");
	stress.show(now != nullptr ? now->stress : 0.0);
	stress.setEnabled(own.has_value() && !live && !locked);
	consonants->setEnabled(own.has_value() && !live && !locked);
	vowels->setEnabled(own.has_value() && !live && !locked);
	if (!live)
	{
		consonants->light(vowel ? -1 : which);
		vowels->light(vowel ? which : -1);
	}
	repaint();
}

void SingerPanel::advance(double elapsed, bool playing, const SungWord *now)
{
	if (mouth == nullptr)
		return;
	const bool sounds = ui.processor.mouth(module).sounds, was = live;
	live = playing && ui.view.mouthFollows.load();
	const bool other = live && (sung.has_value() != (now != nullptr) || (now != nullptr && !(*sung == *now)));
	if (other)
		sung = now != nullptr ? std::make_optional(*now) : std::nullopt;
	if (other || was != live)
		refresh();
	const int said = ui.processor.says(module);
	if (live)
	{
		const bool vowel = said >= 0 && SpokenSounds::at(said).vowel;
		chips->light(said);
		consonants->light(vowel ? -1 : said);
		vowels->light(vowel ? said : -1);
	}
	else
		chips->light(-1);
	std::optional<Syllable::Sound> still;
	if (!live && own && !(sounds && !playing)) // a hand that plays is watched too
	{
		const auto *s = sound(*own);
		still = s != nullptr && s->which >= 0 ? *s : own->sounds.vowels[0];
	}
	mouth->advance(elapsed, still);
}

void SingerPanel::resized()
{
	if (mouth == nullptr)
		return;
	auto area = getLocalBounds();
	const int rest = area.getHeight() - WORD - CHIPS - BUTTON - 3 * GAP, wanted = TABLE_LEAST + MAP_LEAST + BUTTON + 2 * GAP;
	const bool lists = rest >= wanted; // little room: the syllable and its mouth
	const bool face = !lists || rest >= wanted + MOUTH_LEAST;
	const int spare = juce::jmax(0, rest - wanted - MOUTH_LEAST);
	const int table = lists ? juce::jmin(TABLE_MOST, TABLE_LEAST + spare / 4) : 0, map = lists ? juce::jmin(MAP_MOST, MAP_LEAST + spare / 4) : 0;
	mouth->setVisible(face);
	if (face)
		mouth->setBounds(area.removeFromTop(lists ? rest - table - map - BUTTON - 2 * GAP : rest));
	area.removeFromTop(GAP);
	auto syllable = area.removeFromTop(WORD + CHIPS);
	stress.setBounds(syllable.removeFromRight(KNOB));
	shape.setBounds(syllable.removeFromRight(KNOB));
	word = syllable.removeFromTop(WORD);
	chips->setBounds(syllable.withTrimmedRight(GAP).reduced(0, 1));
	area.removeFromTop(GAP);
	auto row = area.removeFromTop(BUTTON);
	for (auto *button : {&puffed, &drawn, &nose, &less})
		button->setBounds(row.removeFromLeft(getWidth() / 4).reduced(1, 0));
	for (auto *part : std::initializer_list<juce::Component *>{&cords, consonants.get(), vowels.get()})
		part->setVisible(lists);
	tables = {};
	if (!lists)
		return;
	area.removeFromTop(GAP);
	tables = area.removeFromTop(BUTTON);
	cords.setBounds(tables.removeFromRight(104));
	consonants->setBounds(area.removeFromTop(table));
	area.removeFromTop(GAP);
	vowels->setBounds(area.removeFromTop(map));
}

void SingerPanel::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	if (!tables.isEmpty())
		g.drawText("Consonants", tables, juce::Justification::centredLeft);
	const auto *now = shown();
	g.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
	const bool wordless = now == nullptr || now->none();
	g.setColour(juce::Colour(wordless ? p.mediumGrey : p.warmWhite));
	if (wordless)
		g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawText(now == nullptr ? juce::String(live ? "" : "Choose a note") : now->holds ? juce::String("The vowel goes on") : now->none() ? juce::String("Mouth vowel") : juce::String::fromUTF8(now->text.c_str()) + (now->joins ? " -" : ""),
		word, juce::Justification::centredLeft, true);
}
