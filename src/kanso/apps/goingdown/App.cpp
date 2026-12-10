/*
 * Copyright 2026, Matt Lacey
 * All rights reserved. Distributed under the terms of the MIT license.
 */


#include "App.h"
#include "MainWindow.h"
#include "Messages.h"

#include <AboutWindow.h>
#include <Catalog.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Application"

const char* kApplicationSignature = "application/x-vnd.MattLacey-GoingDown";

App::App()
	:
	BApplication(kApplicationSignature)
{
	_mainWindow = new MainWindow();
	_mainWindow->Show();
}


App::~App()
{
}


void
App::AboutRequested()
{
	const char* changeLog[] = {
		"1.1 - Adds support for Gopher text search interfaces, and fixes scrolling bugs",
		"1.0 - UI Tweaks and improved scrolling",
		"0.4 - Back button and further bug fixes",
		"0.3 - Major refactor with many bug fixes",
		"0.2 - Scrolling with buggy bars not always rendering",
		"0.1 - First release, no scrolling, rather broken",
		NULL
	};

	BAboutWindow* about
		= new BAboutWindow(B_TRANSLATE_SYSTEM_NAME("GoingDown"), kApplicationSignature);
	about->AddDescription(B_TRANSLATE("A native Gopher client for Haiku, for going down gopher holes.\n\nNow useful for some things!\n\nProject hosted at:\n https://codeberg.org/mattlacey/GoingDown"));
	about->AddCopyright(2026, "Matt Lacey");
	about->AddVersionHistory(changeLog);
	about->SetVersion(BString(changeLog[0]).Truncate(3));
	about->ResizeTo(600, 480);
	about->Show();
}


int
main()
{
	App* app = new App();
	app->Run();
	delete app;
	return 0;
}

void
App::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case _REQ_ERROR:
		case _REQ_COMPLETE:
		case _NEW_CONTENT_ADDED:
		{
			_mainWindow->PostMessage(message);
			break;
		}
		default:
		{
			BApplication::MessageReceived(message);
			break;
		}
	}
}