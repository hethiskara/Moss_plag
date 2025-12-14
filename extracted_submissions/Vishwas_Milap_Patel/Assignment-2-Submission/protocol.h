#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define START_OF_PKT 0xFFFF
#define END_OF_PKT   0xFFFF

// Packet types
#define ACC_PER       0xFFF8  // Access Permission request
#define NOT_PAID      0xFFF9  // Subscriber has not paid
#define NOT_EXIST     0xFFFA  // Subscriber does not exist
#define ACC_OK        0xFFFB  // Access permitted

// Technology codes
#define TECH_2G       0x02
#define TECH_3G       0x03
#define TECH_4G       0x04
#define TECH_5G       0x05

// ---------------- PACKET STRUCTURES -----------------

#pragma pack(push, 1)

// Access Permission Request Packet
// Bytes: 2 + 1 + 2 + 1 + 1 + 1 + 5 + 2 + payload
typedef struct {
    uint16_t start_id;           // 2 bytes: 0xFFFF
    uint8_t client_id;            // 1 byte: Max 0xFF
    uint16_t acc_per;             // 2 bytes: 0xFFF8
    uint8_t segment_no;           // 1 byte
    uint8_t length;               // 1 byte: Max 0xFF
    uint8_t technology;           // 1 byte: 02, 03, 04, 05
    uint8_t subscriber_no[5];     // 5 bytes: Max 0xFFFFFFFF (stored as 5 bytes)
    uint16_t end_id;              // 2 bytes: 0xFFFF
    char payload[255];            // Variable length payload
} access_request_packet;

// Response Packet (for Not Paid, Not Exist, Access OK)
// Bytes: 2 + 1 + 2 + 1 + 1 + 1 + 5 + 2 + payload
typedef struct {
    uint16_t start_id;           // 2 bytes: 0xFFFF
    uint8_t client_id;            // 1 byte: Max 0xFF
    uint16_t type;                // 2 bytes: 0xFFF9, 0xFFFA, or 0xFFFB
    uint8_t segment_no;           // 1 byte
    uint8_t length;               // 1 byte: Max 0xFF
    uint8_t technology;           // 1 byte: 02, 03, 04, 05
    uint8_t subscriber_no[5];     // 5 bytes: Max 0xFFFFFFFF
    uint16_t end_id;              // 2 bytes: 0xFFFF
    char payload[255];            // Variable length payload
} access_response_packet;

#pragma pack(pop)

#endif

