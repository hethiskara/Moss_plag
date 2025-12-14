/**
 * protocol.c
 * COEN 233 Programming Assignment 1
 * Protocol Implementation
 */

#include "protocol.h"
#include <string.h>
#include <stdio.h>

/**
 * Create a DATA packet in network byte order
 */
int create_data_packet(uint8_t *buffer, uint8_t client_id, uint8_t segment_no,
                       const uint8_t *payload, uint8_t payload_len) {
    int offset = 0;
    uint16_t temp16;
    
    /* Start of packet identifier */
    temp16 = htons(START_OF_PACKET);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    /* Client ID */
    buffer[offset++] = client_id;
    
    /* Packet type */
    temp16 = htons(DATA_PACKET);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    /* Segment number */
    buffer[offset++] = segment_no;
    
    /* Length */
    buffer[offset++] = payload_len;
    
    /* Payload */
    if (payload_len > 0) {
        memcpy(buffer + offset, payload, payload_len);
        offset += payload_len;
    }
    
    /* End of packet identifier */
    temp16 = htons(END_OF_PACKET);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    return offset;
}

/**
 * Create an ACK packet in network byte order
 */
int create_ack_packet(uint8_t *buffer, uint8_t client_id, uint8_t segment_no) {
    int offset = 0;
    uint16_t temp16;
    
    /* Start of packet identifier */
    temp16 = htons(START_OF_PACKET);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    /* Client ID */
    buffer[offset++] = client_id;
    
    /* Packet type */
    temp16 = htons(ACK_PACKET);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    /* Segment number */
    buffer[offset++] = segment_no;
    
    /* End of packet identifier */
    temp16 = htons(END_OF_PACKET);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    return offset;
}

/**
 * Create a REJECT packet in network byte order
 */
int create_reject_packet(uint8_t *buffer, uint8_t client_id,
                        uint16_t reject_subcode, uint8_t segment_no) {
    int offset = 0;
    uint16_t temp16;
    
    /* Start of packet identifier */
    temp16 = htons(START_OF_PACKET);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    /* Client ID */
    buffer[offset++] = client_id;
    
    /* Packet type */
    temp16 = htons(REJECT_PACKET);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    /* Reject sub code */
    temp16 = htons(reject_subcode);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    /* Segment number */
    buffer[offset++] = segment_no;
    
    /* End of packet identifier */
    temp16 = htons(END_OF_PACKET);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    return offset;
}

/**
 * Parse incoming DATA packet from network byte order
 */
int parse_data_packet(const uint8_t *buffer, int buffer_len, DataPacket *packet) {
    int offset = 0;
    uint16_t temp16;
    
    /* Minimum size check */
    if (buffer_len < DATA_PACKET_HEADER_SIZE + DATA_PACKET_TRAILER_SIZE) {
        return -1;
    }
    
    /* Parse start identifier */
    memcpy(&temp16, buffer + offset, 2);
    packet->start_id = ntohs(temp16);
    offset += 2;
    
    /* Parse client ID */
    packet->client_id = buffer[offset++];
    
    /* Parse packet type */
    memcpy(&temp16, buffer + offset, 2);
    packet->packet_type = ntohs(temp16);
    offset += 2;
    
    /* Parse segment number */
    packet->segment_no = buffer[offset++];
    
    /* Parse length */
    packet->length = buffer[offset++];
    
    /* Check if buffer has enough data for payload + end marker */
    if (buffer_len < offset + packet->length + 2) {
        return -1;
    }
    
    /* Parse payload */
    if (packet->length > 0) {
        memcpy(packet->payload, buffer + offset, packet->length);
    }
    offset += packet->length;
    
    /* Parse end identifier */
    memcpy(&temp16, buffer + offset, 2);
    packet->end_id = ntohs(temp16);
    offset += 2;
    
    return 0;
}

/**
 * Parse incoming ACK packet from network byte order
 */
int parse_ack_packet(const uint8_t *buffer, int buffer_len, AckPacket *packet) {
    int offset = 0;
    uint16_t temp16;
    
    if (buffer_len != ACK_PACKET_SIZE) {
        return -1;
    }
    
    /* Parse start identifier */
    memcpy(&temp16, buffer + offset, 2);
    packet->start_id = ntohs(temp16);
    offset += 2;
    
    /* Parse client ID */
    packet->client_id = buffer[offset++];
    
    /* Parse packet type */
    memcpy(&temp16, buffer + offset, 2);
    packet->packet_type = ntohs(temp16);
    offset += 2;
    
    /* Parse segment number */
    packet->segment_no = buffer[offset++];
    
    /* Parse end identifier */
    memcpy(&temp16, buffer + offset, 2);
    packet->end_id = ntohs(temp16);
    offset += 2;
    
    return 0;
}

/**
 * Parse incoming REJECT packet from network byte order
 */
int parse_reject_packet(const uint8_t *buffer, int buffer_len, RejectPacket *packet) {
    int offset = 0;
    uint16_t temp16;
    
    if (buffer_len != REJECT_PACKET_SIZE) {
        return -1;
    }
    
    /* Parse start identifier */
    memcpy(&temp16, buffer + offset, 2);
    packet->start_id = ntohs(temp16);
    offset += 2;
    
    /* Parse client ID */
    packet->client_id = buffer[offset++];
    
    /* Parse packet type */
    memcpy(&temp16, buffer + offset, 2);
    packet->packet_type = ntohs(temp16);
    offset += 2;
    
    /* Parse reject sub code */
    memcpy(&temp16, buffer + offset, 2);
    packet->reject_subcode = ntohs(temp16);
    offset += 2;
    
    /* Parse segment number */
    packet->segment_no = buffer[offset++];
    
    /* Parse end identifier */
    memcpy(&temp16, buffer + offset, 2);
    packet->end_id = ntohs(temp16);
    offset += 2;
    
    return 0;
}

/**
 * Validate DATA packet structure
 * Returns: 0 if valid, reject_subcode if invalid
 */
uint16_t validate_data_packet(const DataPacket *packet, int received_len) {
    int expected_len;
    
    /* Check start marker */
    if (packet->start_id != START_OF_PACKET) {
        return 0; /* Invalid packet, but no specific reject code */
    }
    
    /* Check length mismatch FIRST - if length is wrong, end marker position will be wrong too */
    expected_len = DATA_PACKET_HEADER_SIZE + packet->length + DATA_PACKET_TRAILER_SIZE;
    if (received_len != expected_len) {
        return REJECT_LENGTH_MISMATCH;
    }
    
    /* Check end marker - only check if length is correct */
    if (packet->end_id != END_OF_PACKET) {
        return REJECT_END_MISSING;
    }
    
    return 0; /* Valid */
}

/**
 * Get human-readable reject reason
 */
const char* get_reject_reason(uint16_t reject_subcode) {
    switch (reject_subcode) {
        case REJECT_OUT_OF_SEQUENCE:
            return "Out of Sequence";
        case REJECT_LENGTH_MISMATCH:
            return "Length Mismatch";
        case REJECT_END_MISSING:
            return "End of Packet Missing";
        case REJECT_DUPLICATE:
            return "Duplicate Packet";
        default:
            return "Unknown Error";
    }
}

/**
 * Get packet type as string
 */
const char* get_packet_type_str(uint16_t packet_type) {
    switch (packet_type) {
        case DATA_PACKET:
            return "DATA";
        case ACK_PACKET:
            return "ACK";
        case REJECT_PACKET:
            return "REJECT";
        default:
            return "UNKNOWN";
    }
}

