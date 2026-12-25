/*
 * Copyright 2026 rainygirl. Distributed under the terms of the MIT License.
 */
#ifndef ROCA_COMMON_H
#define ROCA_COMMON_H


#include <SupportDefs.h>


#define ROCA_SIGNATURE "application/x-vnd.rainygirl-ROca"


// What Claude Code is doing in a project, as its hooks report it.
enum ClaudeState {
	CLAUDE_NONE = 0,		// not started, or the tab is gone
	CLAUDE_READY,			// starting
	CLAUDE_IDLE,			// its session has started, no prompt yet
	CLAUDE_WORKING,			// a prompt went in, or a tool ran
	CLAUDE_WAITING,			// a permission prompt or a question for the user
	CLAUDE_DONE,			// the turn ended
	CLAUDE_ERROR			// the turn ended on an API error
};


enum {
	// From `R oca --hook <state>`: "project" (int32), "state" (string),
	// "notification_type" (string, Notification hook only).
	kMsgClaudeHook			= 'rchk',

	// From a notification click, through argv: "--select <project>".
	kMsgSelectProject		= 'rcsl',

	kMsgAddProject			= 'rcad',
	kMsgProjectChosen		= 'rcch',
	kMsgRemoveProject		= 'rcrm',
	kMsgProjectSelected		= 'rcps',
	kMsgNewShellTab			= 'rcns',
	kMsgNewClaudeTab		= 'rcnc',
	kMsgCloseTab			= 'rcct',
	kMsgNextTab				= 'rcnx',
	kMsgPreviousTab			= 'rcpv',
	kMsgSelectTab			= 'rcst',		// "index"
	kMsgCloseSession		= 'rccs',		// "session" (int32)
	kMsgCheckChildren		= 'ckch',		// Terminal's MSG_CHECK_CHILDREN
	kMsgSignInWithRChromium	= 'rcrs',
	kMsgAllLinksInRChromium	= 'rcrl',
	kMsgAbout				= 'rcab'
};


#endif	// ROCA_COMMON_H
