#ifndef SAMPLE_PLAY_H
#define SAMPLE_PLAY_H

#include <SoundPlayer.h>

#include <cstring>

// Raw PCM clips on one BSoundPlayer. An id of -1 means there is no clip.
// The media kit's BSound memory reader never reports the end of a buffer,
// so a clip ends here when its read position reaches the byte length.

class SamplePlay {
public:
	static const int32 kNone = -1;

	explicit SamplePlay(const media_raw_audio_format& format)
		:
		fCount(0),
		fFormat(format),
		fPlayer(&format, "sample", &Fill, NULL, this)
	{
		memset(fClips, 0, sizeof(fClips));
		fPlayer.Start();
	}

	int32 Load(const void* data, size_t bytes)
	{
		if (data == NULL || bytes == 0 || fCount >= kMax)
			return kNone;

		Clip& clip = fClips[fCount];
		clip.data = (const uint8*)data;
		clip.size = bytes;
		clip.pos = 0;
		clip.gain = 1.0f;
		clip.playing = false;
		return fCount++;
	}

	status_t InitCheck(int32 id) const
	{
		if (id < 0 || id >= fCount || fClips[id].data == NULL)
			return B_ERROR;
		return B_OK;
	}

	void SetGain(int32 id, float gain)
	{
		if (id < 0 || id >= fCount)
			return;
		if (gain < 0.0f)
			gain = 0.0f;
		if (gain > 1.0f)
			gain = 1.0f;
		fClips[id].gain = gain;
	}

	void Start(int32 id)
	{
		if (id < 0 || id >= fCount)
			return;
		fClips[id].pos = 0;
		fClips[id].playing = true;
	}

	void Stop(int32 id)
	{
		if (id < 0 || id >= fCount)
			return;
		fClips[id].playing = false;
	}

	bool Playing(int32 id) const
	{
		if (id < 0 || id >= fCount)
			return false;
		return fClips[id].playing;
	}

private:
	struct Clip {
		const uint8*	data;
		size_t			size;
		size_t			pos;
		float			gain;
		bool			playing;
	};

	static void Fill(void* cookie, void* buffer, size_t size,
		const media_raw_audio_format& format)
	{
		static_cast<SamplePlay*>(cookie)->Mix(buffer, size, format);
	}

	void Mix(void* buffer, size_t size, const media_raw_audio_format& format)
	{
		const uint32 kind = format.format;
		if (kind == media_raw_audio_format::B_AUDIO_UCHAR)
			memset(buffer, 128, size);
		else
			memset(buffer, 0, size);

		for (int32 i = 0; i < fCount; i++) {
			Clip& clip = fClips[i];
			if (!clip.playing || clip.data == NULL)
				continue;
			if (clip.pos >= clip.size) {
				clip.playing = false;
				continue;
			}
			size_t need = size;
			if (clip.pos + need > clip.size)
				need = clip.size - clip.pos;
			Add(buffer, clip.data + clip.pos, need, clip.gain, kind);
			clip.pos += need;
			if (clip.pos >= clip.size)
				clip.playing = false;
		}
	}

	static void Add(void* dst, const uint8* src, size_t bytes, float gain,
		uint32 kind)
	{
		if (kind == media_raw_audio_format::B_AUDIO_SHORT) {
			int16* out = (int16*)dst;
			const int16* in = (const int16*)src;
			size_t count = bytes / sizeof(int16);
			for (size_t i = 0; i < count; i++) {
				int32 mixed = (int32)out[i] + (int32)(in[i] * gain);
				if (mixed > 32767)
					mixed = 32767;
				if (mixed < -32768)
					mixed = -32768;
				out[i] = (int16)mixed;
			}
		} else if (kind == media_raw_audio_format::B_AUDIO_UCHAR) {
			uint8* out = (uint8*)dst;
			for (size_t i = 0; i < bytes; i++) {
				int32 mixed = ((int32)out[i] - 128)
					+ (int32)(((int32)src[i] - 128) * gain) + 128;
				if (mixed > 255)
					mixed = 255;
				if (mixed < 0)
					mixed = 0;
				out[i] = (uint8)mixed;
			}
		} else
			memcpy(dst, src, bytes);
	}

	static const int32 kMax = 64;
	int32			fCount;
	media_raw_audio_format fFormat;
	Clip			fClips[kMax];
	BSoundPlayer	fPlayer;
};

#endif
