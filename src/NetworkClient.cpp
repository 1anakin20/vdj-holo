#include "VDJHoloPlugin.h"
#include "NetworkClient.h"

#include <WinSock2.h>
#include <WS2tcpip.h>
#include <iostream>

#pragma comment(lib, "ws2_32.lib")

NetworkClient::NetworkClient(const char* _ip, int _port)
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed." << std::endl;
        return;
    }

    clientSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (clientSocket == INVALID_SOCKET) {
        std::cerr << "Failed to create socket." << std::endl;
        return;
    }

    memset(&serverAddress, 0, sizeof(serverAddress));
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(_port);

    // Modern, non-deprecated way to convert IP string → binary
    if (InetPtonA(AF_INET, _ip, &serverAddress.sin_addr) != 1) {
        std::cerr << "Invalid IP address format." << std::endl;
    }
}

NetworkClient::~NetworkClient()
{
    closesocket(clientSocket);
    WSACleanup();
}

void NetworkClient::SendElapsedTimeMs(int deck, float ms, int length)
{
    char message[256];
    sprintf_s(message, "deck=%d;time=%f", deck, ms);

    int result = sendto(
        clientSocket,
        message,
        static_cast<int>(strlen(message)),
        0,
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress)
    );

    if (result == SOCKET_ERROR) {
        std::cerr << "sendto() failed: " << WSAGetLastError() << std::endl;
        return;
    }

    std::cout << "Sent: " << message << std::endl;
}

void NetworkClient::SendDeckState(struct DeckState deckState) {
    std::string deckStateJson = deckState.toJson();
    int result = sendto(
        clientSocket,
        deckStateJson.c_str(),
        static_cast<int>(deckStateJson.size()),
        0,
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress)
	);

    // TODO handle errors
}