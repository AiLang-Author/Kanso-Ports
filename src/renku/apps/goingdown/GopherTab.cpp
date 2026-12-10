/*
 * Copyright 2026, Matt Lacey
 * All rights reserved. Distributed under the terms of the MIT license.
 */


#include "GopherTab.h"
#include "Messages.h"
#include "ContentView.h"
#include "GopherRequest.h"

#include <GroupLayout.h>
#include <Button.h>
#include <ScrollView.h>
#include <TextControl.h>
#include <StringView.h>
#include <StringList.h>
#include <Region.h>
#include <Url.h>
#include <Alert.h>
#include <Application.h>

#include <cstdio>

struct GopherReqThread
{
	GopherRequest* req;
};

int32 GopherTab::id = 0;

BString
GopherTab::GetTabId()
{
	return BString("gt-") << id++;
}

GopherTab::GopherTab()
	:
	BView(GetTabId(), B_FRAME_EVENTS | B_SUPPORTS_LAYOUT, NULL)
{
	BGroupLayout* tabLayout = new BGroupLayout(B_VERTICAL);
	this->SetLayout(tabLayout);

	BGroupLayout* barLayout = new BGroupLayout(B_HORIZONTAL);

	BView* barView = new BView("tab-bar", B_FRAME_EVENTS | B_SUPPORTS_LAYOUT, barLayout);

	fBackButton = new BButton("back", "Back", new BMessage(_BACK_PRESSED));
	fBackButton->SetEnabled(false);

	fGoButton = new BButton("go", "Go", new BMessage(_GO_PRESSED));

	ContentView* content = new ContentView();
	content->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	content->SetExplicitMinSize(BSize(20, 100));

	BScrollView* scroll = new BScrollView("scroll", content, B_FOLLOW_LEFT_TOP, B_SUPPORTS_LAYOUT | B_FRAME_EVENTS, false, true, B_PLAIN_BORDER);

	fConsole = NULL;
#ifdef DEBUG
	this->SetViewColor(200, 200, 255);
	scroll->SetViewColor(255, 200, 200);
	content->SetViewColor(200, 255, 200);
#endif

	// this is a kludge to force a re-render on the first page load - removing child views forces it
	// which is done by _RemoveAllChildren in ContentView
	content->AddChild(new BView("filler", B_SUPPORTS_LAYOUT));

	BTextControl* address = new BTextControl("address", "Address", "gopher.floodgap.com", new BMessage(99));

	barLayout->AddView(fBackButton);
	barLayout->AddView(address);
	barLayout->AddView(fGoButton);
	barLayout->SetInsets(8, 8, 8, 0);

	tabLayout->AddView(barView);
	tabLayout->AddView(scroll);

	content->SetExplicitAlignment(BAlignment(B_ALIGN_USE_FULL_WIDTH, B_ALIGN_USE_FULL_HEIGHT));

	fVertScroll = scroll->ScrollBar(B_VERTICAL);
	fVertScroll->Hide();
	fVertScroll->SetSteps(10, 20);
}

void
GopherTab::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case _GO_PRESSED:
		{
			fGoButton->SetEnabled(false);
			_OpenTabURL();
			break;
		}
		case _BACK_PRESSED:
		{
			int32 count = fHistory.size();
			if(count > 1)
			{
				fHistory.pop_back();
				fBackButton->SetEnabled(count > 2);
				fGoButton->SetEnabled(false);

				HistoryEntry he = fHistory.back();
				_OpenAddress(he.address, he.type, he.searchQuery);
				_UpdateAddressBar(he.address);
			}
			break;
		}
		case _REQ_COMPLETE:
		{
			_ParseResponse((GopherRequest*)message->GetPointer("request"));
			fGoButton->SetEnabled(true);
			break;
		}
		case _REQ_ERROR:
		{
			(new BAlert("No Go", "The request failed, sorry about that.", "Nuts"))->Go();
			fGoButton->SetEnabled(true);
			break;
		}
		case _LINK_PRESSED:
		{
			fGoButton->SetEnabled(false);
			BString address = BString(message->GetString("host")).Append(BString(message->GetString("selector")));
			GopherDocType type = (GopherDocType)message->GetInt32("type", SUBMENU);
			BString search = "";

			if(type == SEARCH)
			{
				BTextControl* searchInput = (BTextControl*)message->GetPointer("search");
				search = searchInput == NULL ? "" : searchInput->Text();
			}

			_OpenAddress(address, type, search);
			_UpdateAddressBar(address);
			break;
		}
		case _NEW_CONTENT_ADDED:
		{
			UpdateScrollBars();
			break;
		}
		default:
		{
			// This class isn't really a looper, so no need to call the parent. It's just invoked
			// manually by the MainWindow so it can route messages to the correct tab
			break;
		}
	}
}

int32
GopherTab::DoRequest(void* data)
{
	GopherRequest* req = (GopherRequest*)data;


	BMessage* message = new BMessage(req->Execute() == B_OK ? _REQ_COMPLETE : _REQ_ERROR);
	message->AddPointer("request", (void*)req);
	be_app_messenger.SendMessage(message);
	delete message;

	return B_OK;
}

void
GopherTab::UpdateScrollBars(float parentHeight)
{
	BView* content = this->FindView("content");
	BRect clip;

	float childHeight = 0;
	int childCount = content->CountChildren();

	for(int i = 0; i < childCount; i++)
	{
		BView* child = content->ChildAt(i);
		childHeight += child->Frame().Height();
	}

	if(parentHeight == 0)
	{
		BRegion * clipping = new BRegion();
		content->GetClippingRegion(clipping);

		clip = clipping->Frame();
		parentHeight = clip.Height();
	}

	if(parentHeight >= childHeight)
	{
		if(fVertScroll->IsHidden() == false)
		{
			fVertScroll->Hide();
			fVertScroll->SetRange(0, 0);
		}
	}
	else
	{
		if(fVertScroll->IsHidden())
		{
			fVertScroll->Show();
		}

		fVertScroll->SetRange(0, 8 + childHeight - parentHeight);
		fVertScroll->SetProportion(parentHeight / childHeight);
	}

	content->Invalidate();
}

void
GopherTab::_OpenTabURL()
{
	BTextControl* addressInput = (BTextControl*)this->FindView("address");

	BString address = BString(addressInput->Text());
	BString tabLabel = BString(address);


	if(tabLabel.IStartsWith("gopher://"))
	{
		tabLabel.Remove(0, 9);
	}

	if(tabLabel.FindFirst('/') > 0)
	{
		tabLabel.Truncate(tabLabel.FindFirst('/'));
	}

	label = tabLabel.String();
	_OpenAddress(address, SUBMENU);
}

void
GopherTab::_OpenAddress(BString address, GopherDocType type, BString searchQuery)
{
	if(address.IStartsWith("gopher://") == false)
	{
		address.Insert(BString("gopher://"), 0);
	}

	bool newHistory = true;

	if(fHistory.size())
	{
		HistoryEntry lastEntry = fHistory.back();

		if(lastEntry.address == address && lastEntry.searchQuery == searchQuery)
		{
			newHistory = false;
		}
		else
		{
			lastEntry.vScroll = fVertScroll->Value();
			fHistory.pop_back();
			fHistory.push_back(lastEntry);
		}
	}

	if(newHistory)
	{
		HistoryEntry newEntry;
		newEntry.address = address;
		newEntry.searchQuery = searchQuery;
		newEntry.type = type;
		newEntry.vScroll = 0.0;
		fHistory.push_back(newEntry);
	}

	GopherRequest* req = new GopherRequest(address, type, this->Name());
	req->SetSearchQuery(searchQuery);

	thread_id reqThread = spawn_thread(&GopherTab::DoRequest, "request", B_NORMAL_PRIORITY, (void*) req);
	resume_thread(reqThread);
}

void
GopherTab::_UpdateAddressBar(BString address)
{
	BTextControl* addressInput = (BTextControl*)this->FindView("address");

	if(addressInput)
	{
		addressInput->SetText(address.String());
	}
}

void
GopherTab::_ParseResponse(GopherRequest* req)
{
	ContentView* content = (ContentView*)this->FindView("content");
	content->SetViewColor(ui_color(B_DOCUMENT_BACKGROUND_COLOR));
	content->Build(req);
	_NotifyOfNewContent();

	HistoryEntry he = fHistory.back();
	fVertScroll->SetValue(he.vScroll);

	if(fHistory.size() > 1)
	{
		fBackButton->SetEnabled(true);
	}

	delete req;
}

void
GopherTab::_NotifyOfNewContent()
{
	BMessage* msg = new BMessage(_NEW_CONTENT_ADDED);
	msg->AddString("tab", this->Name());
	be_app_messenger.SendMessage(msg);
}
