/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */
#ifndef ROCA_LINK_RULES_H
#define ROCA_LINK_RULES_H


// Which browser a web address goes to. Plain C++ with no Haiku API, so
// tests/link_rules_test.cpp can run it on any machine.


// An http:// or https:// address.
bool IsWebURL(const char* url);

// A page where you sign in, which WebPositive cannot finish: Claude's and
// Anthropic's OAuth and login pages (claude.com/cai/oauth/authorize,
// platform.claude.com/oauth/authorize, claude.ai/login...) and Google's
// account pages (accounts.google.com).
bool IsSignInURL(const char* url);

// True when the address should open in R Chromium, if it is installed:
// sign-in pages with signIn (the "Sign in with R Chromium" setting), every
// web address with allLinks ("Open all links in R Chromium").
bool WantsRChromium(const char* url, bool signIn, bool allLinks);


#endif	// ROCA_LINK_RULES_H
