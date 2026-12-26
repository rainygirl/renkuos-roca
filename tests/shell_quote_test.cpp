/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 *
 * How a dropped file's path is typed into the terminal. Runs on any machine:
 *
 *   c++ -Isrc tests/shell_quote_test.cpp src/ShellQuote.cpp -o /tmp/sq && /tmp/sq
 */


#include "ShellQuote.h"

#include <stdio.h>


static int sFailures = 0;


static void
Check(const char* path, const char* expected)
{
	std::string got = ShellQuote(path);
	if (got == expected)
		return;
	printf("FAIL ShellQuote(%s): got %s, expected %s\n", path, got.c_str(),
		expected);
	sFailures++;
}


int
main()
{
	Check("/boot/home/Desktop/shot.png", "/boot/home/Desktop/shot.png");
	Check("/boot/home/a-b_c.d/e+f=g@h%i:j,k", "/boot/home/a-b_c.d/e+f=g@h%i:j,k");
	Check("/boot/home/Desktop/Screenshot 1.png",
		"'/boot/home/Desktop/Screenshot 1.png'");
	Check("/boot/home/it's here.png", "'/boot/home/it'\\''s here.png'");
	Check("/boot/home/''", "'/boot/home/'\\'''\\'''");
	Check("/boot/home/\"q\" $HOME `x` !", "'/boot/home/\"q\" $HOME `x` !'");
	Check("/boot/home/~a*b?[c]", "'/boot/home/~a*b?[c]'");
	Check("/boot/apps/R oca", "'/boot/apps/R oca'");
	Check("/boot/home/\xed\x95\x9c\xea\xb8\x80.png",
		"'/boot/home/\xed\x95\x9c\xea\xb8\x80.png'");
	Check("", "''");

	if (sFailures == 0)
		printf("all passed\n");
	return sFailures == 0 ? 0 : 1;
}
