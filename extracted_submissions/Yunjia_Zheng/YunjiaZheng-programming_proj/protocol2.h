#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define START_OF_PACKET_ID 0XFFFF
#define END_OF_PACKET_ID   0XFFFF
#define SERVER_PORT 8080

#define PACKET_TYPE_ACC_PER 0XFFF8
#define PACKET_TYPE_NOT_PAID 0XFFF9
#define PACKET_TYPE_NOT_EXIST 0XFFFA
#define PACKET_TYPE_ACC_OK 0XFFFB

#pragma pack(1)

struct AccessPermissionPacket {
    uint16_t start_id;
    uint8_t  client_id;
    uint16_t packet_type;
    uint8_t  segment_no;
    uint8_t  length;
    uint8_t  technology;
    uint32_t subscriber_no;
    uint16_t end_id;
};

struct NotPaidPacket {
    uint16_t start_id;
    uint8_t  client_id;
    uint16_t packet_type;
    uint8_t  segment_no;
    uint8_t  length;
    uint8_t  technology;
    uint32_t subscriber_no;
    uint16_t end_id;
};

struct NotExistPacket {
    uint16_t start_id;
    uint8_t  client_id;
    uint16_t packet_type;
    uint8_t  segment_no;
    uint8_t  length;
    uint8_t  technology;
    uint32_t subscriber_no;
    uint16_t end_id;
};

struct AccessOKPacket {
    uint16_t start_id;
    uint8_t  client_id;
    uint16_t packet_type;
    uint8_t  segment_no;
    uint8_t  length;
    uint8_t  technology;
    uint32_t subscriber_no;
    uint16_t end_id;
};

#pragma pack(0)

#endif // PROTOCOL_H