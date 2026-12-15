/*
 * Deskbar launcher. This process is a Kanso application so Tracker and
 * BRoster can hand it mailto URLs and .eml files. The engine is the
 * Linux Mailhound binary. A second launch of that binary does not remote,
 * so a URL for an engine that is already running is delivered as
 * B_ARGV_RECEIVED to application/x-vnd.icedove. The widget drops the
 * first of those messages, so a one-argument primer is sent ahead of
 * the URL.
 *
 * A cold start is jailed. jaild accepts arguments as data only: a
 * mailto URL or a filesystem path, never an option. Thunderbird opens
 * a compose window for a positional mailto URL, and a message window
 * for a path that ends in .eml. -compose is not passed.
 */

#include <app/Application.h>
#include <app/Messenger.h>
#include <app/Roster.h>
#include <image.h>
#include <OS.h>
#include <storage/Entry.h>
#include <storage/Node.h>
#include <storage/Path.h>
#include <support/String.h>
#include <support/StringList.h>
#include <fs_attr.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <vector>

static const char* const kSignature = "application/x-vnd.kanso-mailhound";
static const char* const kEngineSignature = "application/x-vnd.icedove";
static const char* const kEngine = "/usr/lib/mailhound/mailhound";

class Launcher : public BApplication {
public:
	Launcher()
		: BApplication(kSignature),
		  fReady(false)
	{
	}

	void ArgvReceived(int32 argc, char** argv) override
	{
		TakeArgv(argc, argv);
		if (fReady)
			OpenCollected();
	}

	void RefsReceived(BMessage* message) override
	{
		entry_ref ref;
		for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++)
			AddRef(ref);
		BString url;
		for (int32 i = 0; message->FindString("url", i, &url) == B_OK; i++)
			AddItem(url.String());
		if (fReady)
			OpenCollected();
	}

	void ReadyToRun() override
	{
		fReady = true;
		OpenCollected();
		Quit();
	}

private:
	void AddItem(const char* item)
	{
		if (item != NULL && item[0] != '\0')
			fItems.Add(BString(item));
	}

	void TakeArgv(int32 argc, char** argv)
	{
		for (int32 i = 1; i < argc; i++) {
			const char* arg = argv[i];
			if (arg == NULL || arg[0] == '\0')
				continue;
			if (strcmp(arg, "be:url") == 0 && i + 1 < argc) {
				AddItem(argv[++i]);
				continue;
			}
			BEntry entry(arg, true);
			if (entry.Exists()) {
				entry_ref ref;
				if (entry.GetRef(&ref) == B_OK)
					AddRef(ref);
				continue;
			}
			// An option cannot cross the jail. A mailto URL and a
			// document path do not start with '-'.
			if (arg[0] == '-') {
				fprintf(stderr, "Mailhound: option %s not passed to the jail\n",
					arg);
				continue;
			}
			AddItem(arg);
		}
	}

	void AddRef(const entry_ref& ref)
	{
		BNode node(&ref);
		if (node.InitCheck() == B_OK) {
			char url[2048];
			ssize_t n = node.ReadAttr("META:url", B_STRING_TYPE, 0, url,
				sizeof(url) - 1);
			if (n > 0) {
				url[n] = '\0';
				AddItem(url);
				return;
			}
		}
		BPath path(&ref);
		if (path.InitCheck() != B_OK)
			return;
		AddItem(path.Path());
	}

	bool EngineRunning() const
	{
		return be_roster->IsRunning(kEngineSignature);
	}

	bool SendArgv(const std::vector<const char*>& argv) const
	{
		BMessenger messenger(kEngineSignature);
		if (!messenger.IsValid())
			return false;
		BMessage message(B_ARGV_RECEIVED);
		message.AddInt32("argc", (int32)argv.size());
		for (const char* arg : argv)
			message.AddString("argv", arg);
		char cwd[B_PATH_NAME_LENGTH];
		if (getcwd(cwd, sizeof(cwd)) != NULL)
			message.AddString("cwd", cwd);
		return messenger.SendMessage(&message) == B_OK;
	}

	void SendToEngine() const
	{
		// The engine ignores its first B_ARGV_RECEIVED. A primer of
		// argc 1 takes that skip, and is ignored when the skip has
		// already happened.
		SendArgv({"mailhound"});
		for (int32 i = 0; i < fItems.CountStrings(); i++) {
			BString item = fItems.StringAt(i);
			fprintf(stderr, "Mailhound: open %s\n", item.String());
			SendArgv({"mailhound", item.String()});
		}
	}

	void StartEngine()
	{
		if (!BEntry(kEngine).Exists()) {
			fprintf(stderr, "Mailhound: %s is not installed\n", kEngine);
			return;
		}
		std::vector<BString> items;
		items.reserve(fItems.CountStrings());
		for (int32 i = 0; i < fItems.CountStrings(); i++)
			items.push_back(fItems.StringAt(i));

		std::vector<const char*> args;
		args.push_back(kEngine);
		for (const BString& item : items) {
			args.push_back(item.String());
			fprintf(stderr, "Mailhound: start %s\n", item.String());
		}
		args.push_back(NULL);
		thread_id thread = load_image((int32)args.size() - 1, args.data(),
			const_cast<const char**>(environ));
		if (thread >= B_OK)
			resume_thread(thread);
		else {
			fprintf(stderr, "Mailhound: could not start %s (error %d)\n",
				kEngine, static_cast<int>(thread));
		}
	}

	void OpenCollected()
	{
		if (fItems.CountStrings() == 0) {
			if (EngineRunning()) {
				BMessenger messenger(kEngineSignature);
				if (messenger.IsValid())
					messenger.SendMessage(B_SILENT_RELAUNCH);
				return;
			}
			StartEngine();
			return;
		}
		if (EngineRunning()) {
			SendToEngine();
			return;
		}
		StartEngine();
	}

	BStringList fItems;
	bool fReady;
};

int main()
{
	Launcher app;
	app.Run();
	return 0;
}
