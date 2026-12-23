/*
 * Copyright 2001-2018, Haiku.
 * Copyright (c) 2003-2004 Kian Duffy <myob@users.sourceforge.net>
 * Parts Copyright (C) 1998,99 Kazuho Okui and Takashi Murai.
 *
 * Distributed under the terms of the MIT License.
 *
 * R Oca: Terminal's TermApp cut down to the one thing TermView and
 * TerminalBuffer need from it, the default 256-colour palette. R Oca's own
 * application class (src/App.cpp) does the rest of TermApp's work.
 */
#ifndef TERM_APP_H
#define TERM_APP_H


#include <GraphicsDefs.h>

#include "Colors.h"


class TermApp {
public:
	static const rgb_color*		DefaultPalette()
									{ return sDefaultPalette; }
	static	void				InitDefaultPalette();

private:
	static	rgb_color			sDefaultPalette[kTermColorCount];
};


#endif	// TERM_APP_H
