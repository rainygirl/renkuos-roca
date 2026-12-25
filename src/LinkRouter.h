/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */
#ifndef ROCA_LINK_ROUTER_H
#define ROCA_LINK_ROUTER_H


#include <Entry.h>
#include <SupportDefs.h>

#include "LinkRules.h"


// R Chromium's launcher (apps/RChromium/R Chromium) carries this signature.
#define RCHROMIUM_SIGNATURE "application/x-vnd.rainygirl-RChromium"


// The "Sign in with R Chromium" and "Open all links in R Chromium" settings,
// as the window last set them.
extern bool gSignInWithRChromium;
extern bool gAllLinksInRChromium;

// R Chromium's launcher: found by its signature, else in the places its
// packages and installers put it.
bool FindRChromium(entry_ref* ref);

// Opens a web address: in R Chromium if WantsRChromium() says so and it is
// installed, otherwise in the default browser, as `open` does.
status_t OpenWebURL(const char* url, bool signIn, bool allLinks);


#endif	// ROCA_LINK_ROUTER_H
