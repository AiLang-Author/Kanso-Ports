#ifndef CD_H
#define CD_H

#include <List.h>
#include <SupportDefs.h>

#define CDROM_1		0
#define CDROM_2		1
#define CDROM_3		2
#define CDROM_4		3

enum CDState
{
	NoCD,
	Stopped,
	Paused,
	Playing,
	Skipping
};


class D_CD
{
public:
			D_CD();
	virtual	~D_CD();

	void	Init(int whichCD);
	int		FindCDDevices(const char* directory);

	void	PlayOrPause();
	void	PlayContinue();
	void	Play();
	void	Pause();
	void	Stop();
	void	Eject();
	void	SkipOneForward();
	void	SkipOneBackward();
	void	StartSkippingBackward();
	void	StartSkippingForward();
	void	StopSkipping();
	void	SelectTrack(int32 trackNumber);
	void	UpdateState();

	int32	GetNumDevices();
	int32	GetNumTracks();
	int32	GetCurrentTrack();

	void	VolumeUp();
	void	VolumeDown();
	void	VolumeSet(float level);

private:
	void	Scan(int direction);
	void	SetChannels(uint8 value);
	uint8	ReadChannel();

	BList*		DeviceNames;
	int			devicefd;
	float		MaxVolume;
	float		MinVolume;
	CDState		CurrentState;
	int32		CurrentTrack;
	int32		NumTracks;
};


#endif
