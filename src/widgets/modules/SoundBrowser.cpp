// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/SoundBrowser.h"
#include "core/projects/PresetLibrary.h"
#include "models/window/ui.hpp"
#include "style/MenuPlace.h"

using instrument::PresetLibrary;
using instrument::SoundEntry;

namespace
{
	constexpr int WIDTH = 600, HEIGHT = 470, BAR = 36, GAP = 10, SHELVES = 180, FOOT = 26, SAVE = 160;
	juce::String quoted(const juce::String &name) { return "\"" + name + "\""; }
	juce::String capital(const juce::String &word) { return word.substring(0, 1).toUpperCase() + word.substring(1); }
}

SoundBrowser::SoundBrowser(std::shared_ptr<SoundShelf> held, Present shows) : shelf(std::move(held)), present(std::move(shows)), save(shelf->keeping() + "...")
{
	setName("Sound browser");
	search.setName("Search");
	search.setFont(juce::FontOptions(ui::Typography{}.regular));
	search.setIndents(10, 9);
	search.setEscapeAndReturnKeysConsumed(false);
	search.onTextChange = [this]
	{
		repaint();
		category = ALL; // what is typed is looked for everywhere
		listSounds(search.isEmpty());
	};
	search.onReturnKey = [this]
	{
		if (sounds.lit() < 0)
			sounds.step(1);
		else if (onDone)
			onDone();
	};
	search.addKeyListener(this); // a text field keeps the arrows for itself
	save.onClick = [this]
	{
		if (shelf->keepingTogether().isEmpty())
			return saveNew();
		auto lines = keepings();
		lines.showMenuAsync(ui::choiceOptions(save, lines));
	};
	shelves.onPick = [this](int row)
	{
		category = shelves.getRows()[static_cast<std::size_t>(row)].text;
		search.setText({}, false);
		listSounds();
	};
	sounds.onPick = [this](int row) { take(row); };
	sounds.onConfirm = [this](int) { if (onDone) onDone(); };
	sounds.onMenu = [this](int row)
	{
		if (const auto &entry = shown[static_cast<std::size_t>(row)]; entry.mine)
		{
			auto menu = menuOf(entry);
			menu.showMenuAsync(ui::choiceOptions(menu, juce::PopupMenu::Options().withParentComponent(getTopLevelComponent()).withMousePosition()));
		}
	};
	for (auto *part : std::initializer_list<juce::Component *>{&search, &save, &shelves, &sounds})
		addAndMakeVisible(part);
	setSize(WIDTH, HEIGHT);
	all = shelf->entries();
	listSounds(true);
}

std::unique_ptr<Popover> SoundBrowser::open(juce::Component &from, std::shared_ptr<SoundShelf> shelf, Present present)
{
	auto content = std::make_unique<SoundBrowser>(std::move(shelf), std::move(present));
	auto &browser = *content;
	auto popover = std::make_unique<Popover>(from, std::move(content));
	browser.onDone = [window = popover.get()] { window->close(); };
	browser.search.grabKeyboardFocus();
	return popover;
}

SoundBrowser::~SoundBrowser() { search.removeKeyListener(this); }

bool SoundBrowser::keyPressed(const juce::KeyPress &key, juce::Component *)
{
	const int way = key.isKeyCode(juce::KeyPress::downKey) ? 1 : key.isKeyCode(juce::KeyPress::upKey) ? -1 : 0;
	if (way != 0)
		sounds.step(way);
	return way != 0;
}

void SoundBrowser::refresh()
{
	all = shelf->entries();
	if (category != ALL && category != MINE && !categories(false).contains(category))
		category = ALL;
	listSounds();
}

juce::StringArray SoundBrowser::categories(bool mineOnly) const
{
	juce::StringArray found, own;
	for (const auto &entry : all)
		if (entry.category.isNotEmpty() && (!mineOnly || entry.mine))
			(entry.mine ? own : found).addIfNotAlreadyThere(entry.category, true);
	own.sortNatural();
	for (const auto &one : own)
		found.addIfNotAlreadyThere(one, true);
	return found;
}

bool SoundBrowser::matches(const SoundEntry &entry) const
{
	if (category == MINE ? !entry.mine : category != ALL && !entry.category.equalsIgnoreCase(category))
		return false;
	for (const auto &word : juce::StringArray::fromTokens(search.getText(), false))
		if (!(entry.name + " " + entry.category).containsIgnoreCase(word))
			return false;
	return true;
}

void SoundBrowser::listCategories()
{
	juce::StringArray names{ALL, MINE};
	names.addArray(categories(false));
	std::vector<RowList::Row> rows;
	int lit = 0;
	for (const auto &name : names)
	{
		const auto held = std::count_if(all.begin(), all.end(), [&](const auto &entry) { return name == ALL || (name == MINE ? entry.mine : entry.category.equalsIgnoreCase(name)); });
		if (name.equalsIgnoreCase(category))
			lit = static_cast<int>(rows.size());
		rows.push_back({name, juce::String(static_cast<int>(held))});
	}
	shelves.setRows(std::move(rows));
	shelves.light(lit);
}

void SoundBrowser::listSounds(bool followSelection)
{
	const auto selected = shelf->selection();
	if (followSelection)
	{
		const auto active = std::find_if(all.begin(), all.end(), selected);
		if (active != all.end())
			category = active->category.isNotEmpty() ? active->category : active->mine ? MINE : ALL;
	}
	listCategories();
	shown.clear();
	std::copy_if(all.begin(), all.end(), std::back_inserter(shown), [this](const auto &entry) { return matches(entry); });
	std::vector<RowList::Row> rows;
	int current = -1;
	for (const auto &entry : shown)
	{
		if (selected(entry))
			current = static_cast<int>(rows.size());
		rows.push_back({entry.name, category == ALL || category == MINE ? entry.category : juce::String(), entry.mine});
	}
	sounds.setRows(std::move(rows));
	sounds.light(current);
	repaint(foot.expanded(0, getHeight()));
}

bool SoundBrowser::take(int row)
{
	const auto entry = shown[static_cast<std::size_t>(row)];
	const auto question = shelf->asks(entry);
	if (question.isEmpty())
		return take(entry);
	present(Modal::choice(entry.name, question, "Replace", guarded([this, entry] { take(entry); })));
	return false;
}

bool SoundBrowser::take(const SoundEntry &entry)
{
	if (shelf->take(entry))
	{
		if (entry.together)
			listSounds();
		return true;
	}
	tell(quoted(entry.name) + " could not be read.");
	refresh();
	return false;
}

std::function<void()> SoundBrowser::guarded(std::function<void()> then)
{
	return [then = std::move(then), alive = juce::Component::SafePointer<SoundBrowser>(this)]
	{
		if (alive != nullptr)
			then();
	};
}

void SoundBrowser::tell(const juce::String &message)
{
	auto dialog = std::make_unique<Modal>(capital(shelf->thing()) + "s");
	dialog->setMessage(message);
	dialog->addButton("OK");
	present(std::move(dialog));
}

void SoundBrowser::ask(const juce::String &title, const juce::String &message, const juce::String &button, const juce::String &first, std::function<void(const juce::String &)> then)
{
	auto dialog = std::make_unique<Modal>(title);
	dialog->setMessage(message);
	auto &field = dialog->addTextField(first);
	dialog->addButton(button, [&field, then = std::move(then), alive = juce::Component::SafePointer<SoundBrowser>(this)]
	{
		if (alive != nullptr && PresetLibrary::legalName(field.getText()).isNotEmpty())
			then(field.getText().trim());
	});
	dialog->addButton("Cancel");
	present(std::move(dialog));
}

juce::PopupMenu SoundBrowser::keepings()
{
	juce::PopupMenu lines;
	lines.addItem(shelf->keeping() + "...", guarded([this] { saveNew(); }));
	lines.addItem(shelf->keepingTogether() + "...", guarded([this] { saveNew(true); }));
	return lines;
}

void SoundBrowser::saveNew(bool together)
{
	const auto home = category == ALL || category == MINE ? juce::String() : category;
	const auto write = [this, home, together](const juce::String &name)
	{
		if (!(together ? shelf->saveTogether(name, home) : shelf->save(name, home)))
			tell("The " + shelf->thing() + " could not be saved under " + quoted(name) + ".");
		else if (home.isEmpty())
			category = MINE;
		search.setText({}, false);
		refresh();
	};
	ask(together ? shelf->keepingTogether() : shelf->keeping(), home.isEmpty() ? "Its name:" : "Its name, in " + quoted(home) + ":", "Save", shelf->proposed(), [this, write](const juce::String &name)
	{
		if (!shelf->holds(name))
			return write(name);
		present(Modal::choice("Replace a " + shelf->thing(), "There is already a " + shelf->thing() + " named " + quoted(PresetLibrary::legalName(name)) + ". Replace it with this one?", "Replace",
							  guarded([write, name] { write(name); })));
	});
}

juce::PopupMenu SoundBrowser::menuOf(const SoundEntry &entry)
{
	juce::PopupMenu menu, places;
	const auto name = entry.name;
	menu.addSectionHeader(name);
	menu.addItem("Rename...", guarded([this, name] { rename(name); }));
	for (const auto &one : categories(false))
		places.addItem(one, true, one.equalsIgnoreCase(entry.category), guarded([this, name, one] { move(name, one); }));
	places.addSeparator();
	places.addItem("No category", true, entry.category.isEmpty(), guarded([this, name] { move(name, {}); }));
	places.addItem("New category...", guarded([this, name] { moveToNew(name); }));
	menu.addSubMenu("Move to", places);
	menu.addSeparator();
	menu.addItem("Delete...", guarded([this, name] { remove(name); }));
	return menu;
}

void SoundBrowser::rename(const juce::String &name)
{
	ask("Rename a " + shelf->thing(), "The new name of " + quoted(name) + ":", "Rename", name, [this, name](const juce::String &to)
	{
		if (!shelf->rename(name, to))
			tell(shelf->holds(to) ? "There is already a " + shelf->thing() + " named " + quoted(PresetLibrary::legalName(to)) + "." : quoted(name) + " could not be renamed.");
		refresh();
	});
}

void SoundBrowser::move(const juce::String &name, const juce::String &to)
{
	if (!shelf->move(name, to))
		tell(quoted(name) + " could not be moved.");
	refresh();
}

void SoundBrowser::moveToNew(const juce::String &name)
{
	ask("New category", "Where " + quoted(name) + " goes:", "Create", {}, [this, name](const juce::String &to) { move(name, to); });
}

void SoundBrowser::remove(const juce::String &name)
{
	present(Modal::choice("Delete a " + shelf->thing(), "Delete " + quoted(name) + "? It goes to the trash; what is heard now stays as it is.", "Delete", guarded([this, name]
	{
		if (!shelf->remove(name))
			tell(quoted(name) + " could not be deleted.");
		refresh();
	})));
}

void SoundBrowser::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setFont(juce::FontOptions(ui::Typography{}.info));
	g.setColour(juce::Colour(p.mediumGrey));
	g.drawFittedText(shelf->advice(), foot, juce::Justification::centredLeft, 1, 0.8f);
	g.setColour(juce::Colour(p.obsidian).withAlpha(0.35f));
	g.fillRoundedRectangle(sounds.getBounds().toFloat().expanded(4.0f), 14.0f);
	if (!shown.empty())
		return;
	g.setColour(juce::Colour(p.mediumGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawFittedText(category == MINE ? "Nothing from the artist yet: what is heard can be saved here." : "Nothing of that name.", sounds.getBounds().reduced(20), juce::Justification::centred, 3);
}

// JUCE takes its own away as soon as the field is focused, which is when it opens.
void SoundBrowser::paintOverChildren(juce::Graphics &g)
{
	if (!search.isEmpty())
		return;
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(ui::palette().mediumGrey));
	g.drawText("Search a name or a category", search.getBounds().withTrimmedLeft(18), juce::Justification::centredLeft);
}

void SoundBrowser::resized()
{
	auto area = getLocalBounds();
	auto bar = area.removeFromTop(BAR);
	save.setBounds(bar.removeFromRight(SAVE));
	bar.removeFromRight(GAP);
	search.setBounds(bar);
	foot = area.removeFromBottom(FOOT);
	area.removeFromTop(GAP);
	shelves.setBounds(area.removeFromLeft(SHELVES));
	area.removeFromLeft(GAP + 4);
	sounds.setBounds(area.reduced(4));
}
