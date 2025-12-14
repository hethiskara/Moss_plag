// protocol.h (Assignment 1)
// Kaicheng Luo 07700025177
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdio.h>

#define START_ID 0xFFFF        // Start of Packet ID
#define END_ID   0xFFFF        // End of Packet ID

// Packet types
#define TYPE_DATA   0xFFF1     // DATA packet
#define TYPE_ACK    0xFFF2     // ACK packet
#define TYPE_REJECT 0xFFF3     // REJECT packet

// Reject subcodes
#define REJECT_OUT_OF_SEQUENCE  0xFFF4
#define REJECT_LENGTH_MISMATCH  0xFFF5
#define REJECT_END_MISSING      0xFFF6
#define REJECT_DUPLICATE        0xFFF7

// Networking constants
#define SERVER_PORT 8080
#define CLIENT_ID   0x01

#define PAYLOAD_MAX 255

#pragma pack(push, 1)          // Ensure no padding in packet structures

// DATA packet format
typedef struct {
    unsigned short startID;     // 0xFFFF
    unsigned char  clientID;
    unsigned short type;        // TYPE_DATA
    unsigned char  segment;     // Segment number
    unsigned char  length;      // Payload length
    char           payload[PAYLOAD_MAX];
    unsigned short endID;       // 0xFFFF
} DATA_PACKET;

// ACK packet format
typedef struct {
    unsigned short startID;
    unsigned char  clientID;
    unsigned short type;        // TYPE_ACK
    unsigned char  segment;
    unsigned short endID;
} ACK_PACKET;

// REJECT packet format
typedef struct {
    unsigned short startID;
    unsigned char  clientID;
    unsigned short type;        // TYPE_REJECT
    unsigned short subcode;     // Reject reason
    unsigned char  segment;
    unsigned short endID;
} REJECT_PACKET;

// Generic header (used by client to quickly check packet type)
typedef struct {
    unsigned short startID;
    unsigned char  clientID;
    unsigned short type;
} HEADER;

#pragma pack(pop)

#endif
