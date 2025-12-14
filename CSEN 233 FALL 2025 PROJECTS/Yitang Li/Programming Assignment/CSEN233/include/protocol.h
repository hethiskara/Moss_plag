#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

// Packet identifiers
#define SOP 0xFFFF
#define EOP 0xFFFF

#define MAX_CLIENT_ID 0xFF
#define MAX_LENGTH 0xFF

// Packet types
#define TYPE_DATA 0xFFF1
#define TYPE_ACK 0xFFF2
#define TYPE_REJECT 0xFFF3
#define TYPE_ACCESS_PERMISSION 0xFFF8
#define TYPE_NOT_PAID 0xFFF9
#define TYPE_NOT_EXIST 0xFFFA
#define TYPE_ACCESS_OK 0xFFFB

// Reject subcodes
#define REJECT_OUT_OF_SEQUENCE 0xFFF4
#define REJECT_LENGTH_MISMATCH 0xFFF5
#define REJECT_END_OF_PACKET_MISSING 0xFFF6
#define REJECT_DUPLICATE_PACKET 0xFFF7

#pragma pack(push, 1)

typedef struct {
    uint16_t start_id;
    uint8_t client_id;
    uint16_t type;
    uint8_t segment_no;
    uint8_t length;
    uint8_t payload[255];
    uint16_t end_id;
} data_packet_t;

typedef struct {
    uint16_t start_id;
    uint8_t client_id;
    uint16_t type;
    uint8_t received_segment_no;
    uint16_t end_id;
} ack_packet_t;

typedef struct {
    uint16_t start_id;
    uint8_t client_id;
    uint16_t type;
    uint16_t reject_code;
    uint8_t received_segment_no;
    uint16_t end_id;
} reject_packet_t;

typedef struct {
    uint16_t start_id;
    uint8_t client_id;
    uint16_t type;
    uint8_t segment_no;
    uint8_t length;
    uint8_t technology;
    uint8_t source_subscriber_no[5];
    uint16_t end_id;
} access_request_packet_t;

typedef struct {
    uint16_t start_id;
    uint8_t client_id;
    uint16_t type;
    uint8_t segment_no;
    uint8_t length;
    uint8_t technology;
    uint8_t source_subscriber_no[5];
    uint16_t end_id;
} not_paid_packet_t;

typedef struct {
    uint16_t start_id;
    uint8_t client_id;
    uint16_t type;
    uint8_t segment_no;
    uint8_t length;
    uint8_t technology;
    uint8_t source_subscriber_no[5];
    uint16_t end_id;
} not_exist_packet_t;

typedef struct {
    uint16_t start_id;
    uint8_t client_id;
    uint16_t type;
    uint8_t segment_no;
    uint8_t length;
    uint8_t technology;
    uint8_t source_subscriber_no[5];
    uint16_t end_id;
} access_ok_packet_t;

#pragma pack(pop)

#endif // PROTOCOL_H
