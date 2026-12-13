//
//TOutput.h
//
#ifndef TOUTPUT_H
#define TOUTPUT_H
#include <stdio.h>
#include <Looper.h>
#include <View.h>
#include <MidiProducer.h>
#include <MidiConsumer.h>
#include <Beep.h>
#include "GmPrograms.h"

class BLooper;


class TOutput : public BLooper
{ 
public: 
            TOutput(BView* view,const char* name); 
    void    MessageReceived(BMessage* message);
    void	SetTarget(BLooper* looper);
    void	HandleData(int	CH, int number, int data);
    bool	QuitRequested();
    
    
    char* mididistname;
    BMidiConsumer* mididistination;
	BMidiLocalProducer* midiout;
	int statusofctrl[3];
	int status[8];
	int	outputstatus[4];//	type of output device; 1: Bsynth
	bool playing;					//	-10:percussion of Bsynth (CH10)
						//	-126:midi1
						//  -127:midi2
	
	
private:
	void sprayNoteOn(int channel, int note, int velocity);
	void sprayNoteOff(int channel, int note, int velocity);
	void sprayProgram(int channel, int program);
	void sprayBend(int channel, int msb);
	void sprayReverb(int mode);

	BLooper* targetlooper;
	int	voldata[8][16];
	int playingdata[8];
	BView*	target;
	
	int velosity[8];
	
	
	int	ctrldata[3];
	float velfactor[3];
	
	
}; 

#endif