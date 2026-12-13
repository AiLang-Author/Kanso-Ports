/*
 * Copyright 2013 Tri-Edge AI <triedgeai@gmail.com>
 * All rights reserved. Distributed under the terms of the MIT license.
 */

#include "Audio.h"

#include "Assets.h"

_Audio Audio;

_Audio::_Audio()
{
	fEnabled = true;
}


_Audio::~_Audio()
{

}


void
_Audio::SetEnabled(bool b)
{
	fEnabled = b;
}


void
_Audio::PlaySound(int32 sound)
{
	if (!fEnabled)
		return;

	Assets.fPlay.Start(sound);
}
