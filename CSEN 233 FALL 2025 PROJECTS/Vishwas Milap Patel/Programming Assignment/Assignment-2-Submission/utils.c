#include "utils.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

void subscriber_str_to_bytes(const char *subscriber_str, uint8_t *subscriber_bytes) {
    // Remove dashes and convert to number
    char clean_str[20];
    int j = 0;
    for (int i = 0; subscriber_str[i] != '\0' && j < 19; i++) {
        if (subscriber_str[i] != '-') {
            clean_str[j++] = subscriber_str[i];
        }
    }
    clean_str[j] = '\0';
    
    // Convert to uint32_t (phone numbers fit in 32 bits)
    uint32_t num = (uint32_t)strtoul(clean_str, NULL, 10);
    
    // Store as 5 bytes (big-endian), with first byte as 0
    // Format: [0][MSB][byte2][byte3][LSB]
    subscriber_bytes[0] = 0;  // Most significant byte (always 0 for phone numbers)
    subscriber_bytes[1] = (num >> 24) & 0xFF;
    subscriber_bytes[2] = (num >> 16) & 0xFF;
    subscriber_bytes[3] = (num >> 8) & 0xFF;
    subscriber_bytes[4] = num & 0xFF;
}

void subscriber_bytes_to_str(const uint8_t *subscriber_bytes, char *subscriber_str, size_t len) {
    // Convert 5 bytes back to uint32_t (big-endian)
    uint32_t num = ((uint32_t)subscriber_bytes[1] << 24) |
                    ((uint32_t)subscriber_bytes[2] << 16) |
                    ((uint32_t)subscriber_bytes[3] << 8) |
                    (uint32_t)subscriber_bytes[4];
    
    // Format as XXX-XXX-XXXX
    // Extract: area code (first 3), exchange (next 3), number (last 4)
    uint32_t area = num / 10000000;
    uint32_t exchange = (num / 10000) % 1000;
    uint32_t number = num % 10000;
    
    snprintf(subscriber_str, len, "%03u-%03u-%04u", area, exchange, number);
}

void build_access_request(access_request_packet *pkt, uint8_t client_id, 
                         uint8_t segment_no, uint8_t technology, 
                         const char *subscriber_no, const char *payload) {
    pkt->start_id = START_OF_PKT;
    pkt->client_id = client_id;
    pkt->acc_per = ACC_PER;
    pkt->segment_no = segment_no;
    pkt->length = strlen(payload);
    pkt->technology = technology;
    subscriber_str_to_bytes(subscriber_no, pkt->subscriber_no);
    pkt->end_id = END_OF_PKT;
    strncpy(pkt->payload, payload, sizeof(pkt->payload) - 1);
    pkt->payload[sizeof(pkt->payload) - 1] = '\0';
}

int get_payload_len(const char *payload) {
    return strlen(payload);
}

