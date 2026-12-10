/*
 * Copyright 2026, Matt Lacey
 * All rights reserved. Distributed under the terms of the included license.
 */


#include "ContentView.h"
#include "GopherDocTypes.h"
#include "GopherRequest.h"
#include "Messages.h"

#include <StringList.h>
#include <StringView.h>
#include <Button.h>
#include <TextControl.h>
#include <GroupLayout.h>
#include <Layout.h>
#include <SpaceLayoutItem.h>

ContentView::ContentView()
	:
	BView("content", B_FRAME_EVENTS | B_SUPPORTS_LAYOUT | B_SCROLL_VIEW_AWARE)
{
}

ContentView::~ContentView()
{
}

void
ContentView::Build(GopherRequest* req)
{
	BString response = req->Response();

	_RemoveAllChildren();

	BStringList lines = BStringList(100);
	response.Split("\r\n", false, lines);

	BGroupLayout* pageLayout = new BGroupLayout(B_VERTICAL, 0.0f);
	this->SetLayout(pageLayout);

	uint32 count = lines.CountStrings();

	GopherDocType type = req->Type();

	for(uint32 i = 0; i < count; i++)
	{
		BString line = lines.StringAt(i);

		if(line.StartsWith("0") || line.StartsWith("1") || line.StartsWith("7"))
		{
			BStringList parts = BStringList(5);
			GopherDocType targetType = TEXT;

			if(line.StartsWith("1"))
			{
				targetType = SUBMENU;
			}
			else if(line.StartsWith("7"))
			{
				targetType = SEARCH;
			}

			line.Remove(0, 1);

			// extract the server, path and port
			line.Split("\t", false, parts);

			line = parts.StringAt(0);

			uint32 num = parts.CountStrings();
			BString selector = "";

			BString host = req->Host();

			if(num > 1)
			{
				selector = parts.StringAt(1);
				host = num >= 2 ? parts.StringAt(2) : "";
			}

			BMessage* linkMessage = new BMessage(_LINK_PRESSED);
			linkMessage->AddString("selector", selector);
			linkMessage->AddString("host", host);
			linkMessage->AddInt32("type", targetType);

			if(targetType == SEARCH)
			{
				BGroupLayout* searchBarLayout = new BGroupLayout(B_HORIZONTAL, 0.0f);
				BView* barView = new BView("search-bar", B_FRAME_EVENTS | B_SUPPORTS_LAYOUT, searchBarLayout);
				barView->SetViewColor(ui_color(B_DOCUMENT_BACKGROUND_COLOR));

				BTextControl* search = new BTextControl("Query", "", NULL);
				search->SetViewColor(ui_color(B_DOCUMENT_BACKGROUND_COLOR));
				search->SetExplicitMaxSize(BSize(300, 30));

				linkMessage->AddPointer("search", search);
				BButton* button = new BButton("search", "Search", linkMessage);
				searchBarLayout->AddView(search);
				searchBarLayout->AddView(button);
				searchBarLayout->AddItem(BSpaceLayoutItem::CreateGlue());

				pageLayout->AddView(barView);
			}
			else
			{
				BButton* button = new BButton("name", line, linkMessage);
				BLayoutItem* item = pageLayout->AddView(button);
				item->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER));
			}
		}
		else
		{
			if(line.StartsWith("i") && type != TEXT)
			{
				line.Remove(0, 1);
				// skip everything after first tab
				line.Truncate(line.FindFirst("\t"));
			}

			BStringView* str = new BStringView("output", line);
			str->SetFont(be_fixed_font);
			pageLayout->AddView(str);
		}

		pageLayout->SetInsets(8.0f);
	}

	pageLayout->AddItem(BSpaceLayoutItem::CreateGlue());
}

void
ContentView::_RemoveAllChildren()
{
	while(this->CountChildren())
	{
		BView* child = this->ChildAt(0);
		if(this->RemoveChild(child))
		{
			delete child;
		}
	}
}



