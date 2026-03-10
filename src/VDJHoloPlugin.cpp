#include "vdjPlugin8.h"
#include "VDJHoloPlugin.h"
#include "NetworkClient.h"
#include <string>
#include <sstream>


VDJHoloPlugin::VDJHoloPlugin()
{
}

//-----------------------------------------------------------------------------
HRESULT VDJ_API VDJHoloPlugin::OnLoad()
{
	// ADD YOUR CODE HERE WHEN THE PLUGIN IS CALLED
	// Setup networking
	networkClient = new NetworkClient("10.11.144.155", 5005);

	// Polling thread
	m_run = true;
	m_thr = std::thread(&VDJHoloPlugin::PollLoop, this);
	return S_OK;
}
//-----------------------------------------------------------------------------
HRESULT VDJ_API VDJHoloPlugin::OnGetPluginInfo(TVdjPluginInfo8* infos)
{
	infos->PluginName = "HoloVDJ";
	infos->Author = "Tomas";
	infos->Description = "Client HoloVDJ plugin";
	infos->Version = "0.1";
	infos->Flags = 0x00;
	infos->Bitmap = NULL;

	return S_OK;
}
//---------------------------------------------------------------------------
ULONG VDJ_API VDJHoloPlugin::Release()
{
	// ADD YOUR CODE HERE WHEN THE PLUGIN IS RELEASED
	delete networkClient;
	delete this;
	return 0;
}
//---------------------------------------------------------------------------
HRESULT VDJ_API VDJHoloPlugin::OnGetUserInterface(TVdjPluginInterface8* pluginInterface)
{
	pluginInterface->Type = VDJINTERFACE_DEFAULT;

	return S_OK;
}
//---------------------------------------------------------------------------
HRESULT VDJ_API VDJHoloPlugin::OnParameter(int id)
{
	return S_OK;
}
//---------------------------------------------------------------------------
HRESULT VDJ_API VDJHoloPlugin::OnGetParameterString(int id, char* outParam, int outParamSize)
{
	return S_OK;
}

//-------------------------------------------------------------------------------------------------------------------------------------
// BELOW, ADDITIONAL FUNCTIONS ONLY TO EXPLAIN SOME FEATURES (CAN BE REMOVED)
//-------------------------------------------------------------------------------------------------------------------------------------
// Requires: #include "vdjPlugin8.h"
// This method is intended to be a member of a class derived from IVdjPlugin8.
float VDJHoloPlugin::GetElapsedTimeForDeck(int deckNumber)
{
	double qRes;
	HRESULT hr = S_FALSE;

	std::string command = "deck " + std::to_string(deckNumber) + " get_time";

	hr = GetInfo(command.c_str(), &qRes);

	return qRes;
}

DeckState VDJHoloPlugin::readDeckState(int deck) {
	DeckState s;
	s.deck = deck;

	// Build deck-prefixed query strings
	char query[128];
	char buf[512];
	double val = 0.0;

	// is_audible (bool)
	std::snprintf(query, sizeof(query), "deck %d is_audible", deck);
	if (GetInfo(query, &val) == S_OK) s.isAudible = (val != 0.0);

	// play (bool)
	std::snprintf(query, sizeof(query), "deck %d play", deck);
	if (GetInfo(query, &val) == S_OK) s.isPlaying = (val != 0.0);

	// get_volume (float 0.0-1.0)
	std::snprintf(query, sizeof(query), "deck %d get_volume", deck);
	if (GetInfo(query, &val) == S_OK) s.volume = val;

	// get_time elapsed absolute (int, ms)
	std::snprintf(query, sizeof(query), "deck %d get_time elapsed absolute", deck);
	if (GetInfo(query, &val) == S_OK) s.elapsedMs = static_cast<int>(val);

	// get_bpm (float)
	std::snprintf(query, sizeof(query), "deck %d get_bpm", deck);
	if (GetInfo(query, &val) == S_OK) s.bpm = val;

	// get_filename (string)
	std::snprintf(query, sizeof(query), "deck %d get_filepath", deck);
	if (GetStringInfo(query, buf, sizeof(buf)) == S_OK) s.filename = buf;

	// get_pitch_value (float, centered on 100%)
	std::snprintf(query, sizeof(query), "deck %d get_pitch_value", deck);
	if (GetInfo(query, &val) == S_OK) s.pitch = val;

	return s;
}

// ---------- The polling loop ----------
void VDJHoloPlugin::PollLoop() {
	using namespace std::chrono;
	const auto tick = 1000ms / 30; // ~30 Hz (adjust to taste)

	while (m_run) {
		const auto t0 = steady_clock::now();

		DeckState current[kMaxDecks];
		for (int d = 0; d < kMaxDecks; ++d) {
			current[d] = readDeckState(d + 1);
		}

		// Send the data
		for (int d = 0; d < kMaxDecks; ++d) {
//			std::string msg = current[d].toJson() + "\n";
//			OutputDebugStringA(msg.c_str());
			if (networkClient != NULL) {
//				networkClient->SendElapsedTimeMs(current[d].deck, current[d].elapsedMs, sizeof(int));
                networkClient->SendDeckState(current[d]);
			}
		}

		// Poll the decks you care about (example: 1 and 2)
		//for (int deck : {1, 2, 3, 4}) {
		//	float elapsedSec = VDJHoloPlugin::GetElapsedTimeForDeck(deck);
		//	// Use it: log, send via UDP, update shared state, etc.
		//	// (printf for demo; replace with your IPC/output)
		//	std::string msg =
		//		"Deck " + std::to_string(deck) +
		//		" elapsed " + std::to_string(elapsedSec) + "\n";

		//	OutputDebugStringA(msg.c_str());

		//	// Network must be initialized to send data
		//	if (networkClient != NULL) {
		//		networkClient->SendElapsedTimeMs(deck, elapsedSec * 1000, sizeof(float));
		//	}
		//}

		// Maintain a steady rate
		const auto t1 = steady_clock::now();
		auto spent = duration_cast<milliseconds>(t1 - t0);
		if (spent < tick) std::this_thread::sleep_for(tick - spent);
	}
}

static std::string floatToStr(double v) {
	char buf[64];
	std::snprintf(buf, sizeof(buf), "%.6f", v);
	// Force dot separator (in case snprintf used comma)
	for (char* p = buf; *p; ++p) {
		if (*p == ',') *p = '.';
	}
	return buf;
}

bool DeckState::operator==(const DeckState& o) const
{
	return false;
}

std::string DeckState::toJson() const {
	std::ostringstream ss;
	auto escape = [](const std::string& s) -> std::string {
		std::string out;
		out.reserve(s.size() + 8);
		for (char c : s) {
			switch (c) {
			case '"':  out += "\\\""; break;
			case '\\': out += "\\\\"; break;
			case '\n': out += "\\n";  break;
			case '\r': out += "\\r";  break;
			case '\t': out += "\\t";  break;
			default:   out += c;
			}
		}
		return out;
		};

	ss << "{"
		<< "\"deck\":" << deck << ","
		<< "\"isAudible\":" << (isAudible ? "true" : "false") << ","
		<< "\"isPlaying\":" << (isPlaying ? "true" : "false") << ","
		<< "\"volume\":" << floatToStr(volume) << ","
		<< "\"elapsedMs\":" << elapsedMs << ","
		<< "\"bpm\":" << floatToStr(bpm) << ","
		<< "\"filename\":\"" << escape(filename) << "\","
		<< "\"pitch\":" << floatToStr(pitch)
		<< "}";
	return ss.str();
}
