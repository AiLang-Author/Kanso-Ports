#ifndef MUSIC_PLAYER_H
#define MUSIC_PLAYER_H

#include <Looper.h>
#include <ObjectList.h>
#include <Path.h>
#include <Sound.h>
#include <SoundPlayer.h>
#include <String.h>

class MusicPlayer : public BLooper {
public:
	static MusicPlayer*	Instance();
	static void			Destroy();

	virtual void		MessageReceived(BMessage* message);

	void				Start();
	void				Stop();
	void				SetVolume(float volume);
	float				Volume() const { return fVolume; }

	void				LoadSettings();
	void				SaveSettings();

private:
						MusicPlayer();
	virtual				~MusicPlayer();

	void				PlayCurrentTrack();
	void				NextTrack();
	void				ShufflePlaylist();

	static MusicPlayer*	sInstance;

	BObjectList<BString, true> fTracks;
	int32				fCurrentTrack;
	BSound*				fCurrentSound;
	BSoundPlayer*		fPlayer;
	BSoundPlayer::play_id fPlayId;
	BPath				fMusicPath;
	float				fVolume;
	bool				fPlaying;
};

#endif // MUSIC_PLAYER_H
