#ifndef PROTOCOL_DEFS_H
#define PROTOCOL_DEFS_H

#include <stdint.h>
#include <arpa/inet.h>

// --- Protocol Constants ---
#define SOP_EOP_ID      0xFFFF  // Start/End of Packet Identifier
#define MAX_CLIENT_ID   0xFF    // Max Client ID
#define MAX_LENGTH      0xFF    // Max Payload Length
#define RETRY_LIMIT     3       // Max retransmissions
#define ACK_TIMEOUT_SEC 3       // ACK timer timeout in seconds

// --- Packet Types ---
#define TYPE_DATA       0XFFF1
#define TYPE_ACK        0XFFF2
#define TYPE_REJECT     0XFFF3

// --- Reject Sub Codes ---
#define R_OUT_OF_SEQ    0XFFF4
#define R_LEN_MISMATCH  0XFFF5
#define R_EOP_MISSING   0XFFF6
#define R_DUPLICATE     0XFFF7

// --- Packet Structures ---

// Data Packet (2 + 1 + 2 + 1 + 1 + 255 + 2 = 264 bytes max)
// Note: Fields are ordered for network byte order (big-endian)
typedef struct {
    uint16_t start_of_packet_id; // 0xFFFF
    uint8_t client_id;
    uint16_t type;               // 0XFFF1 (DATA)
    uint8_t segment_no;
    uint8_t length;              // Length of payload (max 255)
    char payload[MAX_LENGTH];    // Data payload
    uint16_t end_of_packet_id;   // 0xFFFF
} __attribute__((packed)) DataPacket; // '__attribute__((packed))' ensures no padding

// ACK Packet (2 + 1 + 2 + 1 + 2 = 8 bytes)
typedef struct {
    uint16_t start_of_packet_id; // 0xFFFF
    uint8_t client_id;
    uint16_t type;               // 0XFFF2 (ACK)
    uint8_t received_segment_no;
    uint16_t end_of_packet_id;   // 0xFFFF
} __attribute__((packed)) AckPacket;

// REJECT Packet (2 + 1 + 2 + 2 + 1 + 2 = 10 bytes)
typedef struct {
    uint16_t start_of_packet_id; // 0xFFFF
    uint8_t client_id;
    uint16_t type;               // 0XFFF3 (REJECT)
    uint16_t reject_sub_code;    // 0XFFF4 to 0XFFF7
    uint8_t received_segment_no;
    uint16_t end_of_packet_id;   // 0xFFFF
} __attribute__((packed)) RejectPacket;

#endif // PROTOCOL_DEFS_H