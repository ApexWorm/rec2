/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "01-network.h"
#include "52-errors.h"
#include "globvrpb.h"
#include "platform.h"
#include "platform_net.h"

#include <SDL3/SDL.h>
#include <stddef.h>

#ifdef SDL_PLATFORM_WINDOWS
#include <winsock2.h>
#include <windows.h>
typedef SOCKET tNetSocket;
typedef int tNetSocketLength;
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int tNetSocket;
typedef socklen_t tNetSocketLength;
#define INVALID_SOCKET (-1)
#endif

#define DISCOVERY_REQUEST "XXXXCAR2MSG1"
#define DISCOVERY_REPLY "XXXXCAR2MSG2"
#define DISCOVERY_PORT 12286
#define JOINABLE_GAMES_CAPACITY 16
#define MAX_GAME_DATAGRAM 512

/* Store the IPv4 endpoint without the native sockaddr_in padding. */
#define ENDPOINT_SIZE offsetof(struct sockaddr_in, sin_zero)
SDL_COMPILE_TIME_ASSERT(net_endpoint_fits_player, ENDPOINT_SIZE <= sizeof(((tPD_net_player_info*)0)->addr));
SDL_COMPILE_TIME_ASSERT(net_endpoint_fits_game, ENDPOINT_SIZE <= sizeof(((tPD_net_game_info*)0)->addr));
SDL_COMPILE_TIME_ASSERT(net_game_details_size, sizeof(tNet_game_details) == 0x78);
SDL_COMPILE_TIME_ASSERT(net_game_host_name_offset, offsetof(tNet_game_details, host_name) == 0xe);
SDL_COMPILE_TIME_ASSERT(net_player_info_size, sizeof(tNet_game_player_info) == 0xd4);
SDL_COMPILE_TIME_ASSERT(net_join_list_entry_size, sizeof(tPD_net_game_info) == 0x14);
SDL_COMPILE_TIME_ASSERT(net_max_message_size, sizeof(tMax_message) - sizeof(void*) == MAX_GAME_DATAGRAM);

static tNetSocket gSocket = INVALID_SOCKET;
static tNetSocket gDiscovery_socket = INVALID_SOCKET;
static tPD_net_player_info gLocal_address;
static tPD_net_player_info gLast_received_addr;
static tU32 gLocal_player_id;
static tU32 gNext_broadcast_time;
static int gNumber_of_hosts;
static tPD_net_game_info* gJoinable_games;

static void CloseSocket(tNetSocket* socket_handle) {
    if (*socket_handle != INVALID_SOCKET) {
#ifdef SDL_PLATFORM_WINDOWS
        closesocket(*socket_handle);
#else
        close(*socket_handle);
#endif
        *socket_handle = INVALID_SOCKET;
    }
}

static int SocketError(void) {
#ifdef SDL_PLATFORM_WINDOWS
    return WSAGetLastError();
#else
    return errno;
#endif
}

static int SetNonBlocking(tNetSocket socket_handle) {
#ifdef SDL_PLATFORM_WINDOWS
    u_long enabled = 1;
    return ioctlsocket(socket_handle, FIONBIO, &enabled);
#else
    int flags = fcntl(socket_handle, F_GETFL);
    return flags < 0 ? -1 : fcntl(socket_handle, F_SETFL, flags | O_NONBLOCK);
#endif
}

static tNetSocket OpenSocket(unsigned short port) {
    struct sockaddr_in address = { 0 };
    tNetSocket socket_handle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (socket_handle == INVALID_SOCKET) {
        dr_dprintf("UDP socket creation failed: %d", SocketError());
        return INVALID_SOCKET;
    }
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port);
    if (SetNonBlocking(socket_handle) < 0
        || bind(socket_handle, (const struct sockaddr*)&address, sizeof(address)) < 0) {
        dr_dprintf("UDP socket setup failed on port %u: %d", (unsigned int)port, SocketError());
        CloseSocket(&socket_handle);
    }
    return socket_handle;
}

static int ReceiveDatagram(tNetSocket socket_handle, char* buffer, int size, struct sockaddr_in* sender) {
    tNetSocketLength length = sizeof(*sender);
    int received = recvfrom(socket_handle, buffer, size, 0, (struct sockaddr*)sender, &length);

    if (received < 0) {
        int error = SocketError();
#ifdef SDL_PLATFORM_WINDOWS
        if (error != WSAEWOULDBLOCK) {
#else
        if (error != EAGAIN && error != EWOULDBLOCK && error != EINTR) {
#endif
            dr_dprintf("UDP receive failed: %d", error);
        }
    }
    return received;
}

static int SendDatagram(const char* buffer, int size, const struct sockaddr_in* address) {
    if (sendto(gSocket, buffer, size, 0, (const struct sockaddr*)address, sizeof(*address)) < 0) {
        dr_dprintf("UDP send failed: %d", SocketError());
        return 1;
    }
    return 0;
}

void PDNetObtainSystemUserName(char* pName, int pMax_length) {
    if (pMax_length <= 0) {
        return;
    }
#ifdef SDL_PLATFORM_WINDOWS
    {
        DWORD size = pMax_length;
        if (!GetComputerNameExA(ComputerNameDnsHostname, pName, &size)) {
            SDL_strlcpy(pName, "<unknown>", pMax_length);
        }
    }
#else
    if (gethostname(pName, pMax_length) != 0) {
        SDL_strlcpy(pName, "<unknown>", pMax_length);
    }
    pName[pMax_length - 1] = '\0';
#endif
}

int PDNetInitialise(void) {
    int enabled = 1;
    struct sockaddr_in address = { 0 };
    tNetSocketLength length = sizeof(address);
#ifdef SDL_PLATFORM_WINDOWS
    WSADATA data;

    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        return -1;
    }
#endif

    gSocket = OpenSocket(0);
    if (gSocket == INVALID_SOCKET
        || setsockopt(gSocket, SOL_SOCKET, SO_BROADCAST, (const char*)&enabled, sizeof(enabled)) < 0
        || getsockname(gSocket, (struct sockaddr*)&address, &length) < 0) {
        CloseSocket(&gSocket);
#ifdef SDL_PLATFORM_WINDOWS
        WSACleanup();
#endif
        return -1;
    }
    SDL_memcpy(gLocal_address.addr, &address, ENDPOINT_SIZE);
    /* The bind address is a wildcard, so it cannot identify the local player. */
    gLocal_player_id = SDL_rand_bits();
    return 0;
}

int PDNetShutdown(void) {
    CloseSocket(&gDiscovery_socket);
    if (gSocket != INVALID_SOCKET) {
        CloseSocket(&gSocket);
#ifdef SDL_PLATFORM_WINDOWS
        WSACleanup();
#endif
    }
    return 0;
}

int PDNetHostGame(tNet_game_details* pDetails, char* pHost_name, void** pHost_address) {
    if (gSocket == INVALID_SOCKET) {
        return 0;
    }
    gDiscovery_socket = OpenSocket(DISCOVERY_PORT);
    if (gDiscovery_socket == INVALID_SOCKET) {
        return 0;
    }
    pDetails->pd_net_info = gLocal_address;
    *pHost_address = gLocal_address.addr;
    return 1;
}

int PDNetJoinGame(tNet_game_details* pGame_details, const char* pName) {
    return 0;
}

void PDNetHostFinishGame(tNet_game_details* pDetails) {
    CloseSocket(&gDiscovery_socket);
}

void PDNetLeaveGame(tNet_game_details* pDetails) {
}

tU32 PDNetExtractGameID(const tNet_game_details* pDetails) {
    struct sockaddr_in address = { 0 };

    SDL_memcpy(&address, pDetails->pd_net_info.addr, ENDPOINT_SIZE);
    return ntohl(address.sin_addr.s_addr) ^ ((tU32)ntohs(address.sin_port) * 16777619u);
}

tU32 PDNetExtractPlayerID(void) {
    return gLocal_player_id;
}

void PDNetSetPlayerSystemInfo(tNet_game_player_info* pPlayer, void* pSender_address) {
    SDL_memcpy(pPlayer->pd_net_info.addr, pSender_address, sizeof(pPlayer->pd_net_info.addr));
}

static void ReceiveHostResponses(tU32 now) {
    char buffer[sizeof(DISCOVERY_REPLY) + 1];
    struct sockaddr_in sender;
    int length;

    while ((length = ReceiveDatagram(gSocket, buffer, sizeof(buffer), &sender)) >= 0) {
        int i;

        if (length != sizeof(DISCOVERY_REPLY) || SDL_memcmp(buffer, DISCOVERY_REPLY, length) != 0) {
            continue;
        }
        for (i = 0; i < gNumber_of_hosts; i++) {
            if (SDL_memcmp(gJoinable_games[i].addr, &sender, ENDPOINT_SIZE) == 0) {
                break;
            }
        }
        if (i == gNumber_of_hosts) {
            if (gNumber_of_hosts == JOINABLE_GAMES_CAPACITY) {
                continue;
            }
            SDL_memset(gJoinable_games[i].addr, 0, sizeof(gJoinable_games[i].addr));
            SDL_memcpy(gJoinable_games[i].addr, &sender, ENDPOINT_SIZE);
            gNumber_of_hosts++;
        }
        gJoinable_games[i].last_response = now;
    }
}

static void RespondToDiscovery(void) {
    char buffer[sizeof(DISCOVERY_REQUEST) + 1];
    struct sockaddr_in sender;
    int length;

    /* Replies leave from the gameplay socket so the source is the join address. */
    while ((length = ReceiveDatagram(gDiscovery_socket, buffer, sizeof(buffer), &sender)) >= 0) {
        if (length == sizeof(DISCOVERY_REQUEST) && SDL_memcmp(buffer, DISCOVERY_REQUEST, length) == 0) {
            SendDatagram(DISCOVERY_REPLY, sizeof(DISCOVERY_REPLY), &sender);
        }
    }
}

int PDNetGetNextJoinGame(tNet_game_details* pGame, int pIndex) {
    tU32 now = PDGetTotalTime();

    if (gSocket == INVALID_SOCKET || gJoinable_games == NULL) {
        return 0;
    }
    if (pIndex == 0) {
        int i = 0;

        while (i < gNumber_of_hosts) {
            if (now - gJoinable_games[i].last_response > 10000) {
                gNumber_of_hosts--;
                SDL_memmove(&gJoinable_games[i], &gJoinable_games[i + 1],
                    (gNumber_of_hosts - i) * sizeof(*gJoinable_games));
            } else {
                i++;
            }
        }
        if ((tS32)(now - gNext_broadcast_time) >= 0) {
            struct sockaddr_in broadcast = { 0 };

            broadcast.sin_family = AF_INET;
            broadcast.sin_addr.s_addr = htonl(INADDR_BROADCAST);
            broadcast.sin_port = htons(DISCOVERY_PORT);
            SendDatagram(DISCOVERY_REQUEST, sizeof(DISCOVERY_REQUEST), &broadcast);
            gNext_broadcast_time = now + 3000;
        }
    }
    ReceiveHostResponses(now);
    if (pIndex < 0 || pIndex >= gNumber_of_hosts) {
        return 0;
    }
    SDL_memcpy(pGame->pd_net_info.addr, gJoinable_games[pIndex].addr, sizeof(pGame->pd_net_info.addr));
    return 1;
}

int PDNetGetHeaderSize(void) {
    return 0;
}

tNet_message* PDNetGetNextMessage(tNet_game_details* pDetails, void** pSender_address) {
    char buffer[MAX_GAME_DATAGRAM + 1];
    struct sockaddr_in sender;
    tNet_message_header header;
    tNet_message* message;
    int length;

    if (gSocket == INVALID_SOCKET) {
        return NULL;
    }
    if (gDiscovery_socket != INVALID_SOCKET) {
        RespondToDiscovery();
    }
    length = ReceiveDatagram(gSocket, buffer, sizeof(buffer), &sender);
    if (length < (int)sizeof(header) || length > MAX_GAME_DATAGRAM) {
        return NULL;
    }
    SDL_memcpy(&header, buffer, sizeof(header));
    if (header.field_0x16 != length) {
        return NULL;
    }
    message = NetAllocateMessage(length);
    if (message != NULL) {
        SDL_memcpy(message, buffer, length);
        SDL_memcpy(gLast_received_addr.addr, &sender, ENDPOINT_SIZE);
        *pSender_address = gLast_received_addr.addr;
    }
    return message;
}

int PDNetSendMessageToAddress(tNet_game_details* pDetails, tNet_message* pMessage, void* pAddress) {
    struct sockaddr_in address = { 0 };
    int result;

    SDL_memcpy(&address, pAddress, ENDPOINT_SIZE);
    result = SendDatagram((const char*)pMessage, pMessage->header.field_0x16, &address);
    NetDisposeMessage(pDetails, pMessage);
    return result;
}

void PDNetStartProducingJoinList(void) {
    gNumber_of_hosts = 0;
    gNext_broadcast_time = PDGetTotalTime();
    gJoinable_games = BrMemAllocate(sizeof(*gJoinable_games) * JOINABLE_GAMES_CAPACITY, BR_MEMORY_APPLICATION);
    if (gJoinable_games == NULL) {
        PDFatalError("Can't allocate memory for joinable games");
    }
}

void PDNetEndJoinList(void) {
    if (gJoinable_games != NULL) {
        BrMemFree(gJoinable_games);
        gJoinable_games = NULL;
    }
}

void PDNetDisposePlayer(tNet_game_player_info* pPlayer) {
}
