
#ifndef PROTOCOL_H
#define PROTOCOL_H

// include standard integer types
#include <stdint.h>

// define file names
#define INPUT_FILE "input.txt" // used by client
#define OUTPUT_FILE "output.txt" // used by server

// define protocol primitives

#define START_OF_PACKET_ID 0xFFFF
#define END_OF_PACKET_ID 0xFFFF
#define MAX_CLIENT_ID 0xFF // 255 decimal
#define MAX_LENGTH 0xFF // 255 decimal
#define MAX_PAYLOAD_SIZE 255 // maximum payload size

// packet types

#define PACKET_TYPE_DATA 0xFFF1
#define PACKET_TYPE_ACK 0xFFF2
#define PACKET_TYPE_REJECT 0xFFF3

// reject sub-codes

#define REJECT_OUT_OF_SEQUENCE 0xFFF4
#define REJECT_LENGTH_MISMATCH 0xFFF5
#define REJECT_END_OF_PACKET_MISSING 0xFFF6
#define REJECT_DUPLICATE_PACKET 0xFFF7

// to prevent the compiler from adding padding between struct fields (default)
// align everything to 1 byte boundaries
// ensures that the struct layout in memory matches the packet format
#pragma pack(push, 1)

typedef struct{
    uint16_t start_id; // 2 bytes (0xFFFF)
    uint8_t client_id; // 1 byte (0-255)
    uint16_t packet_type; // 2 bytes 
    uint8_t segment_no; // 1 byte
    uint8_t length; // 1 byte (0xFF max)
    uint8_t payload[MAX_PAYLOAD_SIZE]; // up to 255 bytes
    uint16_t end_id; // 2 bytes (0xFFFF)
} DataPacket;

typedef struct{
    uint16_t start_id; // 2 bytes (0xFFFF)
    uint8_t client_id; // 1 byte (0-255)
    uint16_t packet_type; // 2 bytes 
    uint8_t received_segment_no; // 1 byte
    uint16_t end_id; // 2 bytes (0xFFFF)
} AckPacket;

typedef struct{
    uint16_t start_id; // 2 bytes (0xFFFF)
    uint8_t client_id; // 1 byte (0-255)
    uint16_t packet_type; // 2 bytes 
    uint16_t reject_subcode; // 2 bytes
    uint8_t received_segment_no; // 1 byte
    uint16_t end_id; // 2 bytes (0xFFFF)
} RejectPacket;

// restore default compiler packing (padding behavior)
#pragma pack(pop)
#endif // PROTOCOL_H