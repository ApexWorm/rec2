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
#include <SDL3_net/SDL_net.h>
#include <stddef.h>

#ifdef SDL_PLATFORM_WINDOWS
#include <windows.h>
#else
#include <unistd.h>
#endif

#define DISCOVERY_REQUEST "XXXXCAR2MSG1"
#define DISCOVERY_REPLY "XXXXCAR2MSG2"
#define DISCOVERY_PORT 12286
#define JOINABLE_GAMES_CAPACITY 16
#define MAX_GAME_DATAGRAM 512

/* Keep the previous IPv4 encoding: family, network-order port, IPv4 bytes. */
#define ENDPOINT_SIZE 8
#define IPV4_FAMILY 2
#define ADDRESS_CACHE_CAPACITY 32
SDL_COMPILE_TIME_ASSERT(net_endpoint_fits_player, ENDPOINT_SIZE <= sizeof(((tPD_net_player_info*)0)->addr));
SDL_COMPILE_TIME_ASSERT(net_endpoint_fits_game, ENDPOINT_SIZE <= sizeof(((tPD_net_game_info*)0)->addr));
SDL_COMPILE_TIME_ASSERT(net_game_details_size, sizeof(tNet_game_details) == 0x78);
SDL_COMPILE_TIME_ASSERT(net_game_host_name_offset, offsetof(tNet_game_details, host_name) == 0xe);
SDL_COMPILE_TIME_ASSERT(net_player_info_size, sizeof(tNet_game_player_info) == 0xd4);
SDL_COMPILE_TIME_ASSERT(net_join_list_entry_size, sizeof(tPD_net_game_info) == 0x14);
SDL_COMPILE_TIME_ASSERT(net_max_message_size, sizeof(tMax_message) - sizeof(void*) == MAX_GAME_DATAGRAM);

typedef struct tNet_address_cache_entry {
    Uint8 ipv4[4];
    NET_Address* address;
} tNet_address_cache_entry;

static NET_DatagramSocket* gSocket;
static NET_DatagramSocket* gDiscovery_socket;
static NET_DatagramSocket** gBroadcast_sockets;
static int gNumber_of_broadcast_sockets;
static NET_Address* gAny_address;
static tNet_address_cache_entry gAddress_cache[ADDRESS_CACHE_CAPACITY];
static int gNext_cached_address;
/* SDL3_net does not expose the ephemeral bind port. Remote records use
 * the source endpoint observed by the receiver. */
static tPD_net_player_info gLocal_address = { { IPV4_FAMILY } };
static tPD_net_player_info gLast_received_addr;
static tU32 gLocal_player_id;
static tU32 gNext_broadcast_time;
static int gNumber_of_hosts;
static tPD_net_game_info* gJoinable_games;

static NET_Address* ResolveAddress(const char* name) {
    NET_Address* address = NET_ResolveHostname(name);
    if (address != NULL && NET_WaitUntilResolved(address, -1) != NET_SUCCESS) {
        NET_UnrefAddress(address);
        return NULL;
    }
    return address;
}

static NET_DatagramSocket* OpenSocket(NET_Address* address, Uint16 port, bool broadcast) {
    SDL_PropertiesID props = SDL_CreateProperties();
    NET_DatagramSocket* socket = NULL;

    if (props != 0) {
        if (SDL_SetBooleanProperty(props, NET_PROP_DATAGRAM_SOCKET_REUSEADDR_BOOLEAN, false)
            && SDL_SetBooleanProperty(props, NET_PROP_DATAGRAM_SOCKET_ALLOW_BROADCAST_BOOLEAN, broadcast)) {
            socket = NET_CreateDatagramSocket(address, port, props);
        }
        SDL_DestroyProperties(props);
    }
    if (socket == NULL) {
        dr_dprintf("UDP socket setup failed on port %u: %s", (unsigned int)port, SDL_GetError());
    }
    return socket;
}

static NET_Datagram* ReceiveDatagram(NET_DatagramSocket* socket) {
    NET_Datagram* packet = NULL;

    if (!NET_ReceiveDatagram(socket, &packet)) {
        dr_dprintf("UDP receive failed: %s", SDL_GetError());
    }
    return packet;
}

static int SendDatagram(NET_DatagramSocket* socket, NET_Address* address, Uint16 port,
    const void* buffer, int size) {
    if (!NET_SendDatagram(socket, address, port, buffer, size)) {
        dr_dprintf("UDP send failed: %s", SDL_GetError());
        return 1;
    }
    return 0;
}

static tNet_address_cache_entry* FindCachedAddress(const Uint8* ipv4) {
    int i;

    for (i = 0; i < ADDRESS_CACHE_CAPACITY; i++) {
        if (gAddress_cache[i].address != NULL
            && SDL_memcmp(gAddress_cache[i].ipv4, ipv4, sizeof(gAddress_cache[i].ipv4)) == 0) {
            return &gAddress_cache[i];
        }
    }
    return NULL;
}

static void CacheAddress(const Uint8* ipv4, NET_Address* address) {
    tNet_address_cache_entry* entry = &gAddress_cache[gNext_cached_address];

    NET_UnrefAddress(entry->address);
    entry->address = NET_RefAddress(address);
    SDL_memcpy(entry->ipv4, ipv4, sizeof(entry->ipv4));
    gNext_cached_address = (gNext_cached_address + 1) % ADDRESS_CACHE_CAPACITY;
}

static bool GetIPv4Address(NET_Address* address, Uint8* ipv4) {
    const char* name = NET_GetAddressString(address);
    unsigned int octets[4];
    char extra;
    int i;

    if (name == NULL || SDL_sscanf(name, "%u.%u.%u.%u%c",
            &octets[0], &octets[1], &octets[2], &octets[3], &extra) != 4) {
        return false;
    }
    for (i = 0; i < 4; i++) {
        if (octets[i] > 255) {
            return false;
        }
        ipv4[i] = octets[i];
    }
    return true;
}

static bool StoreEndpoint(void* storage, const NET_Datagram* packet) {
    Uint8* endpoint = storage;
    Uint8 ipv4[4];

    if (!GetIPv4Address(packet->addr, ipv4)) {
        return false;
    }
    endpoint[0] = IPV4_FAMILY;
    endpoint[1] = 0;
    endpoint[2] = packet->port >> 8;
    endpoint[3] = packet->port & 0xff;
    SDL_memcpy(endpoint + 4, ipv4, 4);
    if (FindCachedAddress(ipv4) == NULL) {
        CacheAddress(ipv4, packet->addr);
    }
    return true;
}

static NET_Address* LookupAddress(const Uint8* ipv4) {
    tNet_address_cache_entry* entry = FindCachedAddress(ipv4);
    char name[16];
    NET_Address* address;

    if (entry != NULL) {
        return entry->address;
    }
    /* Game and player records can outlive the cache or arrive over the wire. */
    SDL_snprintf(name, sizeof(name), "%u.%u.%u.%u",
        (unsigned int)ipv4[0], (unsigned int)ipv4[1],
        (unsigned int)ipv4[2], (unsigned int)ipv4[3]);
    address = ResolveAddress(name);
    if (address != NULL) {
        CacheAddress(ipv4, address);
        NET_UnrefAddress(address);
    }
    return address;
}

static void OpenBroadcastSockets(void) {
    int count;
    int i;
    NET_Address** addresses = NET_GetLocalAddresses(&count);

    if (addresses == NULL) {
        return;
    }
    /* A wildcard broadcast socket also attempts IPv6 multicast setup in SDL3_net. */
    gBroadcast_sockets = SDL_calloc(count, sizeof(*gBroadcast_sockets));
    if (gBroadcast_sockets != NULL) {
        for (i = 0; i < count; i++) {
            Uint8 ipv4[4];

            if (GetIPv4Address(addresses[i], ipv4) && ipv4[0] != 127) {
                NET_DatagramSocket* socket = OpenSocket(addresses[i], 0, true);
                if (socket != NULL) {
                    gBroadcast_sockets[gNumber_of_broadcast_sockets++] = socket;
                }
            }
        }
    }
    NET_FreeLocalAddresses(addresses);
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
    if (gSocket != NULL) {
        return 0;
    }
    if (!NET_Init()) {
        dr_dprintf("SDL3_net initialization failed: %s", SDL_GetError());
        return -1;
    }
    gAny_address = ResolveAddress("0.0.0.0");
    if (gAny_address != NULL) {
        gSocket = OpenSocket(gAny_address, 0, false);
    }
    if (gSocket == NULL) {
        NET_UnrefAddress(gAny_address);
        gAny_address = NULL;
        NET_Quit();
        return -1;
    }
    /* Discovery replies advertise the actual source endpoint to clients. */
    gLocal_player_id = SDL_rand_bits();
    return 0;
}

int PDNetShutdown(void) {
    int i;

    if (gSocket != NULL) {
        PDNetEndJoinList();
        PDNetHostFinishGame(NULL);
        NET_DestroyDatagramSocket(gSocket);
        gSocket = NULL;
        NET_UnrefAddress(gAny_address);
        gAny_address = NULL;
        for (i = 0; i < ADDRESS_CACHE_CAPACITY; i++) {
            NET_UnrefAddress(gAddress_cache[i].address);
            gAddress_cache[i].address = NULL;
        }
        gNext_cached_address = 0;
        NET_Quit();
    }
    return 0;
}

int PDNetHostGame(tNet_game_details* pDetails, char* pHost_name, void** pHost_address) {
    if (gSocket == NULL || gDiscovery_socket != NULL) {
        return 0;
    }
    gDiscovery_socket = OpenSocket(gAny_address, DISCOVERY_PORT, false);
    if (gDiscovery_socket == NULL) {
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
    NET_DestroyDatagramSocket(gDiscovery_socket);
    gDiscovery_socket = NULL;
}

void PDNetLeaveGame(tNet_game_details* pDetails) {
}

tU32 PDNetExtractGameID(const tNet_game_details* pDetails) {
    const Uint8* endpoint = (const Uint8*)pDetails->pd_net_info.addr;
    tU32 ipv4 = ((tU32)endpoint[4] << 24) | ((tU32)endpoint[5] << 16)
        | ((tU32)endpoint[6] << 8) | endpoint[7];
    tU32 port = ((tU32)endpoint[2] << 8) | endpoint[3];

    return port == 0 && ipv4 == 0 ? gLocal_player_id : ipv4 ^ (port * 16777619u);
}

tU32 PDNetExtractPlayerID(void) {
    return gLocal_player_id;
}

void PDNetSetPlayerSystemInfo(tNet_game_player_info* pPlayer, void* pSender_address) {
    SDL_memcpy(pPlayer->pd_net_info.addr, pSender_address, sizeof(pPlayer->pd_net_info.addr));
}

static void RecordHost(const NET_Datagram* packet, tU32 now) {
    tPD_net_game_info game = { 0 };
    int i;

    if (packet->buflen != sizeof(DISCOVERY_REPLY)
        || SDL_memcmp(packet->buf, DISCOVERY_REPLY, sizeof(DISCOVERY_REPLY)) != 0
        || !StoreEndpoint(game.addr, packet)) {
        return;
    }
    for (i = 0; i < gNumber_of_hosts; i++) {
        if (SDL_memcmp(gJoinable_games[i].addr, game.addr, ENDPOINT_SIZE) == 0) {
            gJoinable_games[i].last_response = now;
            return;
        }
    }
    if (gNumber_of_hosts < JOINABLE_GAMES_CAPACITY) {
        game.last_response = now;
        gJoinable_games[gNumber_of_hosts++] = game;
    }
}

static void RespondToDiscovery(void) {
    NET_Datagram* packet;

    /* Replies leave from the gameplay socket so the source is the join address. */
    while ((packet = ReceiveDatagram(gDiscovery_socket)) != NULL) {
        if (packet->buflen == sizeof(DISCOVERY_REQUEST)
            && SDL_memcmp(packet->buf, DISCOVERY_REQUEST, sizeof(DISCOVERY_REQUEST)) == 0) {
            SendDatagram(gSocket, packet->addr, packet->port, DISCOVERY_REPLY, sizeof(DISCOVERY_REPLY));
        }
        NET_DestroyDatagram(packet);
    }
}

int PDNetGetNextJoinGame(tNet_game_details* pGame, int pIndex) {
    tU32 now = PDGetTotalTime();
    int i;

    if (gSocket == NULL || gJoinable_games == NULL) {
        return 0;
    }
    if (pIndex == 0) {
        i = 0;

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
            for (i = 0; i < gNumber_of_broadcast_sockets; i++) {
                SendDatagram(gBroadcast_sockets[i], NULL, DISCOVERY_PORT,
                    DISCOVERY_REQUEST, sizeof(DISCOVERY_REQUEST));
            }
            gNext_broadcast_time = now + 3000;
        }
    }
    for (i = 0; i < gNumber_of_broadcast_sockets; i++) {
        NET_Datagram* packet;
        while ((packet = ReceiveDatagram(gBroadcast_sockets[i])) != NULL) {
            RecordHost(packet, now);
            NET_DestroyDatagram(packet);
        }
    }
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
    NET_Datagram* packet;
    tNet_message_header header;
    tNet_message* message = NULL;

    if (gSocket == NULL) {
        return NULL;
    }
    if (gDiscovery_socket != NULL) {
        RespondToDiscovery();
    }
    packet = ReceiveDatagram(gSocket);
    if (packet == NULL) {
        return NULL;
    }
    if (packet->buflen >= (int)sizeof(header) && packet->buflen <= MAX_GAME_DATAGRAM) {
        SDL_memcpy(&header, packet->buf, sizeof(header));
        if (header.field_0x16 == packet->buflen && StoreEndpoint(gLast_received_addr.addr, packet)) {
            message = NetAllocateMessage(packet->buflen);
            if (message != NULL) {
                SDL_memcpy(message, packet->buf, packet->buflen);
                *pSender_address = gLast_received_addr.addr;
            }
        }
    }
    NET_DestroyDatagram(packet);
    return message;
}

int PDNetSendMessageToAddress(tNet_game_details* pDetails, tNet_message* pMessage, void* pAddress) {
    const Uint8* endpoint = pAddress;
    int result = 1;
    Uint16 port = ((Uint16)endpoint[2] << 8) | endpoint[3];

    if (gSocket != NULL && port != 0 && endpoint[0] == IPV4_FAMILY && endpoint[1] == 0) {
        NET_Address* address = LookupAddress(endpoint + 4);
        if (address != NULL) {
            result = SendDatagram(gSocket, address, port, pMessage, pMessage->header.field_0x16);
        }
    }
    NetDisposeMessage(pDetails, pMessage);
    return result;
}

void PDNetStartProducingJoinList(void) {
    PDNetEndJoinList();
    if (gSocket != NULL) {
        OpenBroadcastSockets();
    }
    gNumber_of_hosts = 0;
    gNext_broadcast_time = PDGetTotalTime();
    gJoinable_games = BrMemAllocate(sizeof(*gJoinable_games) * JOINABLE_GAMES_CAPACITY, BR_MEMORY_APPLICATION);
    if (gJoinable_games == NULL) {
        PDFatalError("Can't allocate memory for joinable games");
    }
}

void PDNetEndJoinList(void) {
    int i;

    for (i = 0; i < gNumber_of_broadcast_sockets; i++) {
        NET_DestroyDatagramSocket(gBroadcast_sockets[i]);
    }
    SDL_free(gBroadcast_sockets);
    gBroadcast_sockets = NULL;
    gNumber_of_broadcast_sockets = 0;
    if (gJoinable_games != NULL) {
        BrMemFree(gJoinable_games);
        gJoinable_games = NULL;
    }
}

void PDNetDisposePlayer(tNet_game_player_info* pPlayer) {
    /* The shared cache owns the address references. Player records hold bytes. */
}
