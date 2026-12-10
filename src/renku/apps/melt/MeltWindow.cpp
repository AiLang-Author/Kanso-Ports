#include "MeltWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <Entry.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <ListView.h>
#include <Messenger.h>
#include <Path.h>
#include <String.h>
#include <ScrollView.h>
#include <StorageDefs.h>
#include <StringItem.h>
#include <TextControl.h>
#include <TextView.h>

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>

namespace {

std::string
BaseName(const std::string& path)
{
	std::string name = path;
	while (!name.empty() && name.back() == '/')
		name.pop_back();
	size_t slash = name.find_last_of('/');
	if (slash == std::string::npos)
		return name;
	return name.substr(slash + 1);
}

}


MeltWindow::MeltWindow()
	:
	BWindow(BRect(70, 50, 760, 560), "Melt", B_TITLED_WINDOW, 0),
	fVolume(NULL),
	fOutput(NULL),
	fList(NULL),
	fStart(NULL),
	fLog(NULL),
	fPanel(NULL),
	fStop(false),
	fPid(-1)
{
	BView* background = new BView(Bounds(), "background", B_FOLLOW_ALL, 0);
	background->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	AddChild(background);

	fVolume = new BTextControl(BRect(8, 8, 670, 32), "volume", "Name:",
		"Kanso", NULL);
	background->AddChild(fVolume);

	BPath home;
	BString iso("/tmp/image.iso");
	if (find_directory(B_USER_DIRECTORY, &home) == B_OK) {
		iso.SetTo(home.Path());
		iso << "/image.iso";
	}
	fOutput = new BTextControl(BRect(8, 40, 670, 64), "output",
		"ISO or device:", iso.String(), NULL);
	background->AddChild(fOutput);

	BRect listFrame(0, 0, 640, 150);
	fList = new BListView(listFrame, "files", B_MULTIPLE_SELECTION_LIST,
		B_FOLLOW_ALL);
	BScrollView* files = new BScrollView("files_scroll", fList,
		B_FOLLOW_LEFT_RIGHT | B_FOLLOW_TOP, 0, false, true);
	files->MoveTo(8, 76);
	files->ResizeTo(662, 160);
	background->AddChild(files);

	BButton* add = new BButton(BRect(8, 246, 90, 272), "add", "Add",
		new BMessage(kAdd));
	background->AddChild(add);
	BButton* remove = new BButton(BRect(100, 246, 190, 272), "remove",
		"Remove", new BMessage(kRemove));
	background->AddChild(remove);
	fStart = new BButton(BRect(200, 246, 290, 272), "write", "Write",
		new BMessage(kStart));
	background->AddChild(fStart);
	fStart->MakeDefault(true);
	BButton* stop = new BButton(BRect(300, 246, 390, 272), "stop", "Stop",
		new BMessage(kStopMsg));
	background->AddChild(stop);

	BRect logFrame(8, 284, 670, 490);
	BRect textRect(0, 0, logFrame.Width() - 4, logFrame.Height() - 4);
	fLog = new BTextView(textRect, "log", textRect, B_FOLLOW_ALL);
	fLog->MakeEditable(false);
	BScrollView* scroll = new BScrollView("log_scroll", fLog, B_FOLLOW_ALL,
		0, false, true);
	scroll->MoveTo(logFrame.LeftTop());
	scroll->ResizeTo(logFrame.Width(), logFrame.Height());
	background->AddChild(scroll);

	BMessenger target(this);
	fPanel = new BFilePanel(B_OPEN_PANEL, &target, NULL,
		B_FILE_NODE | B_DIRECTORY_NODE, true);
}


MeltWindow::~MeltWindow()
{
	Stop();
	delete fPanel;
	if (fList != NULL) {
		while (fList->CountItems() > 0)
			delete fList->RemoveItem((int32)0);
	}
}


void
MeltWindow::AppendLog(const char* text)
{
	if (text == NULL || text[0] == '\0')
		return;
	fLog->Insert(fLog->TextLength(), text, (int32)strlen(text));
}


void
MeltWindow::ReadOutput(BMessenger messenger, int fd, pid_t pid)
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
MeltWindow::Stop()
{
	fStop.store(true);
	if (fPid > 0)
		kill(fPid, SIGTERM);
	if (fThread.joinable())
		fThread.join();
	fPid = -1;
}


void
MeltWindow::Start()
{
	if (fThread.joinable())
		return;
	if (fList->CountItems() < 1 || fOutput->Text()[0] == '\0') {
		(new BAlert("Melt", "Add files and choose an ISO path or a device.",
			"OK"))->Go();
		return;
	}

	std::string volume = fVolume->Text();
	if (volume.empty())
		volume = "Kanso";
	std::string output = fOutput->Text();
	bool device = output.compare(0, 5, "/dev/") == 0;

	std::vector<std::string> args;
	args.push_back("xorriso");
	if (device) {
		args.push_back("-outdev");
		args.push_back(output);
		args.push_back("-blank");
		args.push_back("as_needed");
		args.push_back("-volid");
		args.push_back(volume);
		for (int32 i = 0; i < fList->CountItems(); i++) {
			BStringItem* item = static_cast<BStringItem*>(fList->ItemAt(i));
			std::string path = item->Text();
			args.push_back("-map");
			args.push_back(path);
			args.push_back(std::string("/") + BaseName(path));
		}
		args.push_back("-commit");
	} else {
		args.push_back("-as");
		args.push_back("mkisofs");
		args.push_back("-V");
		args.push_back(volume);
		args.push_back("-o");
		args.push_back(output);
		for (int32 i = 0; i < fList->CountItems(); i++) {
			BStringItem* item = static_cast<BStringItem*>(fList->ItemAt(i));
			args.push_back(item->Text());
		}
	}

	BString shown;
	for (size_t i = 0; i < args.size(); i++) {
		if (i > 0)
			shown << " ";
		shown << args[i].c_str();
	}
	shown << "\n";
	AppendLog(shown.String());

	int fds[2];
	if (pipe(fds) != 0) {
		AppendLog("Could not start xorriso.\n");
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
		AppendLog("Could not start xorriso.\n");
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
		const char* failure = "cannot execute xorriso\n";
		write(STDERR_FILENO, failure, strlen(failure));
		_exit(127);
	}
	setpgid(pid, pid);
	close(fds[1]);
	fStop.store(false);
	fPid = pid;
	fStart->SetEnabled(false);
	BMessenger messenger(this);
	fThread = std::thread(&MeltWindow::ReadOutput, this, messenger, fds[0],
		pid);
}


void
MeltWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kAdd:
			fPanel->Show();
			break;
		case B_REFS_RECEIVED:
		{
			entry_ref ref;
			for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++) {
				BEntry entry(&ref, true);
				BPath path;
				if (entry.GetPath(&path) == B_OK)
					fList->AddItem(new BStringItem(path.Path()));
			}
			break;
		}
		case kRemove:
			while (fList->CurrentSelection(0) >= 0)
				delete fList->RemoveItem(fList->CurrentSelection(0));
			break;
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
				AppendLog("xorriso failed.\n");
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}


bool
MeltWindow::QuitRequested()
{
	Stop();
	if (be_app->CountWindows() <= 1)
		be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}
