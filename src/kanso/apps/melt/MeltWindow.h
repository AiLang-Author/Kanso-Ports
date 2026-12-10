#ifndef MELT_WINDOW_H
#define MELT_WINDOW_H

#include <Window.h>

#include <atomic>
#include <sys/types.h>
#include <thread>
#include <vector>
#include <string>

class BButton;
class BFilePanel;
class BListView;
class BMessenger;
class BTextControl;
class BTextView;

enum {
	kAdd = 'addf',
	kRemove = 'rmvf',
	kStart = 'strt',
	kStopMsg = 'stop',
	kLine = 'line',
	kDone = 'done'
};

class MeltWindow : public BWindow {
public:
								MeltWindow();
	virtual						~MeltWindow();

	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();

private:
			void				Start();
			void				Stop();
			void				AppendLog(const char* text);
			void				ReadOutput(BMessenger messenger, int fd,
									pid_t pid);

			BTextControl*		fVolume;
			BTextControl*		fOutput;
			BListView*			fList;
			BButton*			fStart;
			BTextView*			fLog;
			BFilePanel*			fPanel;
			std::thread			fThread;
			std::atomic<bool>	fStop;
			pid_t				fPid;
};

#endif
