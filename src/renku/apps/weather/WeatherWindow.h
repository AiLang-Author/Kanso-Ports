#ifndef WEATHER_WINDOW_H
#define WEATHER_WINDOW_H

#include <Window.h>

#include <atomic>
#include <string>
#include <thread>

class BButton;
class BTextControl;
class BTextView;

enum {
	kFetch = 'ftch',
	kReport = 'rprt'
};

class WeatherWindow : public BWindow {
public:
								WeatherWindow();
	virtual						~WeatherWindow();

	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();

private:
			void				Fetch();
			void				Stop();
			std::string			RunCurl(const std::string& url);
			static std::string	NumberAfter(const std::string& body,
									const char* key);

			BTextControl*		fPlace;
			BButton*			fFetch;
			BTextView*			fReport;
			std::thread			fThread;
			std::atomic<bool>	fStop;
};

#endif
