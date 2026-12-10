/*
 * Copyright 2026, Matt Lacey
 * All rights reserved. Distributed under the terms of the MIT license.
 */
#ifndef _GOPHER_TAB_H
#define _GOPHER_TAB_H

#include "GopherDocTypes.h"

#include <SupportDefs.h>
#include <String.h>
#include <View.h>
#include <vector>

class BStringView;
class BButton;
class GopherRequest;
class StringList;

struct HistoryEntry
{
	BString address;
	BString searchQuery;
	GopherDocType type;
	float vScroll;
};

class GopherTab : public BView {
public:
	static BString	GetTabId();
	static int32	id;
	static int32	DoRequest(void* data);

	GopherTab();
	void			MessageReceived(BMessage* msg);
	void 			UpdateScrollBars(float parentHeight = 0);
	BString			label;


private:

	BStringView*	fConsole;
	BButton*		fGoButton;
	BButton*		fBackButton;
	BScrollBar*		fVertScroll;
	std::vector<HistoryEntry>	fHistory;

	void			_OpenTabURL();
	void			_OpenAddress(BString address, GopherDocType type, BString searchQuery = "");
	void			_ParseResponse(GopherRequest* req);
	void			_UpdateAddressBar(BString address);
	void			_NotifyOfNewContent();

};

#endif // _H
