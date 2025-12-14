/* packet.h
 *Program Assignment 2.
 * Kshama Girish Mannari
 * SCU ID: 07700025664

 */

#ifndef PACKET_H
#define PACKET_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Packet constants */
#define START_OF_PACKET 0xFFFF
#define END_OF_PACKET   0xFFFF

/* Packet types */
#define ACC_PER_CODE    0xFFF8 /* access permission request (client -> server) */
#define NOT_PAID_CODE   0xFFF9 /* server -> client */
#define NOT_EXIST_CODE  0xFFFA /* server -> client */
#define ACCESS_OK_CODE  0xFFFB /* server -> client */

/* Technology codes */
#define TECH_2G 0x02
#define TECH_3G 0x03
#define TECH_4G 0x04
#define TECH_5G 0x05

/* Sizes */
#define SUBSCRIBER_NO_BYTES 5 /* 40-bit on-wire */
#define BASE_PACKET_LEN (2 + 1 + 2 + 1 + 1 + 1 + SUBSCRIBER_NO_BYTES + 2) /* 15 bytes */

/* Utility: write uint16_t big-endian into buffer */
static inline void write_uint16_be(uint8_t *buf, uint16_t v) {
    buf[0] = (v >> 8) & 0xFF;
    buf[1] = v & 0xFF;
}

/* Utility: read uint16_t big-endian from buffer */
static inline uint16_t read_uint16_be(const uint8_t *buf) {
    return ((uint16_t)buf[0] << 8) | (uint16_t)buf[1];
}

/* Utility: write 40-bit (5 bytes) BE into buffer from uint64_t */
static inline void write_uint40_be(uint8_t *buf, uint64_t v) {
    /* store lowest 40 bits (v should fit) */
    buf[0] = (v >> 32) & 0xFF;
    buf[1] = (v >> 24) & 0xFF;
    buf[2] = (v >> 16) & 0xFF;
    buf[3] = (v >> 8)  & 0xFF;
    buf[4] = v & 0xFF;
}

/* Utility: read 40-bit BE into uint64_t */
static inline uint64_t read_uint40_be(const uint8_t *buf) {
    uint64_t v = 0;
    v |= (uint64_t)buf[0] << 32;
    v |= (uint64_t)buf[1] << 24;
    v |= (uint64_t)buf[2] << 16;
    v |= (uint64_t)buf[3] << 8;
    v |= (uint64_t)buf[4];
    return v;
}

/* Build access permission request packet
 * outbuf must be at least BASE_PACKET_LEN bytes.
 * Returns packet length (BASE_PACKET_LEN) on success, -1 on error.
 */
int build_access_request_packet(unsigned char *outbuf,
                                uint8_t client_id,
                                uint8_t segment_no,
                                uint8_t technology,
                                uint64_t subscriber_no /* fits in 40 bits */)
{
    if (!outbuf) return -1;
    uint8_t *p = outbuf;

    write_uint16_be(p, START_OF_PACKET); p += 2;
    *p++ = client_id;
    write_uint16_be(p, ACC_PER_CODE); p += 2;
    *p++ = segment_no;
    *p++ = (uint8_t)(1 + SUBSCRIBER_NO_BYTES); /* length: technology(1) + subscriberNo(5) */
    *p++ = technology;
    write_uint40_be(p, subscriber_no); p += SUBSCRIBER_NO_BYTES;
    write_uint16_be(p, END_OF_PACKET); p += 2;

    return (int)(p - outbuf);
}

/* Build response packet (Not Paid / Not Exist / Access OK)
 * outbuf must be at least BASE_PACKET_LEN bytes.
 * packet_type must be NOT_PAID_CODE / NOT_EXIST_CODE / ACCESS_OK_CODE
 * Returns packet length on success, -1 on error.
 */
int build_response_packet(unsigned char *outbuf,
                          uint8_t client_id,
                          uint16_t packet_type,
                          uint8_t segment_no,
                          uint8_t technology,
                          uint64_t subscriber_no)
{
    if (!outbuf) return -1;
    uint8_t *p = outbuf;

    write_uint16_be(p, START_OF_PACKET); p += 2;
    *p++ = client_id;
    write_uint16_be(p, packet_type); p += 2;
    *p++ = segment_no;
    *p++ = (uint8_t)(1 + SUBSCRIBER_NO_BYTES); /* length */
    *p++ = technology;
    write_uint40_be(p, subscriber_no); p += SUBSCRIBER_NO_BYTES;
    write_uint16_be(p, END_OF_PACKET); p += 2;

    return (int)(p - outbuf);
}

/* Parse packet: checks start/end markers and extracts fields.
 * inbuf length must be at least BASE_PACKET_LEN.
 *
 * On success, fills the out fields and returns 0. On failure returns -1.
 */
int parse_packet(const unsigned char *inbuf, size_t inlen,
                 uint8_t *out_client_id,
                 uint16_t *out_packet_type,
                 uint8_t *out_segment_no,
                 uint8_t *out_length,
                 uint8_t *out_technology,
                 uint64_t *out_subscriber_no)
{
    if (!inbuf || inlen < BASE_PACKET_LEN) return -1;
    const uint8_t *p = inbuf;

    uint16_t start = read_uint16_be(p); p += 2;
    if (start != START_OF_PACKET) return -1;

    if (out_client_id) *out_client_id = *p;
    p += 1;

    if (out_packet_type) *out_packet_type = read_uint16_be(p);
    p += 2;

    if (out_segment_no) *out_segment_no = *p;
    p += 1;

    if (out_length) *out_length = *p;
    p += 1;

    if (out_technology) *out_technology = *p;
    p += 1;

    if (out_subscriber_no) *out_subscriber_no = read_uint40_be(p);
    p += SUBSCRIBER_NO_BYTES;

    uint16_t end = read_uint16_be(p);
    if (end != END_OF_PACKET) return -1;

    return 0;
}

#endif /* PACKET_H */
