/*
 * Copyright 2013 Tri-Edge AI <triedgeai@gmail.com>
 * All rights reserved. Distributed under the terms of the MIT license.
 */

#ifndef _AUDIO_H_
#define _AUDIO_H_

#include <SupportDefs.h>

class _Audio {
public:
							_Audio();
							~_Audio();

	void					SetEnabled(bool b);

	void					PlaySound(int32 sound);

private:
	bool					fEnabled;

};

extern _Audio Audio;

#endif
