// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ProjectFlow.h"
#include "../core/Identity.hpp"

namespace
{
	const juce::String PATTERN = juce::String("*") + instrument::ProjectManager::FILE_EXTENSION;
	juce::String quoted(const juce::String &name) { return "\"" + name + "\""; }
}

ProjectFlow::ProjectFlow(instrument::ProjectManager &managed, std::function<void(std::unique_ptr<Modal>)> show)
	: project(managed), present(std::move(show)) {}

void ProjectFlow::changed()
{
	if (onChange)
		onChange();
}

void ProjectFlow::save(Then then)
{
	if (!project.hasFile())
		saveAs(std::move(then));
	else if (!project.save())
		tell("Save the project", quoted(project.name()) + " could not be written.");
	else if (then)
		then();
}

void ProjectFlow::saveAs(Then then)
{
	const auto folder = project.folder();
	folder.createDirectory();
	chooser = std::make_unique<juce::FileChooser>("Save the project", folder.getChildFile(project.name() + instrument::ProjectManager::FILE_EXTENSION), PATTERN);
	chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
						 [this, then = std::move(then)](const juce::FileChooser &asked)
						 {
							 const auto file = asked.getResult();
							 if (file == juce::File())
								 return;
							 if (!project.saveAs(file.withFileExtension(instrument::ProjectManager::FILE_EXTENSION)))
								 tell("Save the project", quoted(file.getFileNameWithoutExtension()) + " could not be written there.");
							 else if (then)
								 then();
						 });
}

void ProjectFlow::open()
{
	chooser = std::make_unique<juce::FileChooser>("Open a project", project.folder(), PATTERN + ";*.*");
	chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
						 [this](const juce::FileChooser &asked)
						 {
							 if (asked.getResult() != juce::File())
								 open(asked.getResult());
						 });
}

void ProjectFlow::open(const juce::File &file)
{
	leave([this, file]
	{
		if (project.open(file))
			changed();
		else
			tell("Open a project", quoted(file.getFileNameWithoutExtension()) + (file.existsAsFile() ? juce::String(" is not a project of ") + instrument::identity::NAME + "." : juce::String(" is not there any more.")));
	}, {});
}

void ProjectFlow::start(const instrument::ProjectStart &start)
{
	leave([this, &start]
	{
		project.start(start);
		changed();
	}, {});
}

void ProjectFlow::start(const instrument::DemoSong &song)
{
	leave([this, &song]
	{
		if (project.start(song))
			changed();
	}, {});
}

void ProjectFlow::resume(Then then)
{
	if (!project.isModified())
	{
		then();
		return;
	}
	auto shown = std::make_unique<Modal>("Resume the last session?");
	shown->setMessage("The session the composer left " + (project.hasFile() ? "has changes that are not in " + quoted(project.name()) : juce::String("was never saved")) +
					  ". Closing this window brings it back as it was. The composer can also start with four silent bodies.");
	shown->addButton("Resume", std::move(then));
	shown->addButton("Start empty", [this] { start(instrument::ProjectStarts::all().front()); }); // which offers to save it first
	shown->addButton("Go back");
	present(std::move(shown));
}

void ProjectFlow::close(Then then)
{
	leave(then, [this] { project.open(project.file()); });
}

void ProjectFlow::leave(Then then, Then discard)
{
	if (!project.isModified())
	{
		then();
		return;
	}
	auto shown = std::make_unique<Modal>("Unsaved changes");
	shown->setMessage(project.hasFile() ? "Save the changes made to " + quoted(project.name()) + "?" : juce::String("This project has no file yet. Save it?"));
	shown->addButton("Save", [this, then] { save(then); });
	shown->addButton("Don't save", [then, discard]
	{
		if (discard)
			discard();
		then();
	});
	shown->addButton("Cancel");
	present(std::move(shown));
}

void ProjectFlow::tell(const juce::String &title, const juce::String &message)
{
	auto shown = std::make_unique<Modal>(title);
	shown->setMessage(message);
	shown->addButton("OK");
	present(std::move(shown));
}
