#pragma once
// we include stdio.h only to use the sprintf() function
// we define _CRT_SECURE_NO_WARNINGS for the warnings of the sprintf() function
//#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>

#include "vdjPlugin8.h"
#include "NetworkClient.h"

#include <atomic>
#include <thread>
#include <chrono>
#include <string>


struct DeckState {
	int         deck = 0;
	bool        isAudible = false;  // is_audible: audible at all (even if volume > 0)
	bool        isPlaying = false;  // play: true if the deck is currently playing
	double      volume = 0.0;    // get_volume: deck fader volume 0.0�1.0
	int         elapsedMs = 0;      // get_time elapsed absolute: elapsed time in ms
	double      bpm = 0.0;    // get_bpm: current deck BPM
	std::string filename;             // get_filename: song filename (no path)
	double      pitch = 100.0;  // get_pitch_value: pitch %, centered on 100%, used for video playbackRate

	bool operator==(const DeckState& o) const;
	bool operator!=(const DeckState& o) const { return !(*this == o); }

	// Serialize to JSON (minimal, no external lib)
	std::string toJson() const;
};

class VDJHoloPlugin : public IVdjPlugin8
{
public:
	VDJHoloPlugin();
	VDJHoloPlugin(const VDJHoloPlugin&) = delete;
	VDJHoloPlugin & operator=(const VDJHoloPlugin&) = delete;
	HRESULT VDJ_API OnLoad();
	HRESULT VDJ_API OnGetPluginInfo(TVdjPluginInfo8* infos);
	ULONG VDJ_API Release();
	HRESULT VDJ_API OnGetUserInterface(TVdjPluginInterface8* pluginInterface);
	HRESULT VDJ_API OnParameter(int id);
	HRESULT VDJ_API OnGetParameterString(int id, char* outParam, int outParamSize);

private:
	float GetElapsedTimeForDeck(int deckNumber);
	struct DeckState readDeckState(int deck);
	NetworkClient *networkClient;
	void PollLoop();
	std::atomic<bool> m_run{false};
	std::thread m_thr;

	static constexpr int kMaxDecks = 4;
};
