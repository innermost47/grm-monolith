// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/LidFilter.h"
#include <atomic>
#include <memory>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/CoreConstants.hpp"
#include "core/KeyboardVoices.h"
#include "core/KeyDelay.h"
#include "core/GlidingValue.h"
#include "core/LightMeter.h"
#include "core/MixerChannels.h"
#include "core/MixerConstants.hpp"
#include "core/OutputStage.h"
#include "core/QuietGate.h"
#include "core/RoomDSP.h"
#include "core/SharedBridge.h"
#include "core/ChikariStrings.h"
#include "core/VoiceCompressor.h"
#include "models/BreathReading.hpp"
#include "models/Model.hpp"
#include "models/StepTouch.hpp"
#include "models/OutputBuses.hpp"
#include "models/MixLevels.hpp"
#include "models/TransportState.hpp"

namespace instrument
{
	// Real-time audio engine: voice allocation, mixing, room and master stage; each module's own stem for the
	// host's extra outputs (dry, panned, through its own never-clipping stage).
	class Engine
	{
	public:
		void prepare(double sampleRate, int samplesPerBlock, unsigned stems = 0);
		// Immediately silences every voice and clears all room, compressor and meter state.
		void reset();
		// Applies a solved model. Models solved for another sample rate are rejected (returns false).
		bool updateModel(const Model &model);
		// The faders alone have moved since.
		void setLevels(const MixLevels &moved);
		bool acceptsStep(int i) const
		{
			return i >= 0 && i < NUM_MODULES && model.modules[i].sequencerEnabled && !model.modules[i].autoTanpura;
		}
		// What a key does on a module: it plays its melody, or strikes the open strings beside it (chikari, tarab). A key under a
		// sitar's melody that has neither is silent, as on the keyboard.
		bool sings(int module, int note) const { return model.noteMaps[module].melodyKey(note); }
		bool strikes(int module, int note) const { return model.noteMaps[module].openKey(note); }
		void strikeSequencerModule(int moduleIdx, int noteNum, float velocity); // the melody goes on
		// The keys a track holds together, as a hand would on the keyboard.
		void pressSequencerKey(int moduleIdx, int noteNum, float velocity);
		void releaseSequencerKey(int moduleIdx, int noteNum);
		bool keepsDriving(int module) const { return drivesHeldNote(model.modules[module].exciter); }
		// Sequencer track `moduleIdx` plays `noteNum` with its module's exciter, until releaseSequencerModule.
		void triggerSequencerModule(int moduleIdx, int noteNum, float velocity, const StepTouch &touch = {});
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
		// The modules the mixer leaves heard, one bit each: the others fade out, and still shake their neighbours.
		void setHeard(unsigned modules) { heard = modules; }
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

		float getModulePeakL(int i) const { return (i >= 0 && i < NUM_MODULES) ? modulePeaksL[i].load() : 0.0f; }
		float getModulePeakR(int i) const { return (i >= 0 && i < NUM_MODULES) ? modulePeaksR[i].load() : 0.0f; }
		// Audio thread: the notes of the keyboard and of the tracks that still sound.
		int soundingNotes() const { return voices.size() + trackVoices.size(); }
		float getMasterPeakL() const { return masterPeakL.load(); }
		float getMasterPeakR() const { return masterPeakR.load(); }
		// The strokes a module's drum has received since the last call, one bit per key: for the one view that shows them.
		BreathReading breath(int module) const { return {moduleAir[module].load(std::memory_order_relaxed), moduleInhales[module].load(std::memory_order_relaxed)}; }
		unsigned takeStrokes(int module) { return struckKeys[module].exchange(0u, std::memory_order_relaxed); }
		float roomNote(int module, int voice) const { return roomNotes[module][voice].load(std::memory_order_relaxed) - 1.0f; }
		// What sounds now, for the one window that shows it; nullptr when it has the latest.
		const SoundLight *readLight() { return light.read(); }

	private:
		LidFilter lid[NUM_MODULES];
		void mixVoice(ModularVoice &voice, int index, ModuleSignals &modules,
				  double transportPpq, double bpm, double masterGain, double keyGain);
		static void silenceIfBroken(OutputStage &stage, RoomDSP *feedingRoom, double &left, double &right);
		void clearAfterDivergence();
		void renderStem(int module, const ModuleSignals &played, const ModuleSignals &board, double headroomGain, double levelGain,
						double &left, double &right);
		KeyDelay delays;
		void playDelayedKeys(); // once per sample
		void liftKey(int note, float velocity, unsigned modules);
		void playGestures(int note, double strength, unsigned modules);
		void openVoice(int slot); // that keys have just started, -1 for none
		ModularVoice &voiceAt(int slot) // of RENDER_VOICES
		{
			return slot < LINE_SLOT ? (*bank)[slot] : slot == LINE_SLOT ? sequencerVoice : tanpuraVoices[slot - AUTO_SLOT];
		}
		void shine();

		double sampleRate = 48000.0;
		Model model;
		TransportState blockTransport;
		double nextLfoPpq = 0.0;
		PedalLifts pedals{};
		const std::shared_ptr<VoiceBank> bank = std::make_shared<VoiceBank>();
		KeyboardVoices voices{bank}, trackVoices{bank, KeyboardVoices::Player::Track};
		const std::array<KeyboardVoices *, 2> played{&voices, &trackVoices};
		ModularVoice sequencerVoice;
		std::unique_ptr<ModularVoice[]> tanpuraVoices = std::make_unique<ModularVoice[]>(AUTO_WIRES);
		int nextStroke[NUM_MODULES]{}, countdown[NUM_MODULES]{};
		unsigned dronesRolling = EVERY_MODULE, dronesResting = 0, droning = 0; // those of this block
		void followDrones();
		void tickTanpura();
		void triggerTrack(ModularVoice &voice, int slot, int moduleIdx, int noteNum, float velocity, const StepTouch &touch, bool automatic);
		VoiceCompressor voiceCompressors[RENDER_VOICES];
		RoomDSP room;
		// The same room around one module alone, for each separate output the host has enabled: their sum is the
		// main mix before its output stage. Dry until its module asks for the room.
		std::unique_ptr<RoomDSP> stemRooms[NUM_MODULES];
		double stemKeyMix[NUM_MODULES] = {};
		template <class Action>
		void eachRoom(Action action)
		{
			action(room);
			for (auto &stem : stemRooms)
				if (stem)
					action(*stem);
		}
		void configureRooms();
		unsigned heard = MixerChannels::ALL;
		GlidingValue gates[NUM_MODULES], faders[NUM_MODULES], master;
		double levels[NUM_MODULES]{}; // where the faders go: a level that moves never steps
		void landFaders();
		bool silent() const; // no voice, and nothing rings on in a soundboard or its wires
		double masterTarget() const;
		double gateTarget(int module) const { return (heard >> module & 1u) != 0 ? 1.0 : 0.0; }
		double solo[NUM_MODULES]{};
		double bodyShare[NUM_MODULES]{}; // of what is heard, the share the body sends (BodyDesign::listen)
		double tarabSolo[NUM_MODULES]{}, tarabLevel[NUM_MODULES]{};
		double boardLeft[NUM_MODULES]{}, boardRight[NUM_MODULES]{};
		SharedBridge bridges[NUM_MODULES];
		FreeStrings freeStrings[NUM_MODULES];
		TarabStrings sympatheticWires[NUM_MODULES];
		ChikariStrings drones[NUM_MODULES];
		// One per module: its soundboard, free strings, sympathetic wires and drones.
		QuietGate rigs[NUM_MODULES];
		void configureBridges();
		void exchangeBridgeMotion();
		bool roomPrepared = false;
		OutputStage output;
		OutputStage stemOutputs[NUM_MODULES];
		bool divergence = false; // a module diverged during this sample

		float blockModulePeakL[NUM_MODULES] = {0.0f, 0.0f, 0.0f, 0.0f};
		float blockModulePeakR[NUM_MODULES] = {0.0f, 0.0f, 0.0f, 0.0f};
		LightMeter light;
		double blockPower[NUM_MODULES]{};
		int blockSamples = 0;
		float blockPeakL = 0.0f;
		float blockPeakR = 0.0f;

		std::atomic<float> modulePeaksL[NUM_MODULES]{0.0f, 0.0f, 0.0f, 0.0f};
		std::atomic<float> modulePeaksR[NUM_MODULES]{0.0f, 0.0f, 0.0f, 0.0f};
		std::atomic<float> masterPeakL{0.0f};
		std::atomic<float> masterPeakR{0.0f};
		// MIDI + 1 leaves zero for an idle key.
		std::atomic<float> roomNotes[NUM_MODULES][RENDER_VOICES]{};
		std::atomic<unsigned> struckKeys[NUM_MODULES]{};
		std::atomic<float> moduleAir[NUM_MODULES]{-1.0f, -1.0f, -1.0f, -1.0f}; // see BreathReading
		std::atomic<bool> moduleInhales[NUM_MODULES]{};
	};
}
