#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define START_OF_PACKET_ID 0XFFFF
#define END_OF_PACKET_ID   0XFFFF

#define PACKET_TYPE_DATA   0XFFF1
#define PACKET_TYPE_ACK    0XFFF2
#define PACKET_TYPE_REJECT 0XFFF3

#define REJECT_OUT_OF_SEQUENCE    0XFFF4
#define REJECT_LENGTH_MISMATCH  0XFFF5
#define REJECT_END_OF_PACKET    0XFFF6
#define REJECT_DUPLICATE_PACKET 0XFFF7

#define SERVER_PORT 8080

#pragma pack(1)

struct DataPacket {
    uint16_t start_id;
    uint8_t  client_id;
    uint16_t packet_type;
    uint8_t  segment_no;
    uint8_t  length;
    char     payload[255];
    uint16_t end_id;
};

struct AckPacket {
    uint16_t start_id;
    uint8_t  client_id;
    uint16_t packet_type;
    uint8_t  segment_no;
    uint16_t end_id;
};

struct RejectPacket {
    uint16_t start_id;
    uint8_t  client_id;
    uint16_t packet_type;
    uint16_t sub_code;
    uint8_t  segment_no;
    uint16_t end_id;
};

#pragma pack(0)

#endif // PROTOCOL_H