#ifndef PACKET_H
#define PACKET_H

#include <stdint.h>

#define START_ID 0xFFFF
#define END_ID   0xFFFF

// packet types
#define DATA_TYPE   0xFFF1
#define ACK_TYPE    0xFFF2
#define REJECT_TYPE 0xFFF3

// part 2 access permission request
#define ACC_PER     0xFFF8
#define NOT_PAID    0xFFF9      // subscriber exists, unpaid
#define NOT_EXIST   0xFFFA      // subscriber does not exist
#define ACCESS_OK   0xFFFB      // no issue, subscriber can access

// reject packet codes - part 1
#define REJ_OUT_OF_SEQ   0xFFF4
#define REJ_LEN_MISMATCH 0xFFF5
#define REJ_END_MISSING  0xFFF6
#define REJ_DUPLICATE    0xFFF7

// max payload size
#define MAX_PAYLOAD 255

// avoid compiler padding
#pragma pack(push, 1)

// PACKET FORMATS

// data packet format
typedef struct {
    uint16_t start_id;     
    uint8_t  client_id;
    uint16_t type;         // DATA_TYPE
    uint8_t  seg_no;
    uint8_t  length;       // bytes in payload
    char     payload[MAX_PAYLOAD];
    uint16_t end_id;   
} DataPacket;

// ack packet format
typedef struct {
    uint16_t start_id;
    uint8_t  client_id;
    uint16_t type;         // ACK_TYPE
    uint8_t  received_seg_no;
    uint16_t end_id;
} AckPacket;

// reject packet format
typedef struct {
    uint16_t start_id;
    uint8_t  client_id;
    uint16_t type;         // REJECT
    uint8_t  received_seg_no;
    uint16_t reject_code;  // reject reason with reject code
    uint16_t end_id;
} RejectPacket;

#pragma pack(pop)

#endif