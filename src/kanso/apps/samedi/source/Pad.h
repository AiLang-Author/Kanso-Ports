/*
 * Copyright 2023-2026. All rights reserved.
 * Distributed under the terms of the MIT license.
 *
 * Authors:
 *	 Humdinger, humdingerb@gmail.com
 *   phoudoin, philippe.houdoin@gmail.com
 *
 */
#ifndef PAD_H
#define PAD_H


#include <Button.h>
#include <MessageRunner.h>
#include <Sound.h>
#include <SoundPlayer.h>
#include <Path.h>
#include <StringView.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <View.h>


class Pad : public BView {
public:
					Pad(int32 number, int32 note);
	virtual			~Pad();

	virtual	void	AttachedToWindow();
	virtual void	KeyDown(const char* bytes, int32 numBytes);
	virtual void	MessageReceived(BMessage* msg);
	virtual void 	DrawAfterChildren(BRect updateRect);

	void			Play(int32 note);
	void			Mute(int32 state);

	void			SetNote(int32 note);
	int32			GetNote() { return fNote; };

	void			SetSample(BPath sample);
	BString			GetSamplePath() { return fSamplePath.Path(); };

private:
	void			_Eject();
	void			_ReleaseSample();
	BString			_ConvertMidiToNote(int32 midinote);
	void			_SetDetectMode(bool state);
	void			_EnablePlayerButtons(bool enable);
	void			_SetPlaying(bool playing);

	int32			fPadNumber;
	int32			fNote;
	BPath			fSamplePath;

	BButton*		fDetectButton;
	BButton*		fMuteButton;
	BButton*		fSoloButton;
	BButton*		fLoopButton;
	BButton*		fSampleButton;
	BButton*		fPlayerButton;
	BButton*		fEjectButton;

	BTextControl*	fNoteControl;

	bool			fLooping;
	BSound*			fSample;
	BSoundPlayer*	fOutput;
	BSoundPlayer::play_id fPlayId;
	bigtime_t		fPlayerStartTime;
	BMessageRunner*	fLEDRunner;
};


#endif // PAD_H
