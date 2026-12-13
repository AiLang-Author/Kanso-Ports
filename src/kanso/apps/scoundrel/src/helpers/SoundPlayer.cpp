#include "SoundPlayer.h"
#include "ResourceLoader.h"

#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>
#include <Entry.h>
#include <stdlib.h>

SoundPlayer* SoundPlayer::sInstance = NULL;


SoundPlayer*
SoundPlayer::Instance()
{
	if (sInstance == NULL)
		sInstance = new SoundPlayer();
	return sInstance;
}


void
SoundPlayer::Destroy()
{
	delete sInstance;
	sInstance = NULL;
}


SoundPlayer::SoundPlayer()
	:
	fCache(20), // owns items
	fPlayer(NULL),
	fVolume(1.0)
{
	BPath dataPath = ResourceLoader::Instance()->GetDataPath();
	fSoundPath = dataPath;
	fSoundPath.Append("sounds/sfx");

	LoadSettings();
}


SoundPlayer::~SoundPlayer()
{
	for (int i = 0; i < fCache.CountItems(); i++) {
		SoundCacheEntry* entry = fCache.ItemAt(i);
		if (entry != NULL && entry->sound != NULL) {
			if (fPlayer != NULL)
				fPlayer->StopPlaying(entry->playId);
			entry->sound->ReleaseRef();
		}
	}
	delete fPlayer;
}


void
SoundPlayer::PlaySound(const char* soundName)
{
	if (fVolume <= 0.0)
		return;

	BSound* sound = FindCached(soundName);
	if (sound == NULL) {
		sound = LoadSound(soundName);
		if (sound == NULL)
			return;
	}

	SoundCacheEntry* entry = NULL;
	for (int i = 0; i < fCache.CountItems(); i++) {
		SoundCacheEntry* item = fCache.ItemAt(i);
		if (item != NULL && item->sound == sound) {
			entry = item;
			break;
		}
	}
	if (entry == NULL || fPlayer == NULL)
		return;

	if (entry->playId >= 0)
		fPlayer->StopPlaying(entry->playId);
	entry->playId = fPlayer->StartPlaying(sound, 0, fVolume);
}


void
SoundPlayer::PlayRandomSword()
{
	const char* sounds[] = {SFX_SWORD1, SFX_SWORD2, SFX_SWORD3, SFX_SWORD4};
	int index = rand() % 4;
	PlaySound(sounds[index]);
}


void
SoundPlayer::PlayRandomPunch()
{
	const char* sounds[] = {SFX_PUNCH1, SFX_PUNCH2, SFX_PUNCH3, SFX_PUNCH4, SFX_PUNCH5};
	int index = rand() % 5;
	PlaySound(sounds[index]);
}


void
SoundPlayer::PlayRandomEquip()
{
	const char* sounds[] = {SFX_EQUIP, SFX_EQUIP2};
	int index = rand() % 2;
	PlaySound(sounds[index]);
}


void
SoundPlayer::SetVolume(float volume)
{
	if (volume < 0.0)
		volume = 0.0;
	if (volume > 1.0)
		volume = 1.0;

	fVolume = volume;
	SaveSettings();
}


void
SoundPlayer::LoadSettings()
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK)
		return;

	path.Append("Scoundrel");
	path.Append("settings");

	BFile file(path.Path(), B_READ_ONLY);
	if (file.InitCheck() != B_OK)
		return;

	BMessage archive;
	if (archive.Unflatten(&file) != B_OK)
		return;

	float volume;
	if (archive.FindFloat("sfxVolume", &volume) == B_OK)
		fVolume = volume;
}


void
SoundPlayer::SaveSettings()
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK)
		return;

	path.Append("Scoundrel");

	// Create directory if it doesn't exist
	BDirectory dir;
	dir.CreateDirectory(path.Path(), NULL);

	path.Append("settings");

	// Read existing settings first to preserve other values
	BMessage archive;
	BFile readFile(path.Path(), B_READ_ONLY);
	if (readFile.InitCheck() == B_OK) {
		archive.Unflatten(&readFile);
	}
	readFile.Unset();

	// Update SFX volume setting
	archive.RemoveName("sfxVolume");
	archive.AddFloat("sfxVolume", fVolume);

	// Write back
	BFile writeFile(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (writeFile.InitCheck() == B_OK) {
		archive.Flatten(&writeFile);
	}
}


BSound*
SoundPlayer::LoadSound(const char* name)
{
	// Try .mp3 first, then .m4a, then .wav
	const char* extensions[] = {".mp3", ".m4a", ".wav"};

	for (int i = 0; i < 3; i++) {
		BPath path(fSoundPath);
		BString filename;
		filename.SetToFormat("%s%s", name, extensions[i]);
		path.Append(filename.String());

		entry_ref ref;
		if (get_ref_for_path(path.Path(), &ref) != B_OK)
			continue;

		BSound* sound = new BSound(&ref, false);
		if (sound->InitCheck() == B_OK) {
			if (fPlayer == NULL) {
				media_raw_audio_format format = sound->Format();
				fPlayer = new BSoundPlayer(&format, "Scoundrel");
				fPlayer->Start();
			}
			SoundCacheEntry* entry = new SoundCacheEntry();
			entry->name = name;
			entry->sound = sound;
			entry->playId = -1;
			fCache.AddItem(entry);
			return sound;
		}
		sound->ReleaseRef();
	}

	return NULL;
}


BSound*
SoundPlayer::FindCached(const char* name)
{
	for (int i = 0; i < fCache.CountItems(); i++) {
		SoundCacheEntry* entry = fCache.ItemAt(i);
		if (entry != NULL && entry->name == name)
			return entry->sound;
	}
	return NULL;
}
