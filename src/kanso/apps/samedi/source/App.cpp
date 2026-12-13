/*
 * Copyright 2023. All rights reserved.
 * Distributed under the terms of the MIT license.
 *
 * Author:
 *	Humdinger, humdingerb@gmail.com
 */

#include <AboutWindow.h>
#include <Alert.h>
#include <Catalog.h>
#include <MimeType.h>
#include <PathFinder.h>
#include <Resources.h>
#include <Roster.h>
#include <StringList.h>

#include "App.h"
#include "MainWindow.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "App"

const char* kAppName = B_TRANSLATE_SYSTEM_NAME("Samedi");
const char* kAppSignature = "application/x-vnd.humdinger-Samedi";
const char* kSampleMimeType = "audio/";
const char* kEnsembleMimeType = "application/x-vnd.humdinger-Samedi-ensemble";


App::App()
	:
	BApplication(kAppSignature)
{
	fMainWindow = new MainWindow();
	fMainWindow->Show();
}


App::~App()
{
}


void
App::AboutRequested()
{
	BAboutWindow* aboutW
		= new BAboutWindow(kAppName, kAppSignature);
	aboutW->AddDescription(B_TRANSLATE(
		"Samedi provides 8 pads for loading audio samples, which can be triggered "
		"via notes played over MIDI."));
		
	aboutW->AddCopyright(2023, "Humdinger");

	const char* authors[] = {
		"Humdinger",
		"Philippe Houdoin",
		NULL
	};

	aboutW->AddAuthors(authors);
	
	aboutW->Show();
}


void
App::ArgvReceived(int32 argc, char** argv)
{
	BMessenger messenger(fMainWindow);
	BMessage message(B_REFS_RECEIVED);

	BEntry entry(argv[1], true); // traverse links
	entry_ref ref;
	entry.GetRef(&ref);

	if (entry.Exists())
		message.AddRef("refs", &ref);
	else {
		printf("%s: Ensemble not found: %s\n", argv[0], argv[1]);
		return;
	}
	messenger.SendMessage(&message);
}


void
App::MessageReceived(BMessage* msg)
{
	switch (msg->what) {
		case FIRST_LAUNCH:
		{
			_ShowLatencyAlert();
			break;
		}
		default:
		{
			BApplication::MessageReceived(msg);
			break;
		}
	}
}


void
App::ReadyToRun()
{
	_InstallMimeType();
}


void
App::RefsReceived(BMessage* message)
{
	fMainWindow->PostMessage(message);
}


// #pragma mark -


void
App::_InstallMimeType()
{
	// install mime type of ensembles
	BMimeType mime(kEnsembleMimeType);
	if (mime.InitCheck() < B_OK)
		return;

	mime.Delete();

	status_t ret = mime.Install();
	if (ret < B_OK) {
		fprintf(stderr, "Could not install mime type: %s.\n", strerror(ret));
		return;
	}

	// set preferred app
	if (mime.SetPreferredApp(kAppSignature) < B_OK)
		fprintf(stderr, "Could not set preferred app!\n");

	// set descriptions
	if (mime.SetShortDescription(
			B_TRANSLATE_COMMENT("Samedi ensemble", "MIME type short description")) < B_OK)
		fprintf(stderr, "Could not set short description of mime type!\n");
	if (mime.SetLongDescription(
			B_TRANSLATE_COMMENT("Samedi ensemble of audio samples", "MIME type long description"))
		!= B_OK)
		fprintf(stderr, "Could not set long description of mime type!\n");

	// set document icons
	BResources* resources = AppResources();
	// does not need to be freed (belongs to BApplication base)
	if (resources == NULL) {
		fprintf(stderr, "Could not find app resources.\n");
		return;
	}

	size_t size;
	const void* iconData;

	iconData = resources->LoadResource('VICN', kEnsembleMimeType, &size);
	if (iconData && mime.SetIcon((uint8*)iconData, size) < B_OK)
		fprintf(stderr, "Could not set vector icon of mime type.\n");
}


void
App::_ShowLatencyAlert()
{
	BString text(B_TRANSLATE("If you experience delays between hitting a key and "
		"hearing a sound, please see the 'Latency' section of Samedi's Help document."));

	BAlert* alert = new BAlert("First launch", text,
		B_TRANSLATE("Cancel"), B_TRANSLATE("Show latency help"));
	alert->SetShortcut(0, B_ESCAPE);
	alert->MoveTo(BPoint(280, 250));
	int32 choice = alert->Go();

	switch (choice) {
		case 0:
			return;
		case 1:
		{
			BPathFinder pathFinder;
			BStringList paths;
			BPath path;
			BEntry entry;

			status_t error = pathFinder.FindPaths(B_FIND_PATH_DOCUMENTATION_DIRECTORY,
				"packages/samedi", paths);

			for (int i = 0; i < paths.CountStrings(); ++i) {
				if (error == B_OK && path.SetTo(paths.StringAt(i)) == B_OK
					&& path.Append("ReadMe.html") == B_OK) {
					entry = path.Path();
					if (!entry.Exists())
						continue;
					BMessage message(B_REFS_RECEIVED);
					BString url;
					url << "file://" << path.Path() << "#latency";
					message.AddString("url", url);
					be_roster->Launch("text/html", &message);
				}
			}
		}
	}
}


int
main()
{
	App* app = new App();
	app->Run();
	delete app;
	return 0;
}
