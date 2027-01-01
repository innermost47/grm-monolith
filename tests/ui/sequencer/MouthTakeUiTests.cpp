// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The keyboard as a mouth, recorded in the real window: played, kept as words on notes, read, heard again, undone; over steps, notes and paint.
#include "support/stage/SongStudio.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/winds/VocalConstants.hpp"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	int failures = 0;
	constexpr int LIPS = 36, NOSE = 39, RIDGE = 40, NARROW = 42, AH = 53, EE = 59;

	void check(bool condition, const juce::String &what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
		failures += !condition;
	}

	struct Desk : SongStudio
	{
		explicit Desk(const juce::String &roll = {}) : keys(*processor)
		{
			set(processor->getAPVTS(), "m1_" + juce::String(vocal::MOUTH_KEYS_ID), 1.0f);
			flushChanges();
			if (roll.isNotEmpty())
				enterRoll(*editor, 0, roll);
			frames(*editor);
			keys.settle();
		}
		void wait(double seconds)
		{
			for (double left = seconds; left > 1e-6; left -= 0.01)
			{
				keys.wait(juce::jmin(left, 0.01));
				processor->followTake();
			}
			frames(*editor, 2);
		}
		void down(std::initializer_list<int> which) { for (int key : which) keys.down(key); }
		void up(std::initializer_list<int> which) { for (int key : which) keys.up(key); }
		// "ma", sung on two notes, then "mis".
		void sing()
		{
			press(*editor, "Record");
			press(*editor, "Play");
			wait(0.3);
			down({62, LIPS, NOSE});
			wait(0.1);
			down({AH});
			up({LIPS, NOSE});
			wait(0.3);
			down({64});
			up({62});
			wait(0.3);
			down({LIPS, NOSE});
			up({AH});
			wait(0.1);
			down({EE});
			up({LIPS, NOSE});
			wait(0.3);
			down({RIDGE, NARROW});
			up({EE});
			wait(0.1);
			up({64, RIDGE, NARROW});
			wait(0.2);
			press(*editor, "Play");
			wait(0.1);
		}
		juce::String taken()
		{
			juce::StringArray said;
			for (const auto &n : phrase().notes)
				said.add(juce::String(n.note) + (n.word.holds ? "_" : juce::String::fromUTF8(n.word.text.c_str())));
			return said.joinIntoString(" ");
		}
		VirtualKeyboard keys;
	};

	void played()
	{
		Desk s("Voice roll");
		auto p = s.phrase();
		p.notes.clear();
		s.write(p);
		s.sing();
		check(s.taken() == "62ma 64_ 64mis", "what the mouth said is on the notes it was sung on: " + s.taken());
		const auto notes = s.phrase().notes;
		check(notes.size() == 3 && std::abs(notes[0].end() - notes[1].start) < 0.03 && std::abs(notes[1].end() - notes[2].start) < 0.03, "without a hole between them");
		preview(*s.editor, "mouth-taken.png");
		press(*s.editor, "Words page");
		frames(*s.editor);
		preview(*s.editor, "mouth-taken-words.png");
		press(*s.editor, "Mouth page");
		// Heard again: nobody touches a key.
		s.keys.listen();
		press(*s.editor, "Play");
		s.wait(1.6);
		press(*s.editor, "Play");
		double loud = 0.0;
		for (float v : s.keys.heard())
			loud = std::max<double>(loud, std::abs(v));
		check(loud > 0.01, "played back, it sings by itself");
		s.undo();
		check(s.phrase().notes.empty(), "one undo takes the whole take away");
		s.undo(true);
		check(s.taken() == "62ma 64_ 64mis", "and it comes back");
	}

	void over(const juce::String &roll)
	{
		Desk s(roll);
		if (roll.isEmpty())
			s.data().phrases.restore(s.data().shown(0), nullptr); // the sound brought its Voice roll
		const auto before = s.data().rollOf(s.data().shown(0));
		s.sing();
		const auto kind = s.data().rollOf(s.data().shown(0));
		check(before == (roll.isEmpty() ? RollKind::Steps : roll == "Paint roll" ? RollKind::Paint : RollKind::Piano), "the track starts where it is said to");
		if (roll == "Paint roll")
			return check(kind == RollKind::Paint, "a Paint roll stays what it is");
		check(kind == RollKind::Voice && s.taken().contains("62ma 64_ 64mis") && !s.taken().contains("62 62"), "over " + (roll.isEmpty() ? juce::String("steps") : roll) + ", a Voice roll comes, since words need one: " + s.taken());
		s.undo();
		check(s.data().rollOf(s.data().shown(0)) == before, "undone, the track is what it was");
	}

	void locked()
	{
		Desk s("Voice roll");
		auto p = s.phrase();
		p.notes = {{0.0, 1.0, 60, 0.7f}};
		p.locked[NOTE_LANE] = true;
		s.write(p);
		s.sing();
		check(s.phrase().notes.size() == 1 && s.phrase().notes[0].word.none(), "notes that are locked stay as they were");
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	played();
	over({});
	over("Piano roll");
	over("Paint roll");
	locked();
	std::printf("%d failures\n", failures);
	return failures != 0;
}
