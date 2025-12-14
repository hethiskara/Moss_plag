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

//Primitives
#define START_ID 0XFFFF
#define END_ID 0XFFFF
#define CLIENT_ID 0xFF
#define LENGTH 0xFF
#define PAYLOAD 255

//Packet Types
#define DATA 0XFFF1 
#define ACK 0XFFF2 
#define REJECT 0XFFF3

//Reject sub codes
#define REJECT_OUT_OF_SEQUENCE 0XFFF4 
#define REJECT_LENGTH_MISMATCH 0XFFF5 
#define REJECT_END_MISSING 0XFFF6 
#define REJECT_DUPLICATE 0XFFF7

// Data Packet Structure
typedef struct {
    uint16_t start_packet_id;
    uint8_t  client_id;
    uint16_t packet_type;
    uint8_t  segment_no;
    uint8_t  length;
    char     payload[PAYLOAD];
    uint16_t end_packet_id;
} DataPacket;

// ACK (Acknowledge) Packet Structure
typedef struct {
    uint16_t start_packet_id;
    uint8_t  client_id;
    uint16_t packet_type;
    uint8_t  received_seg_no;
    uint16_t end_packet_id;
} AckPacket;

// Reject Packet Structure
typedef struct {
    uint16_t start_packet_id;
    uint8_t  client_id;
    uint16_t packet_type;
    uint16_t reject_subcode;
    uint8_t  received_seg_no;
    uint16_t end_packet_id;
} RejectPacket;

#endif

