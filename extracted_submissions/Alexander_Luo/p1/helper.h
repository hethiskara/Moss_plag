#ifndef CUSTOMPROTOCOL_H /* include guard */
#define CUSTOMPROTOCOL_H

// Debug flag
// #define DEBUGGING 0

// library includes
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>
#include <errno.h>

// Port and Hostname:
#define PORT 8080
#define HOSTNAME "localhost"

// Custom Protocol Meta-Settings
#define PACKET_GROUP_SIZE 5
#define ACK_TIMER_WAIT_TIME_MS 3000
#define ACK_TIMER_RETRY_COUNT 3
#define MAXLINE 1024
#define LINE_LENGTH 256
#define DEFAULT_VALUE 0
#define PACKET_OK 0

// Error Handling Testing:
#define ERR_OOS_MSG "Case 1: Out of Sequence"
#define ERR_LEN_MSG "Case 2: Length Mismatch"
#define ERR_END_MSG "Case 3: End of Packet Missing"
#define ERR_DUP_MSG "Case 4: Duplicate Packet"

// Custom Protocol Primitives
#define START_PACKET 0xFFFF
#define END_PACKET 0xFFFF
#define MAX_CLIENT_ID 0XFF
#define MAX_PACKET_SIZE 0xFF

// Custom Protocol Packet Types
typedef enum
{
    PACKET_DATA = 0xFFF1,
    PACKET_ACK,
    PACKET_REJECT
} PACKET_TYPE;
// Custom Protocol Reject Sub-Codes
typedef enum
{
    REJECT_OUT_OF_SEQUENCE = 0xFFF4,
    REJECT_LENGTH_MISMATCH,
    REJECT_END_OF_PACKET_MISSING,
    REJECT_DUPLICATE_PACKET
} REJECT_SUB_CODE;

// Custom Protocol Packet Structure Sizes
#define PACKET_DATA_PAYLOAD_SIZE 255
// Custom Protocol Packet Structures:
typedef struct
{
    uint16_t start_packet;
    uint8_t client_id;
    PACKET_TYPE packet_type;
    uint8_t segment_no;
    uint8_t length;
    char payload[PACKET_DATA_PAYLOAD_SIZE];
    uint16_t end_packet;
} __attribute__((packed)) data_packet_t; // Size 266

typedef struct
{
    uint16_t start_packet;
    uint8_t client_id;
    PACKET_TYPE packet_type;
    uint8_t received_segment_no;
    uint16_t end_packet;
} __attribute__((packed)) ack_packet_t; // Size 8

typedef struct
{
    uint16_t start_packet;
    uint8_t client_id;
    PACKET_TYPE packet_type;
    REJECT_SUB_CODE sub_code;
    uint8_t received_segment_no;
    uint16_t end_packet;
} __attribute__((packed)) reject_packet_t; // Size 10

/**
 * @brief Error function
 *
 * @param msg Error message
 */
void error(const char *msg);

uint16_t check_client_segment(bool *seq_active,
                              uint8_t *last_seg_no,
                              data_packet_t *curr_pkt,
                              data_packet_t *prev_pkt);

// Validating that packet is correct
bool is_valid_data_packet(data_packet_t *packet);
bool is_valid_ack_packet(ack_packet_t *packet);
bool is_valid_reject_packet(reject_packet_t *packet);

// Packet reset to default values. Clear payload array if it exists.
void reset_data_packet(data_packet_t *packet);
void reset_ack_packet(ack_packet_t *packet);
void reset_reject_packet(reject_packet_t *packet);

// Packet setters. Note: Should call reset() before setting values.
void update_data_packet(data_packet_t *packet, uint8_t client_id, uint8_t segment_no, uint8_t length, char *payload);
void update_ack_packet(ack_packet_t *packet, uint8_t client_id, uint8_t received_segment_no);
void update_reject_packet(reject_packet_t *packet, uint8_t client_id, REJECT_SUB_CODE sub_code, uint8_t received_segment_no);

#endif
