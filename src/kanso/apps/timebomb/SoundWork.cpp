#include "SoundWork.h"

#include <cstring>

#include <Entry.h>
#include <Sound.h>
#include <SoundPlayer.h>

int32
playsound(void* data)
{
	char* path = (char*)data;
	int length = strlen(path);
	if (length < 1)
		return false;

	float volume = (float)(unsigned char)path[length - 1] / 10.0f;
	path[length - 1] = '\0';

	BEntry entry(path, true);
	if (entry.InitCheck() != B_OK)
		return false;

	entry_ref ref;
	if (entry.GetRef(&ref) != B_OK)
		return false;

	BSound* sound = new BSound(&ref, false);
	if (sound->InitCheck() != B_OK) {
		sound->ReleaseRef();
		return false;
	}

	media_raw_audio_format format = sound->Format();
	BSoundPlayer player(&format, ref.name);
	if (player.InitCheck() != B_OK) {
		sound->ReleaseRef();
		return false;
	}

	player.Start();
	BSoundPlayer::play_id id = player.StartPlaying(sound, 0, volume);
	sound->ReleaseRef();
	if (id >= 0)
		player.WaitForSound(id);
	player.Stop();
	return true;
}
