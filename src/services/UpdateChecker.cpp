// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "services/UpdateChecker.h"
#include "core/projects/Identity.hpp"
#include "services/ReleaseVersion.h"
#include "services/ServiceConstants.hpp"

using namespace instrument;

UpdateChecker::UpdateChecker() : juce::Thread("Update check")
{
	startThread(juce::Thread::Priority::low);
}

UpdateChecker::~UpdateChecker()
{
	stopThread(UPDATE_TIMEOUT_MS + UPDATE_STOP_GRACE_MS);
}

std::optional<Release> UpdateChecker::take()
{
	if (!ready.load())
		return std::nullopt;
	std::lock_guard<std::mutex> guard(lock);
	ready.store(false);
	auto release = found;
	found.reset();
	return release;
}

void UpdateChecker::skip(const std::string &version)
{
	juce::PropertiesFile file(settings());
	file.setValue(SKIPPED_VERSION_KEY, juce::String(version));
	file.saveIfNeeded();
}

std::string UpdateChecker::currentVersion()
{
	return JucePlugin_VersionString;
}

juce::PropertiesFile::Options UpdateChecker::settings()
{
	juce::PropertiesFile::Options options;
	options.applicationName = identity::NAME;
	options.folderName = identity::NAME;
	options.filenameSuffix = ".settings";
	options.osxLibrarySubFolder = "Application Support";
	return options;
}

void UpdateChecker::run()
{
	const auto stream = juce::URL(RELEASES_API)
							.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
												   .withConnectionTimeoutMs(UPDATE_TIMEOUT_MS)
												   .withExtraHeaders(juce::String("User-Agent: ") + HTTP_USER_AGENT +
																	 "\r\nAccept: application/vnd.github+json"));
	if (stream == nullptr || threadShouldExit())
		return;
	const auto release = ReleaseVersion::parse(stream->readEntireStreamAsString());
	if (!release || !ReleaseVersion::isNewer(release->version, currentVersion()))
		return;
	const juce::PropertiesFile file(settings());
	if (file.getValue(SKIPPED_VERSION_KEY) == juce::String(release->version))
		return;
	std::lock_guard<std::mutex> guard(lock);
	found = release;
	ready.store(true);
}
