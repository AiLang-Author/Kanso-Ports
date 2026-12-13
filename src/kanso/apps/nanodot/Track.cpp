// Track.cpp (nanodot)
// e.moon apr98

#include <stdio.h>
#include <string.h>

#include "Track.h"
#include "SeqGlobal.h"

/* static */
const uint16 Track::s_nDefaultSeqLength = 16;

// c'tor, d'tor:

Track::Track() :
	m_nChannel(1),
	m_nPitch(36), // C 1
	m_nSeqLength(s_nDefaultSeqLength),
	m_nSeqPos(0),
	m_thread(-1),
	m_running(false),
	m_pSeqGlobal(NULL),
	m_fOffset(0.0),
	m_pMsgr(NULL) {

	init();

	// clear the pattern:
	for(uint16 nCount = 0; nCount < m_nSeqLength; nCount++)
		m_pbSeq[nCount] = false;
}

// copy c'tor
Track::Track(const Track& clone) :
	m_nChannel(clone.m_nChannel),
	m_nPitch(clone.m_nPitch),
	m_nSeqLength(clone.m_nSeqLength),
	m_nSeqPos(clone.m_nSeqPos),
	m_thread(-1),
	m_running(false),
	m_pSeqGlobal(NULL),
	m_fOffset(0.0),
	m_pMsgr(NULL) {

	init();

	// copy pattern:
	memcpy(m_pbSeq, clone.m_pbSeq, m_nSeqLength*sizeof(bool));
}

// copy operator
Track& Track::operator=(const Track& clone) {

	m_nSeqLength = clone.m_nSeqLength;
	m_nSeqPos = clone.m_nSeqPos;
	m_nChannel = clone.m_nChannel;
	m_nPitch = clone.m_nPitch;
	m_pMsgr = NULL;

	// copy pattern:
	memcpy(m_pbSeq, clone.m_pbSeq, m_nSeqLength*sizeof(bool));

	return *this;
}

Track::~Track() {
	if(m_running)
		Stop();

	// delete pattern:
	delete [] m_pbSeq;

	// delete semaphore
	delete_sem(m_lockParams);

	// clean up messenger
	if(m_pMsgr)
		delete m_pMsgr;
}

// c'tor helper
void Track::init() {

	// alloc sequence:
	m_pbSeq = new bool[m_nSeqLength];

	// create semaphore:
	m_lockParams = create_sem(1, "m_lockParams");
	if(m_lockParams < B_NO_ERROR) {
		(new BAlert("LOCK ERROR", "Couldn't create m_lockParams",
			"Ouch", NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT))->Go();
		return;
	}
}

//----------------------------------------------------------------------//

status_t Track::Start() {
	if(m_running)
		return B_OK;

	m_running = true;
	m_thread = spawn_thread(run_thread, "NanoDot track", B_NORMAL_PRIORITY, this);
	if(m_thread < B_OK) {
		m_running = false;
		status_t err = m_thread;
		m_thread = -1;
		return err;
	}
	status_t err = resume_thread(m_thread);
	if(err != B_OK) {
		m_running = false;
		kill_thread(m_thread);
		status_t result = B_OK;
		wait_for_thread(m_thread, &result);
		m_thread = -1;
		return err;
	}
	return B_OK;
}

void Track::Stop() {
	m_running = false;
	if(m_thread >= 0) {
		status_t result = B_OK;
		wait_for_thread(m_thread, &result);
		m_thread = -1;
	}
}

int32 Track::run_thread(void* arg) {
	((Track*)arg)->Run();
	return 0;
}

void Track::Run() {
	double fPeriod, fThis, fNext;

	while(KeepRunning()) {

		// sync:
		while(KeepRunning() && m_nSeqPos > m_pSeqGlobal->fetch(fThis, fNext, fPeriod))
			snooze(500);

		if(m_pMsgr) {
			BMessage msg(TRACK_SEQ_STEP);
			msg.AddInt16("pos", m_nSeqPos);
			m_pMsgr->SendMessage(&msg);
		}

		double fOff = fThis + (fPeriod/2);

		// tick:
		tickOn((bigtime_t)(fThis + m_fOffset));
		tickOff((bigtime_t)(fOff + m_fOffset));

		snooze_until((bigtime_t)fNext, B_SYSTEM_TIMEBASE);
	}
}

void Track::tickOn(bigtime_t when) {
	snooze_until(when, B_SYSTEM_TIMEBASE);
	if(m_pbSeq[m_nSeqPos] && m_pSeqGlobal != NULL)
		m_pSeqGlobal->noteOn(m_nChannel, m_nPitch, 127, when);
}

void Track::tickOff(bigtime_t when) {
	snooze_until(when, B_SYSTEM_TIMEBASE);
	if(m_pbSeq[m_nSeqPos] && m_pSeqGlobal != NULL)
		m_pSeqGlobal->noteOff(m_nChannel, m_nPitch, 0, when);

	// increment position in sequence:
	if(++m_nSeqPos > m_nSeqLength-1)
		m_nSeqPos = 0;
}


void Track::setData(uint16 nPos, bool bValue) {

	lockParams();

	assert(nPos < 16);
	m_pbSeq[nPos] = bValue;

	unlockParams();
}

// -- end Track.cpp --
