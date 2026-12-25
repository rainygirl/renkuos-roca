/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */
#ifndef ROCA_SETTINGS_H
#define ROCA_SETTINGS_H


#include <Rect.h>
#include <String.h>

#include <vector>


struct ProjectEntry {
	int32		id;
	BString		path;
};


// ~/config/settings/ROca/settings: the projects, in list order, the window
// frame, and which links open in R Chromium (sign-in pages, every link).
struct Settings {
	std::vector<ProjectEntry>	projects;
	int32						nextID;
	BRect						frame;
	float						listWidth;
	int32						selected;		// project id, or -1
	bool						signInWithRChromium;
	bool						allLinksInRChromium;

								Settings();
			void				Load();
			void				Save() const;
};


// The directory R oca keeps its files in, created on first use.
BString SettingsDirectory();

// Writes ~/config/settings/ROca/claude-settings.json, the file the Claude tab
// passes to `claude --settings`: hooks that run this binary with --hook, so
// R oca learns when Claude works, waits for an answer and finishes. Returns
// its path.
BString WriteClaudeSettings(const char* appPath);


#endif	// ROCA_SETTINGS_H
