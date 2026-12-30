// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/shell/Modal.h"
#include "widgets/shell/Popover.h"
#include "widgets/shell/RowList.h"
#include "widgets/modules/SoundShelf.h"

// The sounds of a shelf, by category or by what is typed. A click takes one and the browser stays, so that they are compared
// by ear; the user's are saved, renamed, moved to a category of their own and deleted from here.
class SoundBrowser final : public juce::Component, private juce::KeyListener
{
public:
	using Present = std::function<void(std::unique_ptr<Modal>)>;
	SoundBrowser(std::shared_ptr<SoundShelf> shelf, Present present);
	~SoundBrowser() override;
	static std::unique_ptr<Popover> open(juce::Component &from, std::shared_ptr<SoundShelf> shelf, Present present);

	std::function<void()> onDone; // chosen for good: it can close
	void refresh();				  // the shelf has changed
	void saveNew(bool together = false);
	juce::PopupMenu menuOf(const instrument::SoundEntry &entry); // of one of the user's; each line does what it says

	void paint(juce::Graphics &g) override;
	void paintOverChildren(juce::Graphics &g) override;
	void resized() override;

	static constexpr const char *ALL = "All", *MINE = "The artist's";

private:
	using juce::Component::keyPressed;
	bool keyPressed(const juce::KeyPress &key, juce::Component *) override;
	void listCategories();
	void listSounds(bool followSelection = false);
	bool matches(const instrument::SoundEntry &entry) const;
	bool take(int row);
	bool take(const instrument::SoundEntry &entry);
	juce::PopupMenu keepings(); // when there are two things to keep
	void rename(const juce::String &name);
	void move(const juce::String &name, const juce::String &category);
	void moveToNew(const juce::String &name);
	void remove(const juce::String &name);
	void ask(const juce::String &title, const juce::String &message, const juce::String &button, const juce::String &first, std::function<void(const juce::String &)> then);
	void tell(const juce::String &message);
	juce::StringArray categories(bool mineOnly) const;
	std::function<void()> guarded(std::function<void()> then);

	const std::shared_ptr<SoundShelf> shelf;
	const Present present;
	std::vector<instrument::SoundEntry> all, shown;
	juce::String category{ALL};
	juce::TextEditor search;
	juce::TextButton save;
	RowList shelves{"Categories"}, sounds{"Sounds"};
	juce::Rectangle<int> foot;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SoundBrowser)
};
