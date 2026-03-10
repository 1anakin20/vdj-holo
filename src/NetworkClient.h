#pragma once
#include <WinSock2.h>
#include "VDJHoloPlugin.h"

class NetworkClient
{
public:
    NetworkClient(const char* ip, int port);
    ~NetworkClient();
    void SendElapsedTimeMs(int deck, float ms, int length);
	void SendDeckState(struct DeckState deckState);

private:
    SOCKET clientSocket;
    sockaddr_in serverAddress;
    unsigned short port;
};
