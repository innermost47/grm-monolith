// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <bitset>
#include <atomic>
#include <memory>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/engine/CoreConstants.hpp"
#include "core/mix/AudioInput.h"
#include "core/feel/FeelBalance.h"
#include "core/feel/FeelFigure.h"
#include "core/engine/KeyboardVoices.h"
#include "core/midi/KeyDelay.h"
#include "core/engine/LightMeter.h"
#include "core/mix/Mixdown.h"
#include "core/modules/ModuleRig.h"
#include "core/engine/Seat.h"
#include "core/mix/VoiceCompressor.h"
#include "core/feel/answer/WrittenHands.h"
#include "models/winds/BreathReading.hpp"
#include "models/feel/FeelReply.hpp"
#include "models/modules/Model.hpp"
#include "models/sequencer/StepTouch.hpp"
#include "models/mix/OutputBuses.hpp"
#include "models/drums/PadStrokes.hpp"
#include "models/sequencer/PatternId.hpp"
#include "models/modules/Players.hpp"
#include "models/feel/Pocket.hpp"
#include "models/mix/MixLevels.hpp"
#include "models/sequencer/TransportState.hpp"

namespace instrument
{
	class AttackField;
	struct SequencerData;
	// Real-time audio engine: who plays what. The keys and the tracks reach the voices of the GRM modules, or the instrument that sits
	// in another place; what they sound goes through the mixdown. A module and its place have the same number.
	class Engine
	{
	public:
		// An instrument takes a place no GRM module holds, or leaves it (nullptr). Never while a block is rendered; before prepare().
		void seat(int place, std::shared_ptr<Instrument> instrument);
		void prepare(double sampleRate, int samplesPerBlock, unsigned stems = 0);
		void listen(AttackField &field, const SequencerData *session = nullptr) { feel = &field; score = session; }
		void showMeters(bool visible) { mixdown.showMeters(visible); }
		// Immediately silences every voice and clears all room, compressor and meter state.
		void reset();
		// Applies a solved model. Models solved for another sample rate are rejected (returns false).
		bool updateModel(const Model &model);
		// The faders alone have moved since.
		void setLevels(const MixLevels &moved);
		unsigned drones() const; // the modules that play by themselves, one bit each
		unsigned hearing(int note) const; // the places that this key plays, one bit each
		unsigned sounding() const;		  // the places that have something to sound: a module switched off or an empty input is nobody
		bool hasBody(int place) const;
		bool acceptsStep(int i) const;
		// What a key does on a module: it plays its melody, or strikes the open strings beside it (chikari, tarab). A key under a
		// sitar's melody that has neither is silent, as on the keyboard.
		bool sings(int i, int note) const { return place::isModule(i) ? model.noteMaps[i].melodyKey(note) : seatOf(i).hears(note); }
		bool strikes(int i, int note) const { return place::isModule(i) && model.noteMaps[i].openKey(note); }
		bool pitched(int track, int key) const;
		// The strokes that Feel adds to what is written (LiveStrokes).
		bool follows() const;				// somebody may
		bool entersNext(int module) const; // it was launched, it waits for its bar and has something to play
		const FeelFigure &heardBy(int module) const;
		bool isBlank(PatternId pattern) const;
		bool addsStrokes(int module) const; // it hears the others and has something written
		double fullness(int module) const;	// see AttackField
		unsigned handsOf(int module) const; // the modules of the same musician, itself included
		const BodyModuleParams &body(int module) const { return model.modules[module]; }
		void addStroke(int module, int key, float velocity, float share = 1.0f); // `share` of what the others would make of that velocity; it leads nobody
		void restLine(int module); // the line of a module lets go, now
		// The hand that plays what is written (LiveStrokes): how free it is, and what it hears of the others.
		double loose(int module) const { return model.place(module).loose; }
		Pocket pocket(int module, const SequencerGrid &grid, double barOrigin) const;
		double crowd(int module) const;
		double rising(int module) const;
		// The next stroke its track asks for comes that many samples later; or it is struck now, before it is asked for.
		void delayStroke(int module, int key, bool chord, int later, int within) { writtenHands.delay(module, key, chord, later, within); }
		void strikeAhead(int module, const HandedStroke &stroke, int within);
		bool takesStroke(int module, int written, HandedStroke stroke); // nothing more to do about it
		AttackField &ears() { return *feel; } // once somebody follows()
		const AttackField &ears() const { return *feel; }
		int accompanyingKey(int track, int key, const std::bitset<MIDI_KEY_COUNT> &busy = {}) const;
		void strikeSequencerModule(int moduleIdx, int noteNum, float velocity, bool locked = false); // the melody goes on
		// The keys a track holds together, as a hand would on the keyboard.
		float writtenEffort(int moduleIdx, float velocity, bool locked);
		void pressSequencerKey(int moduleIdx, int noteNum, float velocity, float contact = static_cast<float>(SEQ_ARTICULATION_INHERIT));
		void releaseSequencerKey(int moduleIdx, int noteNum);
		int strokeGroup(int i, int key) const
		{
			return place::isModule(i) ? KeyboardVoices::groupOf(model, i, key, true) : key;
		}
		bool joinsStrokes(int i) const { return place::isModule(i) && legato(model.modules[i].voicing); }
		bool keepsDriving(int i) const { return place::isModule(i) && drivesHeldNote(model.modules[i].exciter); }
		// Sequencer track `moduleIdx` plays `noteNum` with its module's exciter, until releaseSequencerModule.
		void triggerSequencerModule(int moduleIdx, int noteNum, float velocity, const StepTouch &touch = {}, bool locked = false);
		void releaseSequencerModule(int moduleIdx);
		// The note sounding on sequencer track `moduleIdx` slides to `noteNum` without a new attack; a module that no
		// longer sounds (silenced by the safety net) plays `noteNum` afresh instead.
		void glideSequencerModule(int moduleIdx, int noteNum, float velocity, const StepTouch &touch = {});
		static constexpr unsigned EVERY_MODULE = ~0u;
		void noteOn(int note, float velocity, unsigned modules = EVERY_MODULE); // one bit each
		// A module the window plays: it sounds at once, whatever keys it is given to.
		void ask(int module, int note, float velocity, const StepTouch &touch = {});
		void leave(int module, int note);
		// `velocity` of the lift for the modules played by it; negative: as the key was struck.
		void noteOff(int note, float velocity = -1.0f, unsigned modules = EVERY_MODULE);
		// MIDI sustain (CC 64): defer the body damper until the pedal is released.
		void setSustainPedal(bool down, unsigned modules = EVERY_MODULE);
		void setHeard(unsigned places) { mixdown.setHeard(places); }
		// The tanpuras that may play by themselves, one bit for each module: while the transport runs, and at rest.
		void setDrones(unsigned rolling, unsigned resting) { dronesRolling = rolling; dronesResting = resting; }
		// Gestures the voices of the sequencer follow (nullptr: none). Kept by the caller as long as the engine renders.
		void setGestures(const GestureSource *source);
		void setPedalValue(int value, unsigned modules = EVERY_MODULE);
		// MIDI pitch wheel (14 bits): its upper half pulls the held sitar notes along their pardas (meend).
		void setPitchWheel(int value, unsigned modules = EVERY_MODULE);
		void setModulationWheel(double depth, unsigned modules = EVERY_MODULE); // 0 to 1
		// Aftertouch, 0 to 1: of the whole keyboard, and of one key.
		void setPressure(double amount, unsigned modules = EVERY_MODULE);
		void setKeyPressure(int note, double amount, unsigned modules = EVERY_MODULE);
		void restHands(unsigned modules); // nothing holds them any more: wheels, pressure and pedal are where they rest
		// Renders a whole block (beginBlock + renderRange + endBlock).
		void render(juce::AudioBuffer<float> &buffer);

		// Sample-accurate rendering: a block is rendered in ranges split at its events.
		void changeClock(const TransportState &transport) { blockTransport = transport; }
		void beginBlock(const TransportState &transport = {});
		void renderRange(juce::AudioBuffer<float> &buffer, int startSample, int numSamples);
		void renderRange(const OutputBuses &buses, int startSample, int numSamples);
		void endBlock();

		float getModulePeakL(int i) const { return (i >= 0 && i < place::COUNT) ? mixdown.peakLeft(i) : 0.0f; }
		float getModulePeakR(int i) const { return (i >= 0 && i < place::COUNT) ? mixdown.peakRight(i) : 0.0f; }
		// Audio thread: the notes of the keyboard and of the tracks that still sound.
		int soundingNotes() const { return voices.size() + trackVoices.size() + companions.size(); }
		int ringingWork() const { return bank->work() + answers.work(); } // VOICE_WORK
		bool sounds(int slot, int module) const { return (*bank)[slot].isActive() && (*bank)[slot].sounds(1u << module); }
		void ease(double load) { bank->ease(load); }	 // the share of their time the last blocks took
		float getMasterPeakL() const { return mixdown.masterPeakLeft(); }
		float getMasterPeakR() const { return mixdown.masterPeakRight(); }
		BreathReading breath(int module) const { return {moduleAir[module].load(std::memory_order_relaxed), moduleInhales[module].load(std::memory_order_relaxed)}; }
		PadStrokes padStrokes(int module) const;
		float roomNote(int module, int voice) const { return roomNotes[module][voice].load(std::memory_order_relaxed) - 1.0f; }
		// What sounds now, for the one window that shows it; nullptr when it has the latest.
		const SoundLight *readLight() { return light.read(); }

	private:
		Seat &seatOf(int place) { return seats[static_cast<std::size_t>(place - NUM_MODULES)]; }
		const Seat &seatOf(int place) const { return seats[static_cast<std::size_t>(place - NUM_MODULES)]; }
		template <class Action>
		void eachSeat(unsigned places, Action action) // those taken
		{
			for (int p = NUM_MODULES; p < place::COUNT; ++p)
				if ((places >> p & 1u) != 0 && seatOf(p).taken())
					action(seatOf(p), p);
		}
		void setSeatHands(double HandControls::*control, double value, unsigned places);
		void hearHands(const ModularVoice &voice);
		void mixVoice(ModularVoice &voice, int index, ModuleSignals &modules, double transportPpq, double bpm);
		void radiateRigs(ModuleSignals &boards);
		void clearAfterDivergence();
		KeyDelay delays;
		WrittenHands writtenHands;
		void playWritten(int module, const HandedStroke &stroke);
		float nuance(int module, float velocity, bool locked, double lean);
		double leanNow(int module) const; // see HandedStroke
		double openTo(int track) const;	  // how much of the rhythm of the others comes into its own (FeelMirror)
		void liftWritten(int module, int key, bool chord);
		void playDelayedKeys(); // once per sample
		void pressKey(int note, float velocity, unsigned places, KeyboardVoices::Stroke stroke);
		void liftKey(int note, float velocity, unsigned modules);
		void playGestures(int note, double strength, unsigned modules);
		void openVoice(int slot); // that keys have just started, -1 for none
		ModularVoice &voiceAt(int slot) // of RENDER_VOICES
		{
			return slot < LINE_SLOT ? (*bank)[slot] : slot == LINE_SLOT ? sequencerVoice : slot == ANSWER_SLOT ? answers : tanpuraVoices[slot - AUTO_SLOT];
		}
		void shine();
		template <typename Each>
		void eachVoice(Each &&each)
		{
			for (auto *keys : played)
				for (int slot : *keys)
					each((*keys)[slot]);
			each(sequencerVoice);
			for (int k = 0; k < AUTO_WIRES; ++k)
				each(tanpuraVoices[k]);
			each(answers);
		}

		double sampleRate = 48000.0;
		Model model;
		TransportState blockTransport;
		double nextLfoPpq = 0.0;
		PedalLifts pedals{};
		const std::shared_ptr<VoiceBank> bank = std::make_shared<VoiceBank>();
		KeyboardVoices voices{bank}, trackVoices{bank, KeyboardVoices::Player::Track};
		KeyboardVoices companions{bank, KeyboardVoices::Player::Track};
		const std::array<KeyboardVoices *, 3> played{&voices, &trackVoices, &companions};
		ModularVoice sequencerVoice;
		std::unique_ptr<ModularVoice[]> tanpuraVoices = std::make_unique<ModularVoice[]>(AUTO_WIRES);
		ModularVoice answers; // the instruments that ring because another one is played, once for all its notes
		AnsweringBodies answering;
		void rememberKeys(const ModularVoice &voice);
		int nextStroke[NUM_MODULES]{}, countdown[NUM_MODULES]{};
		unsigned dronesRolling = EVERY_MODULE, dronesResting = 0, droning = 0; // those of this block
		void followDrones();
		void tickTanpura();
		void triggerTrack(ModularVoice &voice, int slot, int moduleIdx, int noteNum, float velocity, const StepTouch &touch, bool automatic);
		VoiceCompressor voiceCompressors[RENDER_VOICES];
		std::array<Seat, place::COUNT - NUM_MODULES> seats;
		AudioInput inputs[input::COUNT];
		Mixdown mixdown;
		bool silent() const; // no voice, and nothing rings on in a soundboard or its wires
		// One per module: its soundboard, free strings, sympathetic wires and drones.
		ModuleRig rigs[NUM_MODULES];
		bool endsNotes(const Model &next, int module) const;
		void configureRigs(unsigned turned, unsigned ended, bool quiet); // one bit for each module that becomes another, and whose notes end
		void exchangeBridgeMotion();
		bool divergence = false; // a module diverged during this sample

		LightMeter light;
		int blockSamples = 0;
		AttackField *feel = nullptr;
		FeelBalance balance; // of the strokes with the drones
		unsigned holding = 0; // the modules that hold a drone now, one bit each
		void weighDrones();
		const SequencerData *score = nullptr;
		std::array<FeelReply, SEQ_TRACKS> replies{};
		int feelClock = 0;
		void followTouch();
		std::uint64_t observed = 0; // the last gesture that was looked at
		std::array<std::uint64_t, SEQ_TRACKS> answered{}; // and the last one each track heard
		bool responding = false;
		bool followsScore(int track) const; // it hears the others, and its pattern plays and is not locked
		Players musicians() const;
		bool canAnswer(int track) const;
		bool fixedPart(int track) const;
		void prepareReply(int track);
		void playReplies();
		void finishReply(int track);
		void liftReply(int track);

		// MIDI + 1 leaves zero for an idle key.
		std::atomic<float> roomNotes[NUM_MODULES][RENDER_VOICES]{};
		std::atomic<unsigned> struckPads[NUM_MODULES][DRUM_PADS]{}; // see PadStrokes
		std::atomic<float> moduleAir[NUM_MODULES]{-1.0f, -1.0f, -1.0f, -1.0f}; // see BreathReading
		std::atomic<bool> moduleInhales[NUM_MODULES]{};
	};
}
