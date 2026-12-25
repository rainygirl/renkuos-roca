/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */


#include "LinkRouter.h"

#include <FindDirectory.h>
#include <Path.h>
#include <Roster.h>
#include <String.h>

#include <stdlib.h>


bool gSignInWithRChromium = true;
bool gAllLinksInRChromium = false;


bool
FindRChromium(entry_ref* ref)
{
	if (be_roster->FindApp(RCHROMIUM_SIGNATURE, ref) == B_OK
		&& BEntry(ref, true).Exists()) {
		return true;
	}

	// Where the signature is not known to the system: the packages put the
	// launcher in apps/RChromium, the x86 installer on the Desktop. The
	// launcher is "R Chromium" in the arm64 and x86_64 packages, but
	// rchromium.sh in rchromium_x86, whose "R Chromium" is the browser
	// itself, which wants the launcher's settings: so rchromium.sh first.
	static const struct {
		directory_which	directory;
		const char*		leaf;
	} kPlaces[] = {
		{ B_SYSTEM_APPS_DIRECTORY, "RChromium/rchromium.sh" },
		{ B_SYSTEM_APPS_DIRECTORY, "RChromium/R Chromium" },
		{ B_USER_NONPACKAGED_DIRECTORY, "apps/RChromium/rchromium.sh" },
		{ B_USER_NONPACKAGED_DIRECTORY, "apps/RChromium/R Chromium" },
		{ B_SYSTEM_NONPACKAGED_DIRECTORY, "apps/RChromium/rchromium.sh" },
		{ B_SYSTEM_NONPACKAGED_DIRECTORY, "apps/RChromium/R Chromium" },
		{ B_DESKTOP_DIRECTORY, "R Chromium" },
		{ B_SYSTEM_BIN_DIRECTORY, "rchromium" },
	};
	for (size_t i = 0; i < sizeof(kPlaces) / sizeof(kPlaces[0]); i++) {
		BPath path;
		if (find_directory(kPlaces[i].directory, &path) != B_OK
			|| path.Append(kPlaces[i].leaf) != B_OK) {
			continue;
		}
		BEntry entry(path.Path(), true);
		if (entry.Exists() && entry.GetRef(ref) == B_OK)
			return true;
	}
	return false;
}


static status_t
OpenWithOpen(const char* url)
{
	BString quoted(url);
	quoted.ReplaceAll("'", "'\\''");
	BString command("/bin/open '");
	command << quoted << "'";
	return system(command.String()) == 0 ? B_OK : B_ERROR;
}


status_t
OpenWebURL(const char* url, bool signIn, bool allLinks)
{
	entry_ref ref;
	if (WantsRChromium(url, signIn, allLinks) && FindRChromium(&ref)) {
		const char* args[] = { url, NULL };
		status_t status = be_roster->Launch(&ref, 1, args);
		if (status == B_OK || status == B_ALREADY_RUNNING)
			return B_OK;
	}
	return OpenWithOpen(url);
}
