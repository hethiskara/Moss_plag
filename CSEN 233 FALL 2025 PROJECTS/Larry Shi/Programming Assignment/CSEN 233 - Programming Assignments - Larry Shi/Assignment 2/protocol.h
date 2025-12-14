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
#define ACCESS_PACKET_LINE_NUMBER 4
#define DEFAULT_VALUE 0
#define START_OF_PACKET 0xFFFF
#define END_OF_PACKET 0xFFFF
#define MAX_ID 0xFF
#define ACC_PER 0xFFF8
#define MAX_LENGTH 0xFF
#define CORRECT_PACKET 0
#define MAX_SEQUENCE_NUMBER 0xFF
#define MAX_SUBSCRIBER_NUMBER 0xFFFFFFFF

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

// Subscriber access codes
typedef enum
{
    ACCESS_PER_CODE = 0xFFF8,
    NOT_PAID_CODE = 0xFFF9,
    NOT_EXIST_CODE = 0xFFFA,
    ACCESS_OK_CODE = 0xFFFB
} SUBSCRIBER_ACCESS_CODE;

// Technology Codes
typedef enum
{
    TECH_2G = 2,
    TECH_3G = 3,
    TECH_4G = 4,
    TECH_5G = 5
} TECHNOLOGY_TYPE;

//   Data packet structure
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

// Access packet structure
#define ACCESS_PAYLOAD_LENGTH 6
typedef struct
{
    UINT16 start_of_packet;
    UINT8 client_id;
    SUBSCRIBER_ACCESS_CODE access_code;
    UINT8 sequence_number;
    UINT8 length;
    TECHNOLOGY_TYPE technology;
    UINT32 subscriber_number;
    UINT16 end_of_packet;
} __attribute__((packed)) ACCESS_PACKET;

// Verification database structure
#define DATABASE_LINE_NUMBER 3
#define DATABASE_MAX_ENTRIES 0xFF
typedef struct{
    UINT32 subscriber_number;
    TECHNOLOGY_TYPE technology;
    bool paid;
}__attribute__((packed)) VERIFICATION_DATABASE;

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

// Setting packets
void set_data_packet(DATA_PACKET *packet, UINT8 client_id, UINT8 sequence_number, UINT8 length, char *payload);
void set_ack_packet(ACK_PACKET *packet, UINT8 client_id, UINT8 sequence_number);
void set_reject_packet(REJECT_PACKET *packet, UINT8 client_id, REJECT_SUB_CODE sub_code, UINT8 sequence_number);
void set_access_packet(ACCESS_PACKET *packet, UINT8 client_id, SUBSCRIBER_ACCESS_CODE access_code, UINT8 sequence_number,
                       TECHNOLOGY_TYPE technology, UINT32 subscriber_number);

// Resetting packets to default values
void reset_data_packet(DATA_PACKET *packet);
void reset_ack_packet(ACK_PACKET *packet);
void reset_reject_packet(REJECT_PACKET *packet);
void reset_access_packet(ACCESS_PACKET *packet);
#endif