#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define START_OF_PKT 0xFFFF
#define END_OF_PKT   0xFFFF

// Packet types
#define DATA_PKT     0xFFF1
#define ACK_PKT      0xFFF2
#define REJECT_PKT   0xFFF3

// Reject Subcodes
#define REJECT_OUT_OF_SEQUENCE  0xFFF4
#define REJECT_LENGTH_MISMATCH  0xFFF5
#define REJECT_END_MISSING      0xFFF6
#define REJECT_DUPLICATE        0xFFF7

// ---------------- PACKET STRUCTURES -----------------
// Pack structures to match exact byte layout (no padding)
#pragma pack(push, 1)

typedef struct {
    uint16_t start_id;
    uint8_t client_id;
    uint16_t type;
    uint8_t segment_no;   // 1 byte as per assignment
    uint8_t length;
    char payload[255];
    uint16_t end_id;
} data_packet;

typedef struct {
    uint16_t start_id;
    uint8_t client_id;
    uint16_t type;       // ACK
    uint8_t segment_no;   // 1 byte as per assignment
    uint16_t end_id;
} ack_packet;

typedef struct {
    uint16_t start_id;
    uint8_t client_id;
    uint16_t type;       // REJECT
    uint8_t segment_no;   // 1 byte as per assignment
    uint16_t subcode;
    uint16_t end_id;
} reject_packet;

#pragma pack(pop)

#endif
