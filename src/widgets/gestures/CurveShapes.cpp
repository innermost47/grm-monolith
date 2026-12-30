// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/gestures/CurveShapes.h"
#include "widgets/rolls/phrase/PhraseCurve.h"
#include "widgets/sequencer/tracks/TrackKnobs.h"
#include "core/gestures/GestureShapes.h"
#include "core/rolls/PhraseEdit.h"
#include "style/MenuPlace.h"

using instrument::GestureShapes;
using instrument::Phrase;
using instrument::PhraseEdit;

CurveShapes::CurveShapes(PhraseSheet &shared, const TrackKnobs &controls, PhraseCurve &board)
	: juce::TextButton("Shapes"), sheet(shared), knobs(controls), curve(board)
{
	setName("Curve shapes");
	setTooltip("Flat, reset, and ready-made movements, in the selection or in the whole phrase");
	onClick = [this]
	{
		curve.takeHand();
		menu().showMenuAsync(ui::menuOptions(*this));
	};
}

juce::PopupMenu CurveShapes::menu()
{
	juce::PopupMenu list;
	const int target = curve.getTarget();
	const auto add = [&, safe = juce::Component::SafePointer<CurveShapes>(this), pattern = sheet.getPattern()](const char *name, auto action, bool active = true)
	{
		list.addItem(name, active && !sheet.isLocked(target), false, [safe, pattern, target, action]
		{
			if (safe && safe->isShowing() && safe->curve.getTarget() == target && safe->sheet.getPattern() == pattern && !safe->sheet.isLocked(target))
				action(*safe, target);
		});
	};
	list.addSectionHeader(knobs.control(target).label);
	add("Reset: give the knob back", [](CurveShapes &button, int lane)
	{
		button.sheet.confirmErase(PhraseEdit::lane(lane));
	}, !sheet.drawn().curve(target).empty());
	add("Flat, where the knob stands", [](CurveShapes &button, int lane)
	{
		const auto span = button.sheet.stretch();
		const float level = button.knobs.travel(lane);
		button.sheet.edit(PhraseSheet::Touched::Curves, [=](Phrase &p)
		{
			PhraseEdit::write(p, lane, span.first, span.second, {{span.first, level}, {span.second, level}});
		});
	});
	for (const auto *group : {&GestureShapes::of(target), &GestureShapes::common()})
	{
		if (!group->empty())
			list.addSeparator();
		for (auto shape : *group)
			add(shape.name, [shape](CurveShapes &button, int lane)
			{
				const auto span = button.sheet.stretch();
				const double bar = button.sheet.grid().barQuarters();
				button.sheet.edit(PhraseSheet::Touched::Curves, [=](Phrase &p)
				{
					GestureShapes::write(p, lane, shape, span.first, span.second, bar, 0.0f, 1.0f);
				});
			});
	}
	return list;
}
