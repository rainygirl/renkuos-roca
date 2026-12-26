/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */
#ifndef ROCA_SHELL_QUOTE_H
#define ROCA_SHELL_QUOTE_H


#include <string>


// A path as the shell reads it back, the way Python's shlex.quote writes
// it: unchanged when it has only characters the shell leaves alone
// (letters, digits and @%+=:,./-_), else in single quotes, with each ' in
// it written as '\''. Plain C++ with no Haiku API, so
// tests/shell_quote_test.cpp can run it on any machine.
std::string ShellQuote(const std::string& path);


#endif	// ROCA_SHELL_QUOTE_H
