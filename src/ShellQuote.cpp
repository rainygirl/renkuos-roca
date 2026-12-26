/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */


#include "ShellQuote.h"

#include <string.h>


static bool
IsSafe(char c)
{
	if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
		|| (c >= '0' && c <= '9'))
		return true;
	return c != '\0' && strchr("@%+=:,./-_", c) != NULL;
}


std::string
ShellQuote(const std::string& path)
{
	if (path.empty())
		return "''";

	bool safe = true;
	for (size_t i = 0; i < path.size() && safe; i++)
		safe = IsSafe(path[i]);
	if (safe)
		return path;

	std::string quoted = "'";
	for (size_t i = 0; i < path.size(); i++) {
		if (path[i] == '\'')
			quoted += "'\\''";
		else
			quoted += path[i];
	}
	quoted += "'";
	return quoted;
}
