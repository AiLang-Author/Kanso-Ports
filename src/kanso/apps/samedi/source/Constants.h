/*
 * Copyright 2023-2026. All rights reserved.
 * Distributed under the terms of the MIT license.
 *
 * Author:
 *	Humdinger, humdingerb@gmail.com
 *
 */
#ifndef CONSTANTS_H
#define CONSTANTS_H

#define FIRST_LAUNCH '1stl'

#define NOTE 'note'
#define MUTE 'mute'
#define SOLO 'solo'
#define LOOP 'loop'
#define PLAY 'plst'
#define EJECT 'ejec'
#define STOP 'stop'
#define OPEN_SAMPLE 'osam'
#define LOAD_SAMPLE 'lsam'

#define DETECT_NOTE 'dtct'
#define NEW_NOTE 'newn'

#define HELP 'help'
#define OPEN_ENSEMBLE 'open'
#define OPEN_RECENT 'opre'
#define SAVE_ENSEMBLE 'save'
#define SAVE_AS_ENSEMBLE 'saas'
#define CLEARALL 'clra'

#define MIDI_IN_MENU 'miin'
#define CONNECT_ALL 'cona'
#define CONNECT_NONE 'conn'

#define LED_RUNNER 'ledr'

static const int kPadCount = 8;
static const int kMaxRecentEnsembles = 10;
static const int kDefaultNote = 44;


#endif // CONSTANTS_H
