/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */


#include "Settings.h"

#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>

#include <stdio.h>


static const char* kSettingsName = "settings";


BString
SettingsDirectory()
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path, true) != B_OK)
		path.SetTo("/boot/home/config/settings");
	path.Append("ROca");
	create_directory(path.Path(), 0755);
	return path.Path();
}


Settings::Settings()
	:
	nextID(1),
	frame(80, 60, 80 + 980, 60 + 620),
	listWidth(200),
	selected(-1),
	signInWithRChromium(false),
	allLinksInRChromium(false)
{
}


void
Settings::Load()
{
	BString path = SettingsDirectory();
	path << "/" << kSettingsName;
	BFile file(path.String(), B_READ_ONLY);
	BMessage archive;
	if (file.InitCheck() != B_OK || archive.Unflatten(&file) != B_OK)
		return;

	projects.clear();
	BMessage project;
	for (int32 i = 0; archive.FindMessage("project", i, &project) == B_OK;
			i++) {
		ProjectEntry entry;
		if (project.FindInt32("id", &entry.id) != B_OK
			|| project.FindString("path", &entry.path) != B_OK)
			continue;
		projects.push_back(entry);
		if (entry.id >= nextID)
			nextID = entry.id + 1;
	}
	BRect rect;
	if (archive.FindRect("frame", &rect) == B_OK && rect.IsValid())
		frame = rect;
	float width;
	if (archive.FindFloat("list width", &width) == B_OK && width > 40)
		listWidth = width;
	int32 id;
	if (archive.FindInt32("selected", &id) == B_OK)
		selected = id;
	bool signIn;
	if (archive.FindBool("sign in with R Chromium", &signIn) == B_OK)
		signInWithRChromium = signIn;
	bool allLinks;
	if (archive.FindBool("all links in R Chromium", &allLinks) == B_OK)
		allLinksInRChromium = allLinks;
}


void
Settings::Save() const
{
	BMessage archive;
	for (size_t i = 0; i < projects.size(); i++) {
		BMessage project;
		project.AddInt32("id", projects[i].id);
		project.AddString("path", projects[i].path);
		archive.AddMessage("project", &project);
	}
	archive.AddRect("frame", frame);
	archive.AddFloat("list width", listWidth);
	archive.AddInt32("selected", selected);
	archive.AddBool("sign in with R Chromium", signInWithRChromium);
	archive.AddBool("all links in R Chromium", allLinksInRChromium);

	BString path = SettingsDirectory();
	path << "/" << kSettingsName;
	BFile file(path.String(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() == B_OK)
		archive.Flatten(&file);
}


static BString
JsonString(const BString& text)
{
	BString out("\"");
	for (int32 i = 0; i < text.Length(); i++) {
		char c = text[i];
		if (c == '"' || c == '\\')
			out << '\\';
		out << c;
	}
	out << "\"";
	return out;
}


static BString
HookEntry(const char* matcher, const BString& appPath, const char* state)
{
	// The command goes through sh: quote the path, it has a space in it
	// ("/boot/system/apps/R oca").
	BString command("'");
	BString quoted(appPath);
	quoted.ReplaceAll("'", "'\\''");
	command << quoted << "' --hook " << state;

	BString entry("{");
	if (matcher != NULL)
		entry << "\"matcher\": " << JsonString(matcher) << ", ";
	entry << "\"hooks\": [{\"type\": \"command\", \"command\": "
		<< JsonString(command) << ", \"timeout\": 10}]}";
	return entry;
}


BString
WriteClaudeSettings(const char* appPath)
{
	BString app(appPath);
	BString json;
	json << "{\n  \"hooks\": {\n"
		<< "    \"SessionStart\": [" << HookEntry(NULL, app, "ready") << "],\n"
		<< "    \"UserPromptSubmit\": [" << HookEntry(NULL, app, "working")
			<< "],\n"
		<< "    \"PreToolUse\": [" << HookEntry("AskUserQuestion", app, "waiting")
			<< "],\n"
		<< "    \"PermissionRequest\": [" << HookEntry("*", app, "waiting")
			<< "],\n"
		<< "    \"PostToolUse\": [" << HookEntry("*", app, "working") << "],\n"
		<< "    \"Notification\": [" << HookEntry(NULL, app, "notification")
			<< "],\n"
		<< "    \"PostToolUseFailure\": [" << HookEntry("*", app, "working")
			<< "],\n"
		<< "    \"StopFailure\": [" << HookEntry(NULL, app, "failed") << "],\n"
		<< "    \"SessionEnd\": [" << HookEntry(NULL, app, "ended") << "],\n"
		<< "    \"Stop\": [" << HookEntry(NULL, app, "done") << "]\n"
		<< "  }\n}\n";

	BString path = SettingsDirectory();
	path << "/claude-settings.json";
	BFile file(path.String(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() == B_OK)
		file.Write(json.String(), json.Length());
	return path;
}
