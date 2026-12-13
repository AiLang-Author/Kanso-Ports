#ifndef BUZZWINDOW_H
#define BUZZWINDOW_H

#include <Window.h>
#include <Button.h>
#include <StringView.h>
#include <Entry.h>
#include <PlaySound.h>
#include <TextControl.h>
#include <String.h>
//------------------------------------------------------------------------
static bool Playing;
int32 TimerThread(void* data);
//------------------------------------------------------------------------
class AClock
{
 private:
	entry_ref SoundRef;
	bool HasSound;
	bigtime_t Interval; //every 'Interval' ticks, we beep
	int Second; //seconds elapsed
	int Minute; //minutes elapsed
	int Hour; //hour elapsed
	bigtime_t Temps; //number of ticks elapsed

 public :
	AClock() {HasSound=false; Interval=0; Second=0; Minute=0; Hour=0; Temps=0;}
	void Restart() {Temps=0;}
	void SetSound(const entry_ref& ref) {SoundRef = ref; HasSound = true;}
	bigtime_t GetInterval() {return Interval;}
	void SetInterval(bigtime_t t) {Interval = t;}
	void PlaySound() {if(HasSound) play_sound(&SoundRef, true, false, true);}
	void AddTime(bigtime_t t) {Temps += t;}
	short int GetHour() {return Temps/3600000000;}
	short int GetMinute() {return (Temps/60000000) % 60;}
	short int GetSecond() {return (Temps/1000000) % 60;}
};
//------------------------------------------------------------------------
class BuzzWindow : public BWindow
{
	friend int32 TimerThread(void* data);

 private:
	BStringView* SoundName;
	BStringView* Seconds;
	BStringView* TimeElapsed;
	BButton* TestButton;
	BButton* StartButton;
	BTextControl* IntervalControl;
	AClock* MyClock;
	thread_id ClockId;
	void Start();

 public:
	BuzzWindow();
	virtual	bool QuitRequested();
	virtual void MessageReceived(BMessage* message);
};

#endif
