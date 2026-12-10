#ifndef VWGET_WINDOW_H
#define VWGET_WINDOW_H

#include <Window.h>

#include <atomic>
#include <sys/types.h>
#include <thread>
#include <vector>
#include <string>

class BButton;
class BFilePanel;
class BMessenger;
class BTextControl;
class BTextView;

enum {
	kBrowse = 'brow',
	kStart = 'strt',
	kStopMsg = 'stop',
	kLine = 'line',
	kDone = 'done'
};

class VWGetWindow : public BWindow {
public:
								VWGetWindow();
	virtual						~VWGetWindow();

	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();

private:
			void				Start();
			void				Stop();
			void				AppendLog(const char* text);
			void				ReadOutput(BMessenger messenger, int fd,
									pid_t pid);

			BTextControl*		fUrl;
			BTextControl*		fDest;
			BButton*			fStart;
			BTextView*			fLog;
			BFilePanel*			fPanel;
			std::thread			fThread;
			std::atomic<bool>	fStop;
			pid_t				fPid;
};

#endif
