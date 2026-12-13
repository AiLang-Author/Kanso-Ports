#include <stdio.h>

#include <alsa/asoundlib.h>

#include "midi-keyb.h"

void alert(const char *form, ...);

static snd_rawmidi_t*
open_rawmidi_input()
{
	int card = -1;
	while (snd_card_next(&card) >= 0 && card >= 0) {
		char ctlName[32];
		snprintf(ctlName, sizeof(ctlName), "hw:%d", card);
		snd_ctl_t* ctl = NULL;
		if (snd_ctl_open(&ctl, ctlName, 0) < 0)
			continue;

		snd_rawmidi_t* opened = NULL;
		int device = -1;
		while (snd_ctl_rawmidi_next_device(ctl, &device) >= 0 && device >= 0) {
			snd_rawmidi_info_t* info;
			snd_rawmidi_info_alloca(&info);
			snd_rawmidi_info_set_device(info, device);
			snd_rawmidi_info_set_stream(info, SND_RAWMIDI_STREAM_INPUT);
			snd_rawmidi_info_set_subdevice(info, 0);
			if (snd_ctl_rawmidi_info(ctl, info) < 0)
				continue;

			char port[32];
			snprintf(port, sizeof(port), "hw:%d,%d", card, device);
			if (snd_rawmidi_open(&opened, NULL, port, 0) < 0)
				continue;
			printf("ALSA rawmidi input %s (%s)\n",
				port, snd_rawmidi_info_get_name(info));
			break;
		}
		snd_ctl_close(ctl);
		if (opened != NULL)
			return opened;
	}
	return NULL;
}

status_t
UsbRoster::Start()
{
	snd_rawmidi_t* in = open_rawmidi_input();
	if (in == NULL) {
		alert("No ALSA rawmidi input");
		return B_ERROR;
	}

	int instr = 1;
	unsigned char running = 0;
	int need = 0;
	int got = 0;
	unsigned char message[2];
	unsigned char buffer[256];

	for (;;) {
		ssize_t count = snd_rawmidi_read(in, buffer, sizeof(buffer));
		if (count <= 0) {
			printf("idle\n");
			snd_rawmidi_close(in);
			return B_OK;
		}

		for (ssize_t i = 0; i < count; i++) {
			unsigned char byte = buffer[i];
			if (byte >= 0xF8)
				continue;
			if (byte >= 0xF0) {
				running = 0;
				need = 0;
				got = 0;
				continue;
			}
			if (byte & 0x80) {
				unsigned char type = byte & 0xF0;
				running = byte;
				got = 0;
				if (type == 0xC0 || type == 0xD0)
					need = 1;
				else if (type >= 0x80 && type <= 0xE0)
					need = 2;
				else {
					running = 0;
					need = 0;
				}
				continue;
			}
			if (running == 0 || need == 0)
				continue;

			message[got++] = byte;
			if (got < need)
				continue;
			got = 0;

			int data1 = message[0];
			int data2 = need == 2 ? message[1] : 0;
			switch (running & 0xF0) {
				case 0x90:
					if (data2 > 0)
						noteOn(instr, data1, data2);
					else
						noteOff(instr, data1);
					break;
				case 0x80:
					noteOff(instr, data1);
					break;
				case 0xC0:
					instr = data1 + 1;
					printf("  instr: %d\n", instr);
					break;
				case 0xB0:
					if (data1 == 0x07)
						printf("  volume: %d\n", data2);
					else
						printf("  modulation: %d\n", data2);
					break;
				default:
					break;
			}
		}
	}
}
