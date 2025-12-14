/*
Name: Diola Chryselle Dsouza
SCU ID: 07700024957
*/

#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#define PORT 8080
#define BUFFER_SIZE 4096

// Primitives
#define START_ID 0XFFFF
#define END_ID 0XFFFF
#define CLIENT_ID 0xFF
#define LENGTH 0xFF

// Packet Types
#define ACCESS_PERMISSION 0XFFF8
#define NOT_PAID 0XFFF9
#define NOT_EXIST 0XFFFA  
#define ACCESS_OK 0XFFFB

// Technologies
#define TECH2G 0x02
#define TECH3G 0x03
#define TECH4G 0x04
#define TECH5G 0x05

// Access Request Packet Structure (Access Permission)
typedef struct {
    uint16_t start_packet_id;
    uint8_t  client_id;
    uint16_t packet_type;  // ACCESS_PERMISSION
    uint8_t  segment_no;
    uint8_t  length;
    uint8_t  technology;
    uint64_t src_subscriber_no;
    uint16_t end_packet_id;
} AccessRequestPacket;

// Access Response Packet Structure (Subscriber not paid, subscriber does not exist - number not found or tech does not match, access permitted)
typedef struct {
    uint16_t start_packet_id;
    uint8_t  client_id;
    uint16_t packet_type;  // NOT_PAID, NOT_EXIST, or ACCESS_OK
    uint8_t  segment_no;
    uint8_t  length;
    uint8_t  technology;
    uint64_t src_subscriber_no;
    uint16_t end_packet_id;
} AccessResponsePacket;

#endif

