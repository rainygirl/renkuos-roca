/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */


#include "LinkRules.h"

#include <ctype.h>
#include <string.h>

#include <string>


static std::string
Lower(const std::string& text)
{
	std::string out(text);
	for (size_t i = 0; i < out.size(); i++)
		out[i] = tolower((unsigned char)out[i]);
	return out;
}


// Splits "scheme://user@host:port/path?query#fragment" into the lower-case
// scheme, the lower-case host and the path (query and fragment cut off).
static bool
SplitURL(const char* url, std::string& scheme, std::string& host,
	std::string& path)
{
	if (url == NULL)
		return false;
	const char* colon = strstr(url, "://");
	if (colon == NULL || colon == url)
		return false;
	scheme = Lower(std::string(url, colon - url));

	const char* start = colon + 3;
	size_t authorityLength = strcspn(start, "/?#");
	std::string authority(start, authorityLength);
	size_t at = authority.rfind('@');
	if (at != std::string::npos)
		authority.erase(0, at + 1);
	size_t port = authority.find(':');
	if (port != std::string::npos)
		authority.erase(port);
	if (!authority.empty() && authority[authority.size() - 1] == '.')
		authority.erase(authority.size() - 1);
	host = Lower(authority);

	const char* rest = start + authorityLength;
	path.assign(rest, strcspn(rest, "?#"));
	if (path.empty())
		path = "/";
	return !host.empty();
}


// host is domain or one of its subdomains.
static bool
InDomain(const std::string& host, const char* domain)
{
	size_t length = strlen(domain);
	if (host.size() == length)
		return host == domain;
	return host.size() > length
		&& host.compare(host.size() - length, length, domain) == 0
		&& host[host.size() - length - 1] == '.';
}


bool
IsWebURL(const char* url)
{
	std::string scheme, host, path;
	return SplitURL(url, scheme, host, path)
		&& (scheme == "http" || scheme == "https");
}


bool
IsSignInURL(const char* url)
{
	std::string scheme, host, path;
	if (!SplitURL(url, scheme, host, path) || scheme != "https")
		return false;

	if (host == "accounts.google.com")
		return true;

	if (InDomain(host, "claude.ai") || InDomain(host, "claude.com")
		|| InDomain(host, "anthropic.com")) {
		std::string lower = Lower(path);
		return lower.find("/oauth/") != std::string::npos
			|| lower.compare(0, 6, "/login") == 0;
	}
	return false;
}


bool
WantsRChromium(const char* url, bool signIn, bool allLinks)
{
	return IsWebURL(url) && (allLinks || (signIn && IsSignInURL(url)));
}
