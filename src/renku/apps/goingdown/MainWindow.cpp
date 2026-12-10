/*
 * Copyright 2026, Matt Lacey
 * All rights reserved. Distributed under the terms of the MIT license.
 */


#include "MainWindow.h"
#include "Messages.h"
#include "GopherRequest.h"
#include "ContentView.h"
#include "GopherTab.h"

#include <Application.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <MenuBar.h>
#include <Button.h>
#include <Box.h>
#include <View.h>
#include <ScrollView.h>
#include <Region.h>
#include <Url.h>
#include <Alert.h>
#include <StringList.h>
#include <StringView.h>
#include <TabView.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Window"

MainWindow::MainWindow()
	:
	BWindow(BRect(100, 100, 800, 600), B_TRANSLATE("GoingDown"), B_DOCUMENT_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_QUIT_ON_WINDOW_CLOSE)
{
	CenterOnScreen();
	BMenuBar* menuBar = _BuildMenu();

	_BuildTabView();
	BTabView* tabView = fTabView;

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(menuBar)
		.Add(tabView)
		.End();
}



MainWindow::~MainWindow()
{
}

void
MainWindow::FrameResized(float width, float height)
{
	int tabCount = fTabView->CountTabs();

	if(tabCount)
	{
		// grab the clipping region for the active tab, use it to set the scroll heights
		// for all the others, as their clipping region isn't valid while not being displayed
		BRegion * clipping = new BRegion();
		_GetActiveTab()->FindView("content")->GetClippingRegion(clipping);
		BRect clip = clipping->Frame();

		for(int i = 0; i < tabCount; i++)
		{
			((GopherTab*)fTabView->TabAt(i)->View())->UpdateScrollBars(clip.Height());
		}
	}

	BWindow::FrameResized(width, height);
}

void
MainWindow::MessageReceived(BMessage* message)
{
	GopherTab* activeTab = _GetActiveTab();

	switch (message->what) {

		case _BACK_PRESSED:
		case _GO_PRESSED:
		case _LINK_PRESSED:
		{
			if(activeTab)
			{
				activeTab->MessageReceived(message);
				fTabView->TabAt(fTabView->Selection())->SetLabel(activeTab->label);
			}

			break;
		}
		// These are async coming from another thread, so need to dig out the appropriate tab
		// from the message
		case _REQ_COMPLETE:
		case _REQ_ERROR:
		{
			GopherRequest* req = (GopherRequest*)message->GetPointer("request");
			if(req != NULL)
			{
				BString tabName = req->TabName();
				_DispatchByTabName(message, tabName);
			}
			break;
		}
		case _NEW_CONTENT_ADDED:
		{
			BString tabName = message->GetString("tab");
			_DispatchByTabName(message, tabName);
			break;
		}
		case _NEW_TAB_REQUESTED:
		{
			_BuildNewTab();
			fTabView->DrawTabs();
			break;

		}
		case B_KEY_DOWN:
		{
			new BAlert("Key Down", "Key Hit", "OK");
			break;
		}
		case _CLOSE_TAB_REQUESTED:
		{
			be_app->PostMessage(_REQ_COMPLETE);

			fTabView->RemoveTab(fTabView->Selection());
			delete activeTab;

			fTabView->DrawTabs();
			break;
		}
		default:
		{
			BWindow::MessageReceived(message);
			break;
		}
	}
}

void
MainWindow::_DispatchByTabName(BMessage* message, BString tabName)
{
	GopherTab* targetTab = (GopherTab*)this->FindView(tabName);
	if(targetTab != NULL)
	{
		targetTab->MessageReceived(message);
	}
}

GopherTab*
MainWindow::_GetActiveTab()
{
	int32 activeIndex = fTabView->Selection();

	if(fTabView->CountTabs() == 0)
	{
		return NULL;
	}

	return (GopherTab*)fTabView->TabAt(activeIndex)->View();
}

BMenuBar*
MainWindow::_BuildMenu()
{
	BMenuBar* menuBar = new BMenuBar("menubar");
	BMenu* menu;
	BMenuItem* item;

	// menu 'File'
	menu = new BMenu(B_TRANSLATE("File"));

	item = new BMenuItem(B_TRANSLATE("New Tab"), new BMessage(_NEW_TAB_REQUESTED));
	menu->AddItem(item);

	item = new BMenuItem(B_TRANSLATE("Close Tab"), new BMessage(_CLOSE_TAB_REQUESTED));
	menu->AddItem(item);

	menu->AddSeparatorItem();

	item = new BMenuItem(B_TRANSLATE("About" B_UTF8_ELLIPSIS), new BMessage(B_ABOUT_REQUESTED));
	item->SetTarget(be_app);
	menu->AddItem(item);

	item = new BMenuItem(B_TRANSLATE("Quit"), new BMessage(B_QUIT_REQUESTED), 'Q');
	menu->AddItem(item);

	menuBar->AddItem(menu);

	return menuBar;
}

void MainWindow::_BuildTabView()
{
	fTabView = new BTabView("tabview");
	fTabView->SetBorder(B_NO_BORDER);
	_BuildNewTab();
}

void
MainWindow::_BuildNewTab()
{
	BTab* firstTab = new BTab();
	fTabView->AddTab((BView*)new GopherTab(), firstTab);
	firstTab->SetLabel("New Tab");
}

