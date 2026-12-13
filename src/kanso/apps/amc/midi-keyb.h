#include <SupportDefs.h>

// The composer used to read 4-byte USB MIDI packets. The kernel ALSA
// rawmidi port already strips that wrapper and delivers ordinary MIDI.
class UsbRoster {
public:
	status_t Start();
};

void noteOn(int instr, int note, int velocity);
void noteOff(int instr, int note);
