// SeqGlobal.cpp (nanodot)
// e.moon apr98

#include <stdio.h>

#include "SeqGlobal.h"
#include "NanoDotApp.h"

// statics

/*static*/
const int16 SeqGlobal::s_nNumDefaultTracks = 4;

// c'tor

SeqGlobal::SeqGlobal() :
	m_nTempo(120000),
	m_nCurChannel(1),
	m_bMuted(false),
	m_pCurPortEntry(NULL),
	m_bStarting(false),
	m_fStartTime(0.0) {

	// do common initialization:
	init();

	// create default tracks:
	initDefaultTracks();
}

SeqGlobal::~SeqGlobal() {
	if(IsRunning())
		Stop();

	for(int nCount = 0; nCount < m_trackList.CountItems(); nCount++) {
		Track* pCur = (Track*)m_trackList.ItemAt(nCount);
		delete pCur;
	}

	if(m_producer != NULL) {
		if(m_pCurPortEntry != NULL && m_pCurPortEntry->m_consumer != NULL)
			m_producer->Disconnect(m_pCurPortEntry->m_consumer);
		m_producer->Unregister();
		m_producer->Release();
		m_producer = NULL;
	}

	delete_sem(m_lockTempo);
}

//----------------------------------------------------------------------//
// copy c'tor & operator=

SeqGlobal::SeqGlobal(SeqGlobal& clone) :
	m_nTempo(clone.m_nTempo),
	m_nCurChannel(clone.m_nCurChannel),
	m_bMuted(false),
	m_pCurPortEntry(NULL),
	m_bStarting(false), // NOTE: might be set to true in initClone()
	m_fStartTime(0.0) {

	// do common initialization:
	init();

	// do clone initialization:
	initClone(clone);
}


//----------------------------------------------------------------------//

// basic c'tor initialization:
void SeqGlobal::init() {

	m_fTrackOffset = 0.0;
	m_thread = -1;
	m_running = false;
	m_producer = new BMidiLocalProducer("NanoDot");
	if(m_producer->Register() != B_OK) {
		m_producer->Release();
		m_producer = NULL;
	}

	m_lockTempo = create_sem(1, "m_lockTempo");
	if(m_lockTempo < B_NO_ERROR) {
		NanoError("SeqGlobal (ctor): couldn't create m_lockTempo").displayAndQuit();
	}
}

// clone initialization
void SeqGlobal::initClone(SeqGlobal& clone) {

	m_fTrackOffset = clone.m_fTrackOffset;

	// copy & add clone's tracks:
	int nLast = clone.m_trackList.CountItems();
	for(int n = 0; n < nLast; n++) {
		Track* pCur = (Track*)clone.m_trackList.ItemAt(n);
		addTrack(new Track(*pCur));
	}

	// The new producer stays unconnected until setPort().
	m_pCurPortEntry = clone.m_pCurPortEntry;

	// register with clone for auto-start (only if clone is
	// currently playing)
	if(clone.IsRunning()) {
		m_bMuted = true;
		m_bStarting = true;
		clone.registerClone(this);
	}
}


// create a default set of tracks:
void SeqGlobal::initDefaultTracks() {
	for(int16 n = 0; n < s_nNumDefaultTracks; n++)
		addTrack(new Track());
}

// register a clone to be auto-started
// NOTE: fails loudly if not currently running

void SeqGlobal::registerClone(SeqGlobal* pClone) {
	// sanity check
	if(!IsRunning())
		NanoError("SeqGlobal::registerClone(): NOT RUNNING!").displayAndQuit();

	lockTempo();
	m_registeredCloneList.AddItem(pClone);
	unlockTempo();
}

//----------------------------------------------------------------------//

void SeqGlobal::addTrack(Track* pTrack) {

	lockTempo();
	m_trackList.AddItem(pTrack);
	unlockTempo();
}

// a rather straightforward method
void SeqGlobal::setTempo(int32 nTempo) {

	lockTempo();
	m_nTempo = nTempo;
	unlockTempo();
}

//----------------------------------------------------------------------//

void SeqGlobal::setPort(PortEntry* pPortEntry) {

	if(m_producer != NULL && m_pCurPortEntry != NULL && !m_bMuted
		&& m_pCurPortEntry->m_consumer != NULL)
		m_producer->Disconnect(m_pCurPortEntry->m_consumer);

	m_pCurPortEntry = pPortEntry;

	if(m_producer != NULL && m_pCurPortEntry != NULL && !m_bMuted
		&& m_pCurPortEntry->m_consumer != NULL)
		m_producer->Connect(m_pCurPortEntry->m_consumer);
}

void SeqGlobal::setChannel(int16 nChannel) {
	m_nCurChannel = nChannel;

	// walk tracks, setting channel for each:
	for(int nCount = 0; nCount < m_trackList.CountItems(); nCount++) {
		Track* pCur = (Track*)m_trackList.ItemAt(nCount);
		pCur->setChannel(nChannel);
	}
}

//----------------------------------------------------------------------//

void SeqGlobal::setMuted(bool bMuted) {
	if(m_bMuted == bMuted)
		return; // nothing to do

	if(m_producer != NULL && m_pCurPortEntry != NULL
		&& m_pCurPortEntry->m_consumer != NULL) {
		if(bMuted)
			m_producer->Disconnect(m_pCurPortEntry->m_consumer);
		else
			m_producer->Connect(m_pCurPortEntry->m_consumer);
	}

	m_bMuted = bMuted;
}


//----------------------------------------------------------------------//

// rewind(): resets all tracks' position pointers:
void SeqGlobal::rewind() {
	for(int nCount = 0; nCount < m_trackList.CountItems(); nCount++) {
		Track* pCur = (Track*)m_trackList.ItemAt(nCount);
		pCur->setPos(0);
	}
}

// setPos(): sets all tracks' position pointers:
void SeqGlobal::setPos(uint16 nPos) {
	for(int n = 0; n < m_trackList.CountItems(); n++) {
		((Track*)m_trackList.ItemAt(n))->setPos(nPos);
	}
}

status_t SeqGlobal::Start()  {

	if(m_running)
		return B_OK;

	if(m_fStartTime != 0.0)
		snooze_until((bigtime_t)m_fStartTime, B_SYSTEM_TIMEBASE);
	m_fStartTime = 0.0;

	m_nPos = 0;
	m_fThisTick = (double)system_time();
	m_fPeriod = tempoDelay();
	m_fNextTick = m_fThisTick + m_fPeriod;

	int nTracks = m_trackList.CountItems();
	for(int nCount = 0; nCount < nTracks; nCount++) {
		Track* pCur = (Track*)m_trackList.ItemAt(nCount);
		pCur->setSeqGlobal(this, nCount * m_fTrackOffset);
		status_t err = pCur->Start();
		if(err != B_OK) {
			for(int nStop = 0; nStop < nCount; nStop++)
				((Track*)m_trackList.ItemAt(nStop))->Stop();
			return err;
		}
	}

	m_bStarting = false;
	m_running = true;
	m_thread = spawn_thread(run_thread, "NanoDot", B_NORMAL_PRIORITY, this);
	if(m_thread < B_OK) {
		m_running = false;
		status_t err = m_thread;
		m_thread = -1;
		for(int nCount = 0; nCount < nTracks; nCount++)
			((Track*)m_trackList.ItemAt(nCount))->Stop();
		return err;
	}
	status_t err = resume_thread(m_thread);
	if(err != B_OK) {
		m_running = false;
		kill_thread(m_thread);
		status_t result = B_OK;
		wait_for_thread(m_thread, &result);
		m_thread = -1;
		for(int nCount = 0; nCount < nTracks; nCount++)
			((Track*)m_trackList.ItemAt(nCount))->Stop();
		return err;
	}
	return B_OK;
}

void SeqGlobal::Stop() {

	for(int nCount = 0; nCount < m_trackList.CountItems(); nCount++) {
		Track* pCur = (Track*)m_trackList.ItemAt(nCount);
		pCur->Stop();
	}

	m_running = false;
	if(m_thread >= 0) {
		status_t result = B_OK;
		wait_for_thread(m_thread, &result);
		m_thread = -1;
	}
}

int32 SeqGlobal::run_thread(void* arg) {
	((SeqGlobal*)arg)->Run();
	return 0;
}

void SeqGlobal::Run() {

	// keep track of sequence position, and fetch
	// the sequence length from the first track.

	// this is cheating a bit, since in theory tracks could
	// be of different lengths (maybe that means that theory
	// is wrong :P)

	if(m_trackList.CountItems() == 0) {
		// no tracks, no start:
		return;
	}

	uint16 nPos = ((Track*)m_trackList.ItemAt(0))->getPos();
	uint16 nLength = ((Track*)m_trackList.ItemAt(0))->getSeqLength();

	double fMargin = m_fPeriod / 2;

	while(KeepRunning()) {

		snooze_until((bigtime_t)(m_fNextTick - fMargin), B_SYSTEM_TIMEBASE);

		// figure next tick:

		if(acquire_sem(m_lockTempo) != B_NO_ERROR)
			break;

		if(++m_nPos >= nLength) {
			m_nPos = 0;
		}

		m_fThisTick = m_fNextTick;
		m_fPeriod = tempoDelay();
		m_fNextTick = m_fThisTick + m_fPeriod;
		fMargin = m_fPeriod / 2;

		// auto-start any queued clones:
		int nClones = m_registeredCloneList.CountItems();
		if(m_nPos == 0 && nClones > 0) {

			for(int n = 0; n < nClones; n++) {
				SeqGlobal* pCur = (SeqGlobal*)m_registeredCloneList.ItemAt(n);
				pCur->setStartTime(m_fThisTick);
				pCur->Start();
			}

			// empty the list:
			m_registeredCloneList.MakeEmpty();
		}

		if(release_sem(m_lockTempo) != B_NO_ERROR)
			break;
	}
}

void SeqGlobal::noteOn(uchar channel, uchar note, uchar velocity, bigtime_t when) {
	if(m_producer != NULL)
		m_producer->SprayNoteOn(channel, note, velocity, when);
}

void SeqGlobal::noteOff(uchar channel, uchar note, uchar velocity, bigtime_t when) {
	if(m_producer != NULL)
		m_producer->SprayNoteOff(channel, note, velocity, when);
}

//----------------------------------------------------------------------//


// returns a delay in microseconds for the current tempo
// (in thousandths of a BPM) and the given note division
// (defaults to 4, which is a 16th note)

double SeqGlobal::tempoDelay(int nDivision) {
	return (double)60000000 / (m_nTempo * nDivision);
}

// -- end SeqGlobal.cpp --
