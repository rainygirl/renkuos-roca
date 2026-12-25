/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 *
 * Which links go to R Chromium. Runs on any machine:
 *
 *   c++ -Isrc tests/link_rules_test.cpp src/LinkRules.cpp -o /tmp/lr && /tmp/lr
 */


#include "LinkRules.h"

#include <stdio.h>


static int sFailures = 0;


static void
Check(const char* what, bool got, bool expected, const char* url)
{
	if (got == expected)
		return;
	printf("FAIL %s(%s): got %d, expected %d\n", what, url, got, expected);
	sFailures++;
}


int
main()
{
	// What Claude Code 2.1.112 opens and prints for /login (the claude.ai
	// and the Console flow), Google's account chooser, and an MCP server's.
	const char* signIn[] = {
		"https://claude.com/cai/oauth/authorize?code=true&client_id=x"
			"&response_type=code&redirect_uri=http%3A%2F%2Flocalhost%3A"
			"41234%2Fcallback&scope=user%3Ainference&state=abc",
		"https://platform.claude.com/oauth/authorize?code=true",
		"https://claude.ai/oauth/authorize?code=true",
		"https://console.anthropic.com/oauth/authorize?x=1",
		"https://claude.ai/login",
		"https://claude.ai/login?returnTo=%2F",
		"https://CLAUDE.AI/OAuth/Authorize",
		"https://claude.ai./oauth/authorize",
		"https://claude.ai:443/oauth/authorize",
		"https://accounts.google.com/o/oauth2/v2/auth?client_id=1",
		"https://accounts.google.com/v3/signin/identifier?flowName=x",
	};
	for (size_t i = 0; i < sizeof(signIn) / sizeof(signIn[0]); i++) {
		Check("IsSignInURL", IsSignInURL(signIn[i]), true, signIn[i]);
		Check("WantsRChromium(signIn)", WantsRChromium(signIn[i], true,
			false), true, signIn[i]);
		// Both settings off (the default): the default browser.
		Check("WantsRChromium(off)", WantsRChromium(signIn[i], false, false),
			false, signIn[i]);
		Check("WantsRChromium(all)", WantsRChromium(signIn[i], false, true),
			true, signIn[i]);
	}

	const char* other[] = {
		"https://claude.ai/",
		"https://claude.ai/new",
		"https://docs.claude.com/en/docs/claude-code",
		"https://www.anthropic.com/legal/commercial-terms",
		"https://github.com/apps/claude",
		"https://news.ycombinator.com/",
		"https://google.com/accounts",
		"https://notclaude.ai/oauth/authorize",
		"https://claude.ai.evil.example/oauth/authorize",
		"https://evil.example/?u=https://claude.ai/oauth/authorize",
		"https://evil.example/claude.ai/oauth/authorize",
		"https://claude.ai@evil.example/oauth/authorize",
		"http://claude.ai/oauth/authorize",
		"http://localhost:41234/callback?code=x&state=y",
		"https://evil.example#https://accounts.google.com/",
	};
	for (size_t i = 0; i < sizeof(other) / sizeof(other[0]); i++) {
		Check("IsSignInURL", IsSignInURL(other[i]), false, other[i]);
		Check("WantsRChromium(signIn)", WantsRChromium(other[i], true, false),
			false, other[i]);
		// "Open all links in R Chromium": every web address.
		Check("WantsRChromium(all)", WantsRChromium(other[i], false, true),
			true, other[i]);
	}

	// Not web addresses: never R Chromium, setting or not.
	const char* notWeb[] = {
		"mailto:someone@example.com",
		"ftp://ftp.example.com/file",
		"file:///boot/home/a.txt",
		"/boot/home/a.txt",
		"https:/claude.ai/oauth/authorize",
		"https://",
		"",
	};
	for (size_t i = 0; i < sizeof(notWeb) / sizeof(notWeb[0]); i++) {
		Check("IsWebURL", IsWebURL(notWeb[i]), false, notWeb[i]);
		Check("WantsRChromium(both)", WantsRChromium(notWeb[i], true, true),
			false, notWeb[i]);
	}
	Check("IsWebURL", IsWebURL(NULL), false, "NULL");
	Check("IsWebURL", IsWebURL("HTTPS://example.com"), true,
		"HTTPS://example.com");
	Check("IsWebURL", IsWebURL("http://localhost:3000"), true,
		"http://localhost:3000");

	if (sFailures == 0)
		printf("link rules: all passed\n");
	return sFailures == 0 ? 0 : 1;
}
