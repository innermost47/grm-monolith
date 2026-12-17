// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include "../core/PresetManager.h"
#include "../core/EditHistory.h"
#include "../models/ui.hpp"
#include "IconButton.h"
#include "Modal.h"

// Preset selector: Init and the user's own presets, following the loaded one (a pattern's sound, the host). Its button opens the presets' menu: save the loaded preset
// again, save as a new one (asked before replacing another), rename it, delete it (asked first).
class PresetBar : public juce::Component
{
public:
	// `present` shows a dialog over the window (the editor owns it).
	using DialogPresenter = std::function<void(std::unique_ptr<Modal>)>;
	PresetBar(instrument::PresetManager &manager, instrument::EditHistory &history, bool standalone, DialogPresenter present);

	void resized() override;
	void saveShortcut();
	void requestClose(std::function<void()> finish);

private:
	void refresh();
	void choose();
	void showMenu();
	void saveAs(std::function<void()> afterSave = {});
	void renameCurrent();
	void deleteCurrent();
	void saveReplacing(const juce::String &name, const std::function<void()> &afterSave = {});
	// One dialog at a time: a name to type, or a choice to confirm; `then` runs once it is accepted.
	void askName(const juce::String &title, const juce::String &button, const juce::String &initial,
				 std::function<void(const juce::String &)> then);
	void confirm(const juce::String &title, const juce::String &message, const juce::String &button, std::function<void()> then);
	void tell(const juce::String &title, const juce::String &message);

	instrument::PresetManager &presets;
	instrument::EditHistory &edits;
	juce::ComboBox selector;
	IconButton saveButton{ui::IconId::floppyDisk, "Save, rename or delete the preset"};
	DialogPresenter presentDialog;
	int shownProgram = 0, shownCount = 0;
	const bool showEdits;
	bool shownDirty = false;
	juce::VBlankAttachment vblankAttachment;
	static constexpr int SAVE_BUTTON_SIZE = 26;
	static constexpr int SELECTOR_WIDTH = 260;
	static constexpr int GAP = 6;
};
