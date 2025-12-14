// protocol.h (Assignment 2)
// Kaicheng Luo 07700025177
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdio.h>

#define START_ID 0xFFFF          // Packet start ID
#define END_ID   0xFFFF          // Packet end ID

// Packet types
#define TYPE_ACC_PER   0xFFF8    // Access request
#define TYPE_NOT_PAID  0xFFF9    // Subscriber unpaid
#define TYPE_NOT_EXIST 0xFFFA    // Subscriber not found / tech mismatch
#define TYPE_ACC_OK    0xFFFB    // Access permitted

#define SERVER_PORT 8080
#define CLIENT_ID   0x01

#pragma pack(push, 1)

// Basic header to check packet type
typedef struct {
    unsigned short startID;
    unsigned char  clientID;
    unsigned short type;
} HEADER;

// Unified request/response packet
typedef struct {
    unsigned short startID;
    unsigned char  clientID;
    unsigned short type;
    unsigned char  segment;
    unsigned char  length;
    char           technology[3];    // "02", "03", "04", "05"
    char           subscriber[16];   // e.g. "408-554-6805"
    unsigned short endID;
} ACCESS_PACKET;

#pragma pack(pop)

// Database entry (one line from Verification_Database.txt)
typedef struct {
    char subscriber[16];
    char technology[3];
    int  paid;                       // 1 or 0
} DB_ENTRY;

#endif
