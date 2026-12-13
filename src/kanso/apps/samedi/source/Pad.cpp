/*
 * Copyright 2023-2026. All rights reserved.
 * Distributed under the terms of the MIT license.
 *
 * Authors:
 *	 Humdinger, humdingerb@gmail.com
 *   phoudoin, philippe.houdoin@gmail.com
 *
 */

#include "Constants.h"
#include "Pad.h"

#include <Bitmap.h>
#include <Catalog.h>
#include <ControlLook.h>
#include <IconUtils.h>
#include <LayoutBuilder.h>

#include <stdio.h>
#include <stdlib.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Pad"

static const char* kNoSample = B_TRANSLATE_MARK("click or drop to load a sample");
static const char* kSampleNotFound = B_TRANSLATE_MARK("Failed loading '%samplefile%'");
static const bigtime_t kPlayAtttackDuration = 200000; // 200ms
static const bigtime_t kActiveLEDPeriod = 50000; // 50ms
static const bigtime_t kInactiveLEDPeriod = 10000000; // 100s

static const char* kPlayLabel = "⯈";
static const char* kStopLabel = "⏹";
static const char* kEjectLabel = "⏏";

static const pattern stripePattern = {
	0xcc,	// 11001100
	0x66,	// 01100110
	0x33,	// 00110011
	0x99,	// 10011001
	0xcc,	// 11001100
	0x66,	// 01100110
	0x33,	// 00110011
	0x99,	// 10011001
};

// (midinote % 12) = the note index
// (midinote / 11) - 1 = the octave.
static const char* note[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };


class SampleButton : public BButton {
public:
					SampleButton(BMessage* msg);
	virtual			~SampleButton() {};

	virtual void	Draw(BRect updateRect);
	virtual void 	MouseMoved(BPoint where, uint32 code, const BMessage* dragMessage);

private:
	bool			fInside;
};


SampleButton::SampleButton(BMessage* msg)
	: BButton("sample", B_TRANSLATE_NOCOLLECT(kNoSample), msg),
	fInside(false)
{
	SetFlat(true);
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
}


void
SampleButton::MouseMoved(BPoint where, uint32 code, const BMessage* dragMessage)
{
	fInside = (code != B_EXITED_VIEW) && Bounds().Contains(where);
	BButton::MouseMoved(where, code, dragMessage);
}


void
SampleButton::Draw(BRect updateRect)
{
	// let the default BButton do its usual drawing
	BButton::Draw(updateRect);

	bool noSample = strcmp(Label(), kNoSample) == 0;
	if (noSample && !fInside && !IsTracking()) {
		// empty sample, no currently in hover/click/drop action
		// draw a drop zone area instead!

		SetDrawingMode(B_OP_ALPHA);
		SetLowColor(0, 0, 0, 0);
		rgb_color color = tint_color(ui_color(B_CONTROL_BACKGROUND_COLOR),
			ui_color(B_CONTROL_BACKGROUND_COLOR).IsDark() ? 0.9 : 1.2);
		SetHighColor(color);

		BRect bounds = Bounds();
		FillRect(bounds, B_SOLID_LOW);
		StrokeRect(bounds);
		FillRect(bounds.InsetByCopy(3, 3), stripePattern);

		// no stripes under the label for better readability
		BFont font;
		GetFont(&font);
		const char* label = Label();
		BRect stringRect;
		escapement_delta delta = { 0.0, 0.0 };
		font.GetBoundingBoxesForStrings(&label, 1, B_SCREEN_METRIC, &delta, &stringRect);
		BRect rect(
			(bounds.Width() - stringRect.Width()) / 2,
			(bounds.Height() - stringRect.Height()) / 2 + 1,
			((bounds.Width() - stringRect.Width()) / 2) + stringRect.Width(),
			((bounds.Height() - stringRect.Height()) / 2) + stringRect.Height());
		SetHighColor(ui_color(B_CONTROL_BACKGROUND_COLOR));
		FillRect(rect.InsetBySelf(-4, -2));

		int32 flags = be_control_look->Flags(this);
		rgb_color base = ui_color(B_CONTROL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_CONTROL_TEXT_COLOR);
		be_control_look->DrawLabel(this, Label(), bounds, updateRect, base, flags,
			BAlignment(B_ALIGN_CENTER, B_ALIGN_MIDDLE), &text);
	}
}


// #pragma mark -


Pad::Pad(int32 number, int32 note)
	:
	BView("pad", B_WILL_DRAW | B_DRAW_ON_CHILDREN | B_PULSE_NEEDED | B_SUPPORTS_LAYOUT),
	fPadNumber(number),
	fNote(note),
	fSamplePath(""),
	fLooping(false),
	fSample(NULL),
	fOutput(NULL),
	fPlayId(-1),
	fPlayerStartTime(0)
{
	BString padNr;
	padNr << fPadNumber + 1;
	BString noteNr(_ConvertMidiToNote(fNote));
	fNoteControl = new BTextControl("notecontrol", padNr, noteNr, NULL);
	fNoteControl->TextView()->MakeEditable(false);
	fNoteControl->TextView()->MakeSelectable(false);

	fDetectButton = new BButton("" , new BMessage(DETECT_NOTE));
	fDetectButton->SetBehavior(BButton::B_TOGGLE_BEHAVIOR);
	fDetectButton->SetToolTip(B_TRANSLATE("Detect MIDI note"));

	fMuteButton = new BButton("M", new BMessage(MUTE));
	fMuteButton->SetBehavior(BButton::B_TOGGLE_BEHAVIOR);
	fMuteButton->SetToolTip(B_TRANSLATE("Mute"));

	fSoloButton = new BButton("S" , new BMessage(SOLO));
	fSoloButton->SetBehavior(BButton::B_TOGGLE_BEHAVIOR);
	fSoloButton->SetToolTip(B_TRANSLATE("Solo"));

	fLoopButton = new BButton("∞" , new BMessage(LOOP));
	fLoopButton->SetBehavior(BButton::B_TOGGLE_BEHAVIOR);
	fLoopButton->SetToolTip(B_TRANSLATE("Loop"));

	fSampleButton = new SampleButton(new BMessage(OPEN_SAMPLE));

	fPlayerButton = new BButton(kPlayLabel, new BMessage(PLAY));
	fEjectButton = new BButton(kEjectLabel, new BMessage(EJECT));
	_EnablePlayerButtons(false);

	// limit widget sizes
	float height;
	fNoteControl->GetPreferredSize(NULL, &height);
	BSize size(height + 2, height);
	fMuteButton->SetExplicitSize(size);
	fSoloButton->SetExplicitSize(size);
	fLoopButton->SetExplicitSize(size);
	fPlayerButton->SetExplicitSize(size);
	fEjectButton->SetExplicitSize(size);

	float width = height * 0.7;
	size = BSize(width, height);
	fDetectButton->SetExplicitSize(size);

	width = be_plain_font->StringWidth("XXXXXXX");
	size = BSize(width, height);
	fNoteControl->SetExplicitSize(size);

	fSampleButton->SetExplicitMinSize(BSize(B_SIZE_UNSET, B_SIZE_UNSET));

	const float kSpacing = be_control_look->DefaultItemSpacing();

	BLayoutBuilder::Group<>(this, B_HORIZONTAL, 0)
		.SetInsets(B_USE_WINDOW_SPACING, kSpacing / 2, B_USE_WINDOW_SPACING, kSpacing / 2)
		.Add(fNoteControl)
		.Add(fDetectButton)
		.AddStrut(B_USE_SMALL_SPACING)
		.Add(fMuteButton)
		.Add(fSoloButton)
		.Add(fLoopButton)
		.AddStrut(B_USE_SMALL_SPACING)
		.Add(fSampleButton)
		.AddStrut(B_USE_SMALL_SPACING)
		.Add(fPlayerButton)
		.Add(fEjectButton)
	.End();

	SetEventMask(B_KEYBOARD_EVENTS);
}


Pad::~Pad()
{
	_ReleaseSample();
	delete fLEDRunner;
}


void
Pad::AttachedToWindow()
{
	fNoteControl->SetTarget(this);
	fDetectButton->SetTarget(this);
	fMuteButton->SetTarget(this);
	fSoloButton->SetTarget(this);
	fLoopButton->SetTarget(this);
	fSampleButton->SetTarget(this);
	fPlayerButton->SetTarget(this);
	fEjectButton->SetTarget(this);

	fLEDRunner = new BMessageRunner(this, new BMessage(LED_RUNNER), kInactiveLEDPeriod);
}


void
Pad::KeyDown(const char* bytes, int32 numBytes)
{
	if (Window()->IsActive() == false)
		return;

	if (bytes[0] == B_ESCAPE) {
		if (fDetectButton->Value() == B_CONTROL_ON)
			_SetDetectMode(false);
	} else {
		uint8 key = bytes[0];
		if (key == '0' + fPadNumber + 1)
			BMessenger(this).SendMessage(new BMessage(PLAY));
	}
	BView::KeyDown(bytes, numBytes);
}


void
Pad::MessageReceived(BMessage* msg)
{
	switch (msg->what) {
		case LED_RUNNER:
		{
			if (fPlayerStartTime == 0)
				break;

			if (fSample != NULL && fOutput != NULL) {
				if (fOutput->IsPlaying(fPlayId) == false) {
					// printf("[%d] Player stopped.\n", fPadNumber + 1);
					if (fLooping)
						BMessenger(this).SendMessage(new BMessage(PLAY));
					else
						_SetPlaying(false);
				} else {
					// still playing, keep giving feedback
					BRect rect = fDetectButton->Frame();
					Invalidate(rect);
				}
			}
			break;
		}
		case NOTE:
		{
			BString newNote = fNoteControl->Text();
			if (newNote == "") {
				newNote << fNote;
				fNoteControl->SetText(newNote);
			} else
				fNote = atoi(newNote);

			fNoteControl->MakeFocus(false);

			if (fDetectButton->Value() == B_CONTROL_ON)
				_SetDetectMode(false);

			break;
		}
		case DETECT_NOTE:
		{
			if (fDetectButton->Value() == B_CONTROL_ON) {
				fNoteControl->SetText("?");
				_SetDetectMode(true);
			} else
				_SetDetectMode(false);

			break;
		}
		case MUTE:
		{
			Mute(fMuteButton->Value());
			break;
		}
		case SOLO:
		{
			msg->AddInt32("pad", fPadNumber);
			msg->AddInt32("solo", fSoloButton->Value());
			Window()->PostMessage(msg);
			break;
		}
		case LOOP:
		{
			fLooping = fLoopButton->Value() == B_CONTROL_ON;
			break;
		}
		case OPEN_SAMPLE:
		{
			msg->AddInt32("pad", fPadNumber);
			Window()->PostMessage(msg);
			break;
		}
		case PLAY:
		{
			fLooping = fLoopButton->Value() == B_CONTROL_ON;
			if ((fSample != NULL) && (fMuteButton->Value() == B_CONTROL_OFF)) {
				if (fDetectButton->Value() == B_CONTROL_ON)
					_SetDetectMode(false);

				if (fOutput != NULL) {
					if (fPlayId >= 0)
						fOutput->StopPlaying(fPlayId);
					fPlayId = fOutput->StartPlaying(fSample, 0, 1.0f);
				}
				fPlayerStartTime = 0;	// Needed to handling play *re*starting
				_SetPlaying(true);
			}
			break;
		}
		case STOP:
		{
			if (fOutput != NULL && fPlayId >= 0)
				fOutput->StopPlaying(fPlayId);
			fPlayId = -1;
			fLooping = false;
			break;
		}
		case EJECT:
		{
			_Eject();
			break;
		}
		default:
		{
			BView::MessageReceived(msg);
			break;
		}
	}
}


void
Pad::DrawAfterChildren(BRect updateRect)
{
	if (fPlayerStartTime == 0)
		return;

	// draw an overlay over the Detect button, used as
	// "LED" visual indicator
	BRect rect = fDetectButton->Frame();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);

	if (system_time() - fPlayerStartTime <= kPlayAtttackDuration) {
		SetHighColor(0, 255, 0, 128);	// 50% translucent green overlay
	} else {
		SetHighColor(200, 255, 0, 96);	// 37% translucent yellow overlay
		rect.InsetBy(2, 2); // a bit less glowing
	}

	FillRect(rect);
}


// #pragma mark -


void
Pad::Mute(int32 state)
{
	fMuteButton->SetValue(state);

	if (state == B_CONTROL_ON) {
		fSoloButton->SetValue(B_CONTROL_OFF); // in case this pad was in solo mode
		if (fOutput != NULL && fPlayId >= 0)
			fOutput->StopPlaying(fPlayId);
		fPlayId = -1;
		_SetPlaying(false);
	}
}


void
Pad::Play(int32 note)
{
	if (fDetectButton->Value() == B_CONTROL_ON) {
		SetNote(note);
		return;
	}

	if (fMuteButton->Value() == B_CONTROL_ON)
		return;

	if (note != fNote)
		return;

	if (fSample != NULL && fOutput != NULL) {
		if (fPlayId >= 0)
			fOutput->StopPlaying(fPlayId);
		fPlayId = fOutput->StartPlaying(fSample, 0, 1.0f);
		fPlayerStartTime = 0;	// Needed to handling play *re*starting
		_SetPlaying(true);
	}
}


void
Pad::SetNote(int32 note)
{
	fNote = note;
	_SetDetectMode(false);
}


void
Pad::SetSample(BPath sample)
{
	if (sample.InitCheck() != B_OK) {
		_Eject();
		return;
	}

	fSamplePath = sample;
	_ReleaseSample();

	entry_ref ref;
	if (get_ref_for_path(fSamplePath.Path(), &ref) != B_OK) {
		fSampleButton->SetLabel(B_TRANSLATE_NOCOLLECT(kSampleNotFound));
		_EnablePlayerButtons(false);
		_SetPlaying(false);
		return;
	}

	fSample = new BSound(&ref, false);
	if (fSample->InitCheck() == B_OK) {
		media_raw_audio_format format = fSample->Format();
		fOutput = new BSoundPlayer(&format, "Samedi");
		fOutput->Start();
		fSampleButton->SetLabel(fSamplePath.Leaf());
		fSampleButton->SetIcon(NULL); // was possibly a warning icon
		_EnablePlayerButtons(true);

	} else {
		fSample->ReleaseRef();
		fSample = NULL;
		// failure to load sample file
		BString label(B_TRANSLATE_NOCOLLECT(kSampleNotFound));
		label.ReplaceFirst("%samplefile%", fSamplePath.Leaf());
		fSampleButton->SetLabel(label);
		_EnablePlayerButtons(false);

		// Get alert icon
		BBitmap* alertIcon = new BBitmap(BRect(BPoint(0, 0), be_control_look->ComposeIconSize(B_MINI_ICON)), B_RGBA32);
		if (BIconUtils::GetSystemIcon("dialog-warning", alertIcon) == B_OK)
			fSampleButton->SetIcon(alertIcon);
		else
			delete alertIcon;
	}

	_SetPlaying(false);
}


void
Pad::_ReleaseSample()
{
	if (fOutput != NULL && fPlayId >= 0)
		fOutput->StopPlaying(fPlayId);
	fPlayId = -1;
	if (fSample != NULL) {
		fSample->ReleaseRef();
		fSample = NULL;
	}
	delete fOutput;
	fOutput = NULL;
}


void
Pad::_Eject()
{
	fSampleButton->SetLabel(B_TRANSLATE_NOCOLLECT(kNoSample));
	fSamplePath = BPath("");

	_ReleaseSample();
	_SetPlaying(false);
	_EnablePlayerButtons(false);
}


BString
Pad::_ConvertMidiToNote(int32 midinote)
{
	BString text;
	text << note[(fNote % 12)] << (fNote / 11) - 1;
	return text;
}


void
Pad::_SetDetectMode(bool state)
{
	if (state == true) {
		fDetectButton->SetValue(B_CONTROL_ON);
		fNoteControl->SetToolTip(B_TRANSLATE("Press key"));
		fNoteControl->MarkAsInvalid(true);
	} else {
		fDetectButton->SetValue(B_CONTROL_OFF);
		fNoteControl->SetText(_ConvertMidiToNote(fNote));
		fNoteControl->SetToolTip("");
		fNoteControl->MakeFocus(false);
		fNoteControl->MarkAsInvalid(false);
	}
}


void
Pad::_EnablePlayerButtons(bool enable)
{
	fPlayerButton->SetEnabled(enable);
	fEjectButton->SetEnabled(enable);
}


void
Pad::_SetPlaying(bool playing)
{
	if ((fPlayerStartTime == 0 && playing) || (fPlayerStartTime != 0 && !playing)) {
		fPlayerStartTime = playing ? system_time() : 0;
		BRect rect = fDetectButton->Frame();
		Invalidate(rect);
		
		fPlayerButton->SetLabel(playing ? kStopLabel : kPlayLabel);
		fPlayerButton->SetMessage(new BMessage(playing ? STOP : PLAY));

		fLEDRunner->SetInterval(playing ? kActiveLEDPeriod : kInactiveLEDPeriod);
	}
}
