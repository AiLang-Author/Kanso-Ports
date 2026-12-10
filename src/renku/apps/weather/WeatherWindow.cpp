#include "WeatherWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <Messenger.h>
#include <ScrollView.h>
#include <TextControl.h>
#include <TextView.h>

#include <cctype>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>

namespace {

std::string
Encode(const std::string& text)
{
	std::string out;
	for (unsigned char c : text) {
		if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == ',')
			out.push_back((char)c);
		else if (c == ' ')
			out += "%20";
	}
	return out;
}

}


WeatherWindow::WeatherWindow()
	:
	BWindow(BRect(90, 70, 560, 360), "Weather", B_TITLED_WINDOW, 0),
	fPlace(NULL),
	fFetch(NULL),
	fReport(NULL),
	fStop(false)
{
	BView* background = new BView(Bounds(), "background", B_FOLLOW_ALL, 0);
	background->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	AddChild(background);

	fPlace = new BTextControl(BRect(8, 8, 340, 32), "place", "Place:", "",
		NULL);
	background->AddChild(fPlace);
	fFetch = new BButton(BRect(350, 8, 450, 32), "fetch", "Forecast",
		new BMessage(kFetch));
	fFetch->MakeDefault(true);
	background->AddChild(fFetch);

	BRect frame(0, 0, 440, 220);
	BRect text(frame);
	text.InsetBy(2, 2);
	fReport = new BTextView(frame, "report", text, B_FOLLOW_ALL);
	fReport->MakeEditable(false);
	BScrollView* scroll = new BScrollView("report_scroll", fReport,
		B_FOLLOW_ALL, 0, false, true);
	scroll->MoveTo(8, 48);
	scroll->ResizeTo(450, 230);
	background->AddChild(scroll);
}


WeatherWindow::~WeatherWindow()
{
	Stop();
}


std::string
WeatherWindow::NumberAfter(const std::string& body, const char* key)
{
	std::string needle = std::string("\"") + key + "\":";
	size_t at = body.find(needle);
	if (at == std::string::npos)
		return std::string();
	at += needle.size();
	while (at < body.size() && std::isspace((unsigned char)body[at]))
		at++;
	size_t end = at;
	while (end < body.size()) {
		char c = body[end];
		if (!(std::isdigit((unsigned char)c) || c == '-' || c == '.'))
			break;
		end++;
	}
	return body.substr(at, end - at);
}


std::string
WeatherWindow::RunCurl(const std::string& url)
{
	int fds[2];
	if (pipe(fds) != 0)
		return std::string();

	std::string command = "curl";
	std::string silent = "-fsS";
	std::string maxTime = "--max-time";
	std::string seconds = "20";
	char* argv[] = {
		command.data(), silent.data(), maxTime.data(), seconds.data(),
		const_cast<char*>(url.c_str()), NULL
	};

	pid_t pid = fork();
	if (pid < 0) {
		close(fds[0]);
		close(fds[1]);
		return std::string();
	}
	if (pid == 0) {
		int input = open("/dev/null", O_RDONLY);
		if (input >= 0)
			dup2(input, STDIN_FILENO);
		dup2(fds[1], STDOUT_FILENO);
		dup2(fds[1], STDERR_FILENO);
		close(fds[0]);
		close(fds[1]);
		execvp(argv[0], argv);
		const char* failure = "cannot execute curl\n";
		write(STDERR_FILENO, failure, strlen(failure));
		_exit(127);
	}
	close(fds[1]);
	std::string body;
	char buffer[512];
	while (!fStop.load()) {
		ssize_t count = read(fds[0], buffer, sizeof(buffer));
		if (count == 0)
			break;
		if (count < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		body.append(buffer, buffer + count);
	}
	close(fds[0]);
	if (fStop.load())
		kill(pid, SIGTERM);
	int status = 0;
	while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
	}
	if (status != 0)
		return std::string();
	return body;
}


void
WeatherWindow::Stop()
{
	fStop.store(true);
	if (fThread.joinable())
		fThread.join();
}


void
WeatherWindow::Fetch()
{
	if (fThread.joinable())
		return;
	std::string place = fPlace->Text();
	if (place.empty()) {
		(new BAlert("Weather", "Enter a place.", "OK"))->Go();
		return;
	}
	fStop.store(false);
	fFetch->SetEnabled(false);
	fReport->SetText("Fetching.\n");
	BMessenger messenger(this);
	fThread = std::thread([this, messenger, place]() {
		std::string encoded = Encode(place);
		std::string geo = RunCurl(
			"https://geocoding-api.open-meteo.com/v1/search?name="
			+ encoded + "&count=1");
		std::string lat = NumberAfter(geo, "latitude");
		std::string lon = NumberAfter(geo, "longitude");
		std::string text;
		if (lat.empty() || lon.empty()) {
			text = "No match, or curl is missing.\n";
		} else {
			std::string forecast = RunCurl(
				"https://api.open-meteo.com/v1/forecast?latitude=" + lat
				+ "&longitude=" + lon
				+ "&current=temperature_2m"
				+ "&daily=temperature_2m_max,temperature_2m_min"
				+ "&forecast_days=1&timezone=auto");
			std::string now = NumberAfter(forecast, "temperature_2m");
			std::string high = NumberAfter(forecast, "temperature_2m_max");
			std::string low = NumberAfter(forecast, "temperature_2m_min");
			if (now.empty())
				text = "The forecast did not return a temperature.\n";
			else {
				text = place + "\nNow " + now + " C\n";
				if (!low.empty() && !high.empty())
					text += "Today " + low + " / " + high + " C\n";
			}
		}
		BMessage report(kReport);
		report.AddString("text", text.c_str());
		messenger.SendMessage(&report, (BHandler*)NULL, 20000);
	});
}


void
WeatherWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kFetch:
			Fetch();
			break;
		case kReport:
			if (fThread.joinable())
				fThread.join();
			fFetch->SetEnabled(true);
			fReport->SetText(message->FindString("text"));
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}


bool
WeatherWindow::QuitRequested()
{
	Stop();
	if (be_app->CountWindows() <= 1)
		be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}
