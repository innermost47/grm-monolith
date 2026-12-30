// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/visit/VisitScenes.h"

const std::vector<instrument::VisitScene> &VisitScenes::all()
{
	using instrument::MainView;
	static const std::vector<instrument::VisitScene> scenes{
		{"Before the show", "Four instruments made of matter, and the room they stand in. None of it was recorded: wood, metal, skin and air are "
							"solved while they sound. A minute behind the curtain, then the artist takes a seat."},
		{"This is an instrument", "The white points can be pulled: the body grows, the hand strikes elsewhere, and the sound changes because the matter did. "
								  "The artist can try, here and now.",
		 MainView::Overview, "m*_body", true, true},
		{"They listen to each other", "A thread between two bodies carries what one feels to the other, and back. Pulled up, it lets a body that nobody "
									  "touches begin to sound.",
		 MainView::Overview, "Sympathy", true, true},
		{"They stand somewhere", "The room has a size and walls of stone, wood or cloth. Each instrument has its place there, near the listener or far away.",
		 MainView::Overview, "Room picture", true, true},
		{"Someone plays", "A keyboard, or a track for each instrument: steps, a piano roll, the line of a drone, the strings of a tanpura. "
						  "The four tracks need not have the same length.",
		 MainView::Overview, "Sequencer dock"},
		{"A hand on the knobs", "A gesture moves one setting, or several, on one instrument or on all four: a wave, or any curve the artist draws.",
		 MainView::Gestures, "Gestures"},
		{"And behind each of them", "Focus opens one instrument whole: its body, its strings, its breath. There is a lot to find there, and nothing that "
									"must be known to begin.",
		 MainView::Focus, "Focus"},
		{"The way back", "Home keeps six songs, the folders, the controllers and this visit. The two arrows at the top of the window take back what was done.",
		 MainView::Overview, "Home"},
		{"The artist takes a seat", "The evening can open with a raga: a sitar, a tanpura, then a tabla, all of it there to be opened and changed. "
									  "Or with the silence before the first note."}};
	return scenes;
}
