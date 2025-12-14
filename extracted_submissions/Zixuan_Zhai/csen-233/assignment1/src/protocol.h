/**
 * protocol.h
 * COEN 233 Programming Assignment 1
 * Custom UDP Protocol Definitions
 */

#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <arpa/inet.h>

/* Protocol Constants */
#define START_OF_PACKET     0xFFFF
#define END_OF_PACKET       0xFFFF

/* Packet Types */
#define DATA_PACKET         0xFFF1
#define ACK_PACKET          0xFFF2
#define REJECT_PACKET       0xFFF3

/* Reject Sub Codes */
#define REJECT_OUT_OF_SEQUENCE  0xFFF4
#define REJECT_LENGTH_MISMATCH  0xFFF5
#define REJECT_END_MISSING      0xFFF6
#define REJECT_DUPLICATE        0xFFF7

/* Maximum Sizes */
#define MAX_PAYLOAD_SIZE    255
#define MAX_CLIENT_ID       255
#define MAX_SEGMENT_NO      255

/* Packet Structure Sizes */
#define DATA_PACKET_HEADER_SIZE     7   /* start(2) + client_id(1) + type(2) + seg(1) + len(1) */
#define DATA_PACKET_TRAILER_SIZE    2   /* end(2) */
#define ACK_PACKET_SIZE             8   /* start(2) + client_id(1) + type(2) + seg(1) + end(2) */
#define REJECT_PACKET_SIZE          10  /* start(2) + client_id(1) + type(2) + subcode(2) + seg(1) + end(2) */

#define MAX_PACKET_SIZE     (DATA_PACKET_HEADER_SIZE + MAX_PAYLOAD_SIZE + DATA_PACKET_TRAILER_SIZE)

/* Default Network Parameters */
#define DEFAULT_PORT        12345
#define DEFAULT_HOST        "127.0.0.1"
#define ACK_TIMEOUT_SEC     3
#define MAX_RETRIES         3

/**
 * DATA Packet Structure
 * Format: [Start(2)] [ClientID(1)] [Type(2)] [SegNo(1)] [Len(1)] [Payload(0-255)] [End(2)]
 */
typedef struct {
    uint16_t start_id;      /* 0xFFFF */
    uint8_t  client_id;     /* Client identifier */
    uint16_t packet_type;   /* 0xFFF1 for DATA */
    uint8_t  segment_no;    /* Segment number */
    uint8_t  length;        /* Payload length */
    uint8_t  payload[MAX_PAYLOAD_SIZE];  /* Actual data */
    uint16_t end_id;        /* 0xFFFF */
} DataPacket;

/**
 * ACK Packet Structure
 * Format: [Start(2)] [ClientID(1)] [Type(2)] [SegNo(1)] [End(2)]
 */
typedef struct {
    uint16_t start_id;      /* 0xFFFF */
    uint8_t  client_id;     /* Client identifier */
    uint16_t packet_type;   /* 0xFFF2 for ACK */
    uint8_t  segment_no;    /* Acknowledged segment number */
    uint16_t end_id;        /* 0xFFFF */
} AckPacket;

/**
 * REJECT Packet Structure
 * Format: [Start(2)] [ClientID(1)] [Type(2)] [SubCode(2)] [SegNo(1)] [End(2)]
 */
typedef struct {
    uint16_t start_id;      /* 0xFFFF */
    uint8_t  client_id;     /* Client identifier */
    uint16_t packet_type;   /* 0xFFF3 for REJECT */
    uint16_t reject_subcode;/* Reason for rejection */
    uint8_t  segment_no;    /* Rejected segment number */
    uint16_t end_id;        /* 0xFFFF */
} RejectPacket;

/* Function Prototypes */

/**
 * Create a DATA packet in network byte order
 * Returns: size of packet in bytes
 */
int create_data_packet(uint8_t *buffer, uint8_t client_id, uint8_t segment_no, 
                       const uint8_t *payload, uint8_t payload_len);

/**
 * Create an ACK packet in network byte order
 * Returns: size of packet in bytes (always ACK_PACKET_SIZE)
 */
int create_ack_packet(uint8_t *buffer, uint8_t client_id, uint8_t segment_no);

/**
 * Create a REJECT packet in network byte order
 * Returns: size of packet in bytes (always REJECT_PACKET_SIZE)
 */
int create_reject_packet(uint8_t *buffer, uint8_t client_id, 
                        uint16_t reject_subcode, uint8_t segment_no);

/**
 * Parse incoming DATA packet from network byte order
 * Returns: 0 on success, -1 on parse error
 */
int parse_data_packet(const uint8_t *buffer, int buffer_len, DataPacket *packet);

/**
 * Parse incoming ACK packet from network byte order
 * Returns: 0 on success, -1 on parse error
 */
int parse_ack_packet(const uint8_t *buffer, int buffer_len, AckPacket *packet);

/**
 * Parse incoming REJECT packet from network byte order
 * Returns: 0 on success, -1 on parse error
 */
int parse_reject_packet(const uint8_t *buffer, int buffer_len, RejectPacket *packet);

/**
 * Validate DATA packet structure
 * Returns: 0 if valid, reject_subcode if invalid
 */
uint16_t validate_data_packet(const DataPacket *packet, int received_len);

/**
 * Get human-readable reject reason
 */
const char* get_reject_reason(uint16_t reject_subcode);

/**
 * Get packet type as string
 */
const char* get_packet_type_str(uint16_t packet_type);

#endif /* PROTOCOL_H */

