// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/projects/SessionStateTest.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/projects/SessionState.h"
#include "core/projects/ViewMemory.h"
#include "models/sequencer/SequencerData.h"

namespace grmtest
{
	namespace
	{
		const juce::String PARAMS_TAG = "PARAMS";

		bool expect(bool condition, const char *message)
		{
			std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", message);
			return condition;
		}

		void fillScene(instrument::SequencerData &data, int seed)
		{
			data.bpm.store(97.0f + static_cast<float>(seed));
			for (int t = 0; t < instrument::SEQ_TRACKS; ++t)
			{
				data.tracks[t].mute.store((t + seed) % 3 == 0);
				data.tracks[t].solo.store((t + seed) % 4 == 1);
				for (int s = 0; s < instrument::SEQ_STEPS; ++s)
				{
					data.steps(t)[s].gate.store((s * 7 + t + seed) % 3 == 0);
					data.steps(t)[s].note.store(36 + (s * 5 + t + seed) % 48);
					data.steps(t)[s].velocity.store(0.1f * static_cast<float>(1 + (s + seed) % 9));
				}
			}
		}

		bool sameScene(const instrument::SequencerData &a, const instrument::SequencerData &b)
		{
			if (a.bpm.load() != b.bpm.load())
				return false;
			for (int t = 0; t < instrument::SEQ_TRACKS; ++t)
			{
				if (a.tracks[t].mute.load() != b.tracks[t].mute.load() || a.tracks[t].solo.load() != b.tracks[t].solo.load())
					return false;
				for (int s = 0; s < instrument::SEQ_STEPS; ++s)
				{
					const auto &x = a.steps(t)[s];
					const auto &y = b.steps(t)[s];
					if (x.gate.load() != y.gate.load() || x.note.load() != y.note.load() || std::abs(x.velocity.load() - y.velocity.load()) > 1e-6f)
						return false;
				}
			}
			return true;
		}

		std::unique_ptr<juce::XmlElement> parameterTree(float level)
		{
			auto params = std::make_unique<juce::XmlElement>(PARAMS_TAG);
			auto *p = params->createNewChildElement("PARAM");
			p->setAttribute("id", "coup_level");
			p->setAttribute("value", level);
			return params;
		}

		// Saves `data` as the plugin does, reloads it into a fresh sequencer and returns that sequencer.
		std::unique_ptr<instrument::SequencerData> saveAndReload(const juce::XmlElement &params, const instrument::SequencerData &data, juce::XmlElement &savedOut)
		{
			const juce::XmlElement midi("MIDI_LEARN");
			auto saved = instrument::SessionState::compose(params, *data.toXml(), midi, *instrument::ViewMemory::toXml({}), "Init", false);
			savedOut = *saved;

			auto restored = std::make_unique<instrument::SequencerData>();
			const auto parts = instrument::SessionState::decompose(*juce::parseXML(saved->toString()), PARAMS_TAG);
			if (parts.sequencer)
				restored->fromXml(*parts.sequencer);
			return restored;
		}
	}

	bool SessionStateTest::run()
	{
		bool ok = true;

		// An untouched sequencer has no scene sound to carry the preset name.
		const juce::String name("Keys & Bells");
		const juce::XmlElement empty("SEQUENCER"), midi("MIDI_LEARN");
		instrument::ViewState shown;
		shown.view.store(static_cast<int>(instrument::MainView::Room));
		shown.look.skin.store(instrument::SkinMoss);
		shown.look.skins[2].store(1 + instrument::SkinNight);
		shown.module.store(2);
		shown.mixer.store(true);
		shown.gesture[3].store(6);
		shown.stepsHeight.store(333);
		shown.room.zoom.store(3.5f);
		shown.room.x.store(-1.25f);
		shown.chooseMaster();
		shown.openTake("Untitled/R\xc3\xa2ga & co.wav");
		for (bool dirty : {false, true})
		{
			const auto knobs = parameterTree(-9.0f);
			const auto xml = instrument::SessionState::compose(*knobs, empty, midi, *instrument::ViewMemory::toXml(shown), name, dirty);
			const auto session = instrument::SessionState::decompose(*juce::parseXML(xml->toString()), PARAMS_TAG);
			ok &= expect(session.preset && *session.preset == name && session.presetDirty == dirty &&
						 session.parameters && session.parameters->isEquivalentTo(knobs.get(), false),
						 "preset name and edit flag survive a standalone snapshot without altering the sound");
			instrument::ViewState found;
			if (session.view)
				instrument::ViewMemory::fromXml(*session.view, found);
			ok &= expect(found.look.read() == shown.look.read() && found.look.read().skinOf(2) == instrument::SkinNight && found.look.read().skinOf(0) == instrument::SkinMoss, "the project finds its look again");
			ok &= expect(found.shown() == instrument::MainView::Room && found.module.load() == 2 && found.mixer.load() && found.gesture[3].load() == 6 && found.sequencer.load() &&
							 found.stepsHeight.load() == 333 && found.room.zoom.load() == 3.5f && found.room.x.load() == -1.25f,
						 "the window finds its view, its module, its docks and its gestures again");
			ok &= expect(found.showsMaster() && found.openTake() == shown.openTake() && found.takeReturns.load(), "and the master, and the take that was edited");
			instrument::ViewMemory::fromXml(juce::XmlElement("VIEW"), found);
			ok &= expect(!found.showsMaster() && found.openTake().empty(), "a session from before has neither");
		}

		// Too large for the stack.
		const auto kept = std::make_unique<std::array<instrument::SequencerData, 5>>();
		auto &[original, outdated, newest, fromLegacy, mixer] = *kept;
		fillScene(original, 1);
		juce::XmlElement saved("EMPTY");
		auto restored = saveAndReload(*parameterTree(-3.0f), original, saved);
		ok &= expect(sameScene(original, *restored), "scene, notes, velocities, mutes, solos and tempo survive a save/reload");

		// Several sessions in a row: edit, save, reload, edit again... the latest edit must always win.
		auto params = parameterTree(-3.0f);
		bool latestWins = true;
		for (int session = 2; session < 6; ++session)
		{
			fillScene(original, session);
			auto reloaded = saveAndReload(*params, original, saved);
			latestWins &= sameScene(original, *reloaded);
			params = instrument::SessionState::decompose(saved, PARAMS_TAG).parameters;
		}
		ok &= expect(latestWins, "after several save/reload cycles the latest scene is always the one restored");
		ok &= expect(params->getChildByName("SEQUENCER") == nullptr, "the parameter tree never carries a sequencer copy");

		// A 0.1 session: parameters at the root, an outdated SEQUENCER first, the newest one last.
		fillScene(outdated, 7);
		fillScene(newest, 8);
		auto legacy = parameterTree(2.0f);
		legacy->addChildElement(outdated.toXml().release());
		legacy->addChildElement(newest.toXml().release());
		const auto parts = instrument::SessionState::decompose(*legacy, PARAMS_TAG);
		ok &= expect(!parts.preset && !parts.presetDirty, "legacy sessions do not invent a preset or edits");
		if (parts.sequencer)
			fromLegacy.fromXml(*parts.sequencer);
		ok &= expect(sameScene(newest, fromLegacy), "a 0.1 session with stale copies restores its newest scene");
		ok &= expect(parts.parameters && parts.parameters->getChildByName("SEQUENCER") == nullptr &&
						 parts.parameters->getChildByName("PARAM") != nullptr,
					 "a 0.1 session's parameters are kept and cleaned of the stale copies");

		// Solo: with no solo every unmuted track plays; with solos only the soloed, unmuted ones do.
		bool soloRule = mixer.isAudible(0) && mixer.isAudible(3);
		mixer.tracks[1].mute.store(true);
		soloRule &= !mixer.isAudible(1) && mixer.isAudible(2);
		mixer.tracks[2].solo.store(true);
		soloRule &= mixer.isAudible(2) && !mixer.isAudible(0) && !mixer.isAudible(3);
		mixer.tracks[2].mute.store(true);
		soloRule &= !mixer.isAudible(2);
		ok &= expect(soloRule, "solo: only soloed tracks play while any is soloed, and a mute always silences");

		return ok;
	}
}
