#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include "protocol.h"

// Convert subscriber number string (e.g., "408-554-6805") to 5-byte array
void subscriber_str_to_bytes(const char *subscriber_str, uint8_t *subscriber_bytes);

// Convert 5-byte subscriber number to string
void subscriber_bytes_to_str(const uint8_t *subscriber_bytes, char *subscriber_str, size_t len);

// Build access request packet
void build_access_request(access_request_packet *pkt, uint8_t client_id, 
                         uint8_t segment_no, uint8_t technology, 
                         const char *subscriber_no, const char *payload);

// Get payload length
int get_payload_len(const char *payload);

#endif

