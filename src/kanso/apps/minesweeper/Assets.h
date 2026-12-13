/*
 * Copyright 2013 Tri-Edge AI <triedgeai@gmail.com>
 * All rights reserved. Distributed under the terms of the MIT license.
 */

#ifndef _ASSETS_H_
#define _ASSETS_H_

#include <Application.h>
#include <Bitmap.h>
#include <TranslationUtils.h>
#include <TranslatorFormats.h>
#include <Resources.h>

#include "SamplePlay.h"

class _Assets {
public:
	struct {
		BBitmap* boom[5];
		BBitmap* digits	[10];

		struct {
			BBitmap* defeat;
			BBitmap* happy;
			BBitmap* oh;
			BBitmap* victory;
		} face;

		BBitmap* signs	[9];

		BBitmap* button;
		BBitmap* flag;
		BBitmap* flagmine;
		BBitmap* hover;
		BBitmap* icon;
		BBitmap* mark;
		BBitmap* mine;
		BBitmap* press;
		BBitmap* red;
		BBitmap* redmine;
	} gfx;

	struct {
		int32 boom;
		int32 click;
		int32 start;
		int32 victory;
	} sfx;

	SamplePlay			fPlay;

						_Assets();
	void LoadAll();

private:
	BBitmap*			_LoadImage(const char* name);
	int32				_LoadSound(const char* name);

	BResources*			fResources;
};

extern _Assets Assets;

#endif
