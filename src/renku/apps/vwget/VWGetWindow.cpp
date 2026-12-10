#include "VWGetWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <Entry.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <Messenger.h>
#include <Path.h>
#include <String.h>
#include <ScrollView.h>
#include <TextControl.h>
#include <TextView.h>

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>

VWGetWindow::VWGetWindow()
	:
	BWindow(BRect(80, 60, 740, 520), "VWGet", B_TITLED_WINDOW, 0),
	fUrl(NULL),
	fDest(NULL),
	fStart(NULL),
	fLog(NULL),
	fPanel(NULL),
	fStop(false),
	fPid(-1)
{
	BView* background = new BView(Bounds(), "background", B_FOLLOW_ALL, 0);
	background->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	AddChild(background);

	fUrl = new BTextControl(BRect(8, 8, 640, 32), "url", "URL:", "", NULL);
	background->AddChild(fUrl);

	BPath home;
	if (find_directory(B_USER_DIRECTORY, &home) != B_OK)
		home.SetTo("/tmp");
	fDest = new BTextControl(BRect(8, 40, 520, 64), "dest", "Save in:",
		home.Path(), NULL);
	background->AddChild(fDest);

	BButton* browse = new BButton(BRect(530, 40, 640, 64), "browse", "Folder",
		new BMessage(kBrowse));
	background->AddChild(browse);

	fStart = new BButton(BRect(8, 74, 100, 100), "start", "Download",
		new BMessage(kStart));
	background->AddChild(fStart);
	fStart->MakeDefault(true);

	BButton* stop = new BButton(BRect(110, 74, 200, 100), "stop", "Stop",
		new BMessage(kStopMsg));
	background->AddChild(stop);

	BRect logFrame(8, 112, 640, 440);
	BRect textRect(logFrame);
	textRect.OffsetTo(0, 0);
	textRect.InsetBy(2, 2);
	fLog = new BTextView(textRect, "log", textRect, B_FOLLOW_ALL);
	fLog->MakeEditable(false);
	BScrollView* scroll = new BScrollView("log_scroll", fLog,
		B_FOLLOW_ALL, 0, false, true);
	scroll->MoveTo(logFrame.LeftTop());
	scroll->ResizeTo(logFrame.Width(), logFrame.Height());
	background->AddChild(scroll);

	BMessenger target(this);
	fPanel = new BFilePanel(B_OPEN_PANEL, &target, NULL, B_DIRECTORY_NODE,
		false);
}


VWGetWindow::~VWGetWindow()
{
	Stop();
	delete fPanel;
}


void
VWGetWindow::AppendLog(const char* text)
{
	if (text == NULL || text[0] == '\0')
		return;
	fLog->Insert(fLog->TextLength(), text, (int32)strlen(text));
}


void
VWGetWindow::ReadOutput(BMessenger messenger, int fd, pid_t pid)
{
	std::string pending;
	char buffer[512];
	while (!fStop.load()) {
		ssize_t count = read(fd, buffer, sizeof(buffer));
		if (count == 0)
			break;
		if (count < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		pending.append(buffer, buffer + count);
		size_t end;
		while ((end = pending.find('\n')) != std::string::npos) {
			std::string line = pending.substr(0, end + 1);
			pending.erase(0, end + 1);
			BMessage message(kLine);
			message.AddString("text", line.c_str());
			messenger.SendMessage(&message, (BHandler*)NULL, 20000);
		}
	}
	if (!pending.empty()) {
		pending.push_back('\n');
		BMessage message(kLine);
		message.AddString("text", pending.c_str());
		messenger.SendMessage(&message, (BHandler*)NULL, 20000);
	}
	close(fd);

	int status = 0;
	if (pid > 0) {
		while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
		}
	}
	BMessage done(kDone);
	done.AddInt32("status", status);
	messenger.SendMessage(&done, (BHandler*)NULL, 20000);
}


void
VWGetWindow::Stop()
{
	fStop.store(true);
	if (fPid > 0)
		kill(fPid, SIGTERM);
	if (fThread.joinable())
		fThread.join();
	fPid = -1;
}


void
VWGetWindow::Start()
{
	if (fThread.joinable())
		return;

	std::string url = fUrl->Text();
	std::string dest = fDest->Text();
	if (url.empty() || dest.empty()) {
		(new BAlert("VWGet", "Enter a URL and a folder.", "OK"))->Go();
		return;
	}

	std::vector<std::string> args;
	args.push_back("wget");
	args.push_back("-P");
	args.push_back(dest);
	args.push_back("--progress=dot:mega");
	args.push_back("--");
	args.push_back(url);

	BString shown("wget");
	for (size_t i = 1; i < args.size(); i++) {
		shown << " ";
		shown << args[i].c_str();
	}
	shown << "\n";
	AppendLog(shown.String());

	int fds[2];
	if (pipe(fds) != 0) {
		AppendLog("Could not start wget.\n");
		return;
	}

	std::vector<char*> argv;
	argv.reserve(args.size() + 1);
	for (size_t i = 0; i < args.size(); i++)
		argv.push_back(args[i].data());
	argv.push_back(NULL);

	pid_t pid = fork();
	if (pid < 0) {
		close(fds[0]);
		close(fds[1]);
		AppendLog("Could not start wget.\n");
		return;
	}
	if (pid == 0) {
		setpgid(0, 0);
		int input = open("/dev/null", O_RDONLY);
		if (input >= 0)
			dup2(input, STDIN_FILENO);
		dup2(fds[1], STDOUT_FILENO);
		dup2(fds[1], STDERR_FILENO);
		close(fds[0]);
		close(fds[1]);
		execvp(argv[0], argv.data());
		const char* failure = "cannot execute wget\n";
		write(STDERR_FILENO, failure, strlen(failure));
		_exit(127);
	}
	setpgid(pid, pid);
	close(fds[1]);
	fStop.store(false);
	fPid = pid;
	fStart->SetEnabled(false);
	BMessenger messenger(this);
	fThread = std::thread(&VWGetWindow::ReadOutput, this, messenger, fds[0],
		pid);
}


void
VWGetWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kBrowse:
			fPanel->Show();
			break;
		case B_REFS_RECEIVED:
		{
			entry_ref ref;
			if (message->FindRef("refs", &ref) == B_OK) {
				BEntry entry(&ref, true);
				BPath path;
				if (entry.GetPath(&path) == B_OK)
					fDest->SetText(path.Path());
			}
			break;
		}
		case kStart:
			Start();
			break;
		case kStopMsg:
			Stop();
			fStart->SetEnabled(true);
			AppendLog("Stopped.\n");
			break;
		case kLine:
			AppendLog(message->FindString("text"));
			break;
		case kDone:
			if (fThread.joinable())
				fThread.join();
			fPid = -1;
			fStart->SetEnabled(true);
			if (message->FindInt32("status") == 0)
				AppendLog("Finished.\n");
			else
				AppendLog("wget failed.\n");
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}


bool
VWGetWindow::QuitRequested()
{
	Stop();
	if (be_app->CountWindows() <= 1)
		be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}
