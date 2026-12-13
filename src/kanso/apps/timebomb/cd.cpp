#include "cd.h"

#include <cstdio>
#include <cstring>
#include <climits>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/cdrom.h>

D_CD::D_CD()
	:
	DeviceNames(new BList(4)),
	devicefd(-1),
	MaxVolume(255),
	MinVolume(0),
	CurrentState(NoCD),
	CurrentTrack(1),
	NumTracks(0)
{
	FindCDDevices("/dev");
	Init(CDROM_1);
}


void
D_CD::Init(int whichCD)
{
	Stop();

	if (whichCD < CDROM_1 || whichCD > CDROM_4)
		whichCD = CDROM_1;

	if (devicefd >= 0) {
		close(devicefd);
		devicefd = -1;
	}

	if (whichCD >= DeviceNames->CountItems())
		return;

	devicefd = open((char*)DeviceNames->ItemAt(whichCD),
		O_RDONLY | O_NONBLOCK);
}


D_CD::~D_CD()
{
	int32 countItems = DeviceNames->CountItems();
	for (int i = 0; i < countItems; ++i)
		delete[] (char*)DeviceNames->RemoveItem((int32)0);
	delete DeviceNames;

	if (devicefd >= 0)
		close(devicefd);
}


void
D_CD::PlayOrPause()
{
	UpdateState();
	switch (CurrentState) {
		case NoCD:
			Play();
			return;
		case Stopped:
			Play();
			break;
		case Paused:
			PlayContinue();
			break;
		case Playing:
			Pause();
			break;
		default:
			break;
	}
}


void
D_CD::Pause()
{
	if (devicefd < 0)
		return;
	ioctl(devicefd, CDROMPAUSE);
}


void
D_CD::Play()
{
	UpdateState();
	if (CurrentState == NoCD) {
		if (devicefd >= 0)
			ioctl(devicefd, CDROMCLOSETRAY);
		return;
	}

	struct cdrom_ti track;
	track.cdti_trk0 = 1;
	track.cdti_ind0 = 1;
	track.cdti_trk1 = 99;
	track.cdti_ind1 = 1;
	ioctl(devicefd, CDROMPLAYTRKIND, &track);
}


void
D_CD::PlayContinue()
{
	UpdateState();
	if (devicefd < 0)
		return;
	ioctl(devicefd, CDROMRESUME);
}


void
D_CD::Stop()
{
	if (devicefd < 0)
		return;
	ioctl(devicefd, CDROMSTOP);
}


void
D_CD::Eject()
{
	if (devicefd < 0)
		return;
	ioctl(devicefd, CDROMEJECT);
}


void
D_CD::SkipOneForward()
{
	UpdateState();
	if (CurrentState == NoCD)
		return;

	bool wasPaused = CurrentState == Paused || CurrentState == Stopped;
	if (CurrentTrack < NumTracks)
		SelectTrack(CurrentTrack + 1);
	if (wasPaused)
		Pause();
}


void
D_CD::SkipOneBackward()
{
	UpdateState();
	if (CurrentState == NoCD)
		return;

	bool wasPaused = CurrentState == Paused || CurrentState == Stopped;
	if (CurrentTrack > 1)
		SelectTrack(CurrentTrack - 1);
	if (wasPaused)
		Pause();
}


void
D_CD::StartSkippingBackward()
{
	UpdateState();
	if (CurrentState == NoCD)
		return;
	Scan(-1);
}


void
D_CD::StartSkippingForward()
{
	UpdateState();
	if (CurrentState == NoCD)
		return;
	Scan(1);
}


void
D_CD::StopSkipping()
{
	UpdateState();
	if (CurrentState == NoCD)
		return;
	Scan(0);
	if (devicefd >= 0)
		ioctl(devicefd, CDROMRESUME);
}


void
D_CD::SelectTrack(int32 trackNumber)
{
	UpdateState();
	if (CurrentState == NoCD || devicefd < 0)
		return;

	struct cdrom_ti track;
	track.cdti_trk0 = trackNumber;
	track.cdti_ind0 = 1;
	track.cdti_trk1 = 99;
	track.cdti_ind1 = 1;
	ioctl(devicefd, CDROMPLAYTRKIND, &track);
}


int
D_CD::FindCDDevices(const char* directory)
{
	(void)directory;

	for (int n = 0; n < 16 && DeviceNames->CountItems() < 4; n++) {
		char name[32];
		snprintf(name, sizeof(name), "/dev/sr%d", n);
		if (access(name, F_OK) != 0)
			continue;
		char* copy = new char[strlen(name) + 1];
		strcpy(copy, name);
		DeviceNames->AddItem(copy);
	}
	return DeviceNames->CountItems() > 0 ? B_OK : B_ERROR;
}


static bool
AudioStopped(const struct cdrom_subchnl& sub)
{
	uint8 status = sub.cdsc_audiostatus;
	return status == CDROM_AUDIO_INVALID || status >= CDROM_AUDIO_COMPLETED
		|| (status == CDROM_AUDIO_PAUSED && sub.cdsc_trk == 0);
}


void
D_CD::UpdateState()
{
	NumTracks = GetNumTracks();

	if (devicefd < 0
		|| ioctl(devicefd, CDROM_DRIVE_STATUS, CDSL_CURRENT) != CDS_DISC_OK) {
		CurrentState = NoCD;
		CurrentTrack = 0;
		return;
	}

	struct cdrom_subchnl pos;
	memset(&pos, 0, sizeof(pos));
	pos.cdsc_format = CDROM_MSF;
	if (ioctl(devicefd, CDROMSUBCHNL, &pos) != 0) {
		CurrentState = NoCD;
		CurrentTrack = 0;
		return;
	}

	if (AudioStopped(pos))
		CurrentState = Stopped;
	else if (pos.cdsc_audiostatus == CDROM_AUDIO_PLAY)
		CurrentState = Playing;
	else
		CurrentState = Paused;

	CurrentTrack = AudioStopped(pos) ? 0 : pos.cdsc_trk;
}


int32
D_CD::GetNumTracks()
{
	if (devicefd < 0)
		return 0;

	struct cdrom_tochdr header;
	if (ioctl(devicefd, CDROMREADTOCHDR, &header) != 0)
		return 0;

	return header.cdth_trk1;
}


void
D_CD::SetChannels(uint8 value)
{
	if (devicefd < 0)
		return;
	struct cdrom_volctrl vol;
	vol.channel0 = value;
	vol.channel1 = value;
	vol.channel2 = value;
	vol.channel3 = value;
	ioctl(devicefd, CDROMVOLCTRL, &vol);
}


uint8
D_CD::ReadChannel()
{
	if (devicefd < 0)
		return 0;
	struct cdrom_volctrl vol;
	memset(&vol, 0, sizeof(vol));
	if (ioctl(devicefd, CDROMVOLREAD, &vol) != 0)
		return 0;
	return vol.channel0;
}


void
D_CD::VolumeUp()
{
	uint8 value = ReadChannel();
	if (value < (uint8)MaxVolume)
		value++;
	SetChannels(value);
}


void
D_CD::VolumeDown()
{
	uint8 value = ReadChannel();
	if (value > (uint8)MinVolume)
		value--;
	SetChannels(value);
}


void
D_CD::VolumeSet(float level)
{
	if (level > MaxVolume)
		level = MaxVolume;
	if (level < MinVolume)
		level = MinVolume;
	SetChannels((uint8)level);
}


int32
D_CD::GetNumDevices()
{
	return DeviceNames->CountItems();
}


int32
D_CD::GetCurrentTrack()
{
	UpdateState();
	return CurrentTrack;
}


void
D_CD::Scan(int direction)
{
	if (devicefd < 0)
		return;

	struct cdrom_subchnl sub;
	memset(&sub, 0, sizeof(sub));
	sub.cdsc_format = CDROM_MSF;
	if (ioctl(devicefd, CDROMSUBCHNL, &sub) != 0)
		return;

	if (direction == 0) {
		struct cdrom_msf msf;
		msf.cdmsf_min0 = sub.cdsc_absaddr.msf.minute;
		msf.cdmsf_sec0 = sub.cdsc_absaddr.msf.second;
		msf.cdmsf_frame0 = sub.cdsc_absaddr.msf.frame;
		msf.cdmsf_min1 = 99;
		msf.cdmsf_sec1 = 59;
		msf.cdmsf_frame1 = 24;
		ioctl(devicefd, CDROMPLAYMSF, &msf);
		return;
	}

	struct cdrom_generic_command command;
	memset(&command, 0, sizeof(command));
	command.cmd[0] = GPCMD_SCAN;
	command.cmd[1] = direction < 0 ? 0x10 : 0x00;
	command.cmd[3] = sub.cdsc_absaddr.msf.minute;
	command.cmd[4] = sub.cdsc_absaddr.msf.second;
	command.cmd[5] = sub.cdsc_absaddr.msf.frame;
	command.cmd[9] = 0x40;
	command.data_direction = CGC_DATA_NONE;
	command.timeout = 500;
	ioctl(devicefd, CDROM_SEND_PACKET, &command);
}
