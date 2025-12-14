/*
Larry Shi
07700019497
*/
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>


// Packet details and primitives
#define PACKET_LINE_NUMBER 3
#define DEFAULT_VALUE 0
#define START_OF_PACKET 0xFFFF
#define END_OF_PACKET 0xFFFF
#define MAX_ID 0xFF
#define MAX_LENGTH 0xFF
#define CORRECT_PACKET 0
#define MAX_SEQUENCE_NUMBER 0xFF
// Packet types
typedef enum
{
    DATA_PACKET_CODE = 0xFFF1,
    ACK_PACKET_CODE = 0xFFF2,
    REJECT_PACKET_CODE = 0xFFF3
} PACKET_TYPE;

// Reject sub codes
typedef enum
{
    REJECT_OUT_OF_SEQUENCE = 0xFFF4,
    REJECT_LENGTH_MISMATCH = 0xFFF5,
    REJECT_END_OF_PACKET_MISSING = 0xFFF6,
    REJECT_DUPLICATE_PACKET = 0xFFF7
} REJECT_SUB_CODE;

// Data packet structure
#define MAX_PAYLOAD_LENGTH 255
typedef struct
{
    UINT16 start_of_packet;
    UINT8 client_id;
    PACKET_TYPE packet_type;
    UINT8 sequence_number;
    UINT8 length;
    char payload[MAX_PAYLOAD_LENGTH];
    UINT16 end_of_packet;
} __attribute__((packed)) DATA_PACKET;

// ACK packet structure
typedef struct
{
    UINT16 start_of_packet;
    UINT8 client_id;
    PACKET_TYPE packet_type;
    UINT8 sequence_number;
    UINT16 end_of_packet;
} __attribute__((packed)) ACK_PACKET;

// REJECT packet structure
typedef struct
{
    UINT16 start_of_packet;
    UINT8 client_id;
    PACKET_TYPE packet_type;
    REJECT_SUB_CODE sub_code;
    UINT8 sequence_number;
    UINT16 end_of_packet;
} __attribute__((packed)) REJECT_PACKET;

// Default port and hostname
#define DEFAULT_PORT 56562
#define DEFAULT_HOST_NAME "localhost"

// ACK timer settings
#define ACK_TIMER_TIMEOUT_MS 3000
#define ACK_TIMER_RETRIES 3

// Error handling information
#define ERROR_CLIENT 113
#define ERROR_OUT_OF_SEQUENCE_MESSAGE "Case 1: Received packet is out of sequence."
#define ERROR_LENGTH_MISMATCH_MESSAGE "Case 2: Received packet has a length mismatch."
#define ERROR_MISSING_END_IDENTIFIER_MESSAGE "Case 3: Received packet has a missing end of packet identifier."
#define ERROR_DUPLICATE_PACKET_MESSAGE "Case 4: Received packet has a duplicate sequence number."
#define TIMEOUT_CLIENT 114
#define MAX_SEQUENCE_CLIENT 115
// Setting packets
void set_data_packet(DATA_PACKET *packet, UINT8 client_id, UINT8 sequence_number, UINT8 length, char *payload);
void set_ack_packet(ACK_PACKET *packet, UINT8 client_id, UINT8 sequence_number);
void set_reject_packet(REJECT_PACKET *packet, UINT8 client_id, REJECT_SUB_CODE sub_code, UINT8 sequence_number);

// Resetting packets to default values
void reset_data_packet(DATA_PACKET *packet);
void reset_ack_packet(ACK_PACKET *packet);
void reset_reject_packet(REJECT_PACKET *packet);

#endif