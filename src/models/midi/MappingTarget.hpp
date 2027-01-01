// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What a control can move: a parameter, by its rank in the registry, or a button (midibutton).
	struct MappingTarget
	{
		enum class Kind { None, Knob, Button };
		Kind kind = Kind::None;
		int index = -1;

		static MappingTarget knob(int index) { return {Kind::Knob, index}; }
		static MappingTarget button(int index) { return {Kind::Button, index}; }
		bool isKnob() const { return kind == Kind::Knob; }
		bool isSet() const { return kind != Kind::None; }
		bool operator==(const MappingTarget &o) const { return kind == o.kind && index == o.index; }
		bool operator!=(const MappingTarget &o) const { return !(*this == o); }
	};
}
