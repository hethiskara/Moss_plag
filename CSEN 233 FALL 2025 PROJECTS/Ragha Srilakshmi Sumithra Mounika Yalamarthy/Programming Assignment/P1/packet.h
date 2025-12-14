// Ragha Yalamarty
// SCU ID: 07700012596

#ifndef PACKET_H
#define PACKET_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <stdint.h>

// ======================================================================
//                       CONSTANT DEFINITIONS
// ======================================================================

// Maximum payload size allowed in a data packet
#define MAX_POSSIBLE_PAYLOAD_SIZE 255

// Identifiers used to mark the beginning and end of any packet
#define STARTING_OF_PKT_ID 0xFFFF
#define ENDING_OF_PKT_ID 0xFFFF

// Packet category tags: DATA, ACK, or REJECT
#define PACKET_TYPEIS_DATA 0xFFF1
#define PACKET_TYPEIS_ACK 0xFFF2
#define PACKET_TYPEIS_REJECT 0xFFF3

// Reject codes specifying the reason for rejecting an incoming packet
#define REJECTING_OUT_OF_SEQUENCE 0xFFF4
#define REJECTING_LENGTH_MISMATCHED 0xFFF5
#define REJECTING_END_MISSING 0xFFF6
#define REJECTING_DUPLICATE 0xFFF7

// ======================================================================
//               PACKET FORMAT STRUCTURE DEFINITIONS
// ======================================================================

// Structure representing a DATA packet sent by client
typedef struct
{
    uint16_t starting_id;                    // Start identifier
    uint8_t id_of_client;                    // Client ID
    uint16_t type_of_packet;                 // Packet type (DATA)
    uint8_t no_of_segment;                   // Segment number
    uint8_t length_of_payload;               // Size of payload
    char payload[MAX_POSSIBLE_PAYLOAD_SIZE]; // Actual data payload
    uint16_t ending_id;                      // End identifier
} __attribute__((packed)) DataPkt;

// Structure representing an ACK packet returned by the server
typedef struct
{
    uint16_t starting_id;           // Start identifier
    uint8_t id_of_client;           // Client ID
    uint16_t type_of_packet;        // Packet type (ACK)
    uint8_t segment_no_of_received; // Segment acknowledged
    uint16_t ending_id;             // End identifier
} __attribute__((packed)) AckPkt;

// Structure representing a REJECT packet returned by the server
typedef struct
{
    uint16_t starting_id;           // Start identifier
    uint8_t id_of_client;           // Client ID
    uint16_t type_of_packet;        // Packet type (REJECT)
    uint16_t rejected_sub_code;     // Reject reason code
    uint8_t segment_no_of_received; // Segment that caused rejection
    uint16_t ending_id;             // End identifier
} __attribute__((packed)) RejectPkt;

// ======================================================================
//                     FUNCTION DECLARATION SECTION
// ======================================================================

void Make_DataPkt(uint8_t id_of_client,
                  DataPkt *data_pkt,
                  uint8_t no_of_segment,
                  const char *msg);

void Make_AckPkt(uint8_t id_of_client,
                 AckPkt *ack_pkt,
                 uint8_t no_of_segment);

void Make_RejectPkt(uint8_t id_of_client,
                    RejectPkt *reject_pkt,
                    uint16_t reject_code,
                    uint8_t no_of_segment);

void DataPkt_Printing(const DataPkt *data_pkt);
void AckPkt_Printing(const AckPkt *ack_pkt);
void RejectPkt_Printing(const RejectPkt *reject_pkt);

#endif
