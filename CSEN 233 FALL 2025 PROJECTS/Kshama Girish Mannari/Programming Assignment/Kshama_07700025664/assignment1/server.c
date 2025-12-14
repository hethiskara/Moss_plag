/* server.c
 *Program Assignment 1.
 * Kshama Girish Mannari
 * SCU ID: 07700025664
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>

#define SERVER_PORT 8080
#define BUF_SIZE 1024

// Protocol constants
#define START_ID 0xFFFF
#define END_ID   0xFFFF

#define TYPE_DATA   0xFFF1
#define TYPE_ACK    0xFFF2
#define TYPE_REJECT 0xFFF3

#define REJ_OUT_OF_SEQUENCE 0xFFF4
#define REJ_LENGTH_MISMATCH 0xFFF5
#define REJ_END_MISSING     0xFFF6
#define REJ_DUPLICATE       0xFFF7

// helpers to read/write big-endian uint16_t in buffer
static void put_u16(unsigned char *buf, int offset, uint16_t v) {
    uint16_t hv = htons(v);
    memcpy(buf + offset, &hv, 2);
}
static uint16_t get_u16(unsigned char *buf, int offset) {
    uint16_t hv;
    memcpy(&hv, buf + offset, 2);
    return ntohs(hv);
}

void send_ack(int sock, struct sockaddr_in *cliaddr, socklen_t addrlen,
              uint8_t client_id, uint16_t recv_seg) {
    unsigned char buf[16];
    int idx = 0;
    put_u16(buf, idx, START_ID); idx += 2;
    buf[idx++] = client_id;
    put_u16(buf, idx, TYPE_ACK); idx += 2;
    put_u16(buf, idx, recv_seg); idx += 2;
    put_u16(buf, idx, END_ID); idx += 2;
    sendto(sock, buf, 9, 0, (struct sockaddr*)cliaddr, addrlen);
    printf("Server -> Sent ACK for segment %u to client %u\n", recv_seg, client_id);
}

void send_reject(int sock, struct sockaddr_in *cliaddr, socklen_t addrlen,
                 uint8_t client_id, uint16_t rej_subcode, uint16_t recv_seg) {
    unsigned char buf[20];
    int idx = 0;
    put_u16(buf, idx, START_ID); idx += 2;
    buf[idx++] = client_id;
    put_u16(buf, idx, TYPE_REJECT); idx += 2;
    put_u16(buf, idx, rej_subcode); idx += 2;
    put_u16(buf, idx, recv_seg); idx += 2;
    put_u16(buf, idx, END_ID); idx += 2;
    sendto(sock, buf, 11, 0, (struct sockaddr*)cliaddr, addrlen);
    printf("Server -> Sent REJECT (0x%X) for segment %u to client %u\n", rej_subcode, recv_seg, client_id);
}

int main() 
{
    int sock;
    struct sockaddr_in servaddr, cliaddr;
    socklen_t len;
    unsigned char buffer[BUF_SIZE];

    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); exit(1); }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(SERVER_PORT);

    if (bind(sock, (struct sockaddr*)&servaddr, sizeof(servaddr)) < 0) {
        perror("bind");
        exit(1);
    }

    printf("Server listening on UDP port %d\n", SERVER_PORT);

    uint16_t expected_segment = 1; // server expects segments starting from 1
    // Keep track of last accepted segments to detect duplicates
    // For simplicity, we only track last accepted segment number
    uint16_t last_accepted = 0;

    while (1) {
        len = sizeof(cliaddr);
        ssize_t n = recvfrom(sock, buffer, BUF_SIZE, 0, (struct sockaddr*)&cliaddr, &len);
        if (n < 0) { perror("recvfrom"); continue; }
        if (n < 2 + 1 + 2 + 2 + 1 + 2) {
            // too small to be a valid packet (rough heuristic)
            printf("Server -> Received tiny packet, ignoring\n");
            continue;
        }

        int idx = 0;
        uint16_t start = get_u16(buffer, idx); idx += 2;
        uint8_t client_id = buffer[idx++];
        uint16_t pkt_type = get_u16(buffer, idx); idx += 2;

        if (pkt_type == TYPE_DATA) {
            uint16_t seg_no = get_u16(buffer, idx); idx += 2;
            uint8_t length_field = buffer[idx++];

            // payload length is n - header - end id (2 bytes)
            int payload_bytes = (int)n - idx - 2;
            unsigned char *payload = buffer + idx;
            idx += payload_bytes;
            uint16_t end = get_u16(buffer, idx);

            printf("Server -> Received DATA from client %u : seg=%u len_field=%u actual_payload=%d start=0x%X end=0x%X\n",
                   client_id, seg_no, length_field, payload_bytes, start, end);

            // Check start ID
            if (start != START_ID) {
                // Not explicitly in reject codes, but treat as end missing
                send_reject(sock, &cliaddr, len, client_id, REJ_END_MISSING, seg_no);
                continue;
            }

            // Case-3: missing end of packet identifier
            if (end != END_ID) {
                printf("Server -> Error: missing end of packet identifier for seg %u\n", seg_no);
                send_reject(sock, &cliaddr, len, client_id, REJ_END_MISSING, seg_no);
                continue;
            }

            // Case-2: length mismatch
            if ((int)length_field != payload_bytes) {
                printf("Server -> Error: length mismatch for seg %u (len_field=%u actual=%d)\n", seg_no, length_field, payload_bytes);
                send_reject(sock, &cliaddr, len, client_id, REJ_LENGTH_MISMATCH, seg_no);
                continue;
            }

            // Out of sequence or duplicate
            if (seg_no > expected_segment) {
                printf("Server -> Error: out of sequence packet (got %u, expected %u)\n", seg_no, expected_segment);
                send_reject(sock, &cliaddr, len, client_id, REJ_OUT_OF_SEQUENCE, seg_no);
                continue;
            } else if (seg_no < expected_segment) {
                // duplicate (or old) packet
                printf("Server -> Error: duplicate packet (got %u, expected %u)\n", seg_no, expected_segment);
                send_reject(sock, &cliaddr, len, client_id, REJ_DUPLICATE, seg_no);
                continue;
            } else {
                // correct
                last_accepted = seg_no;
                expected_segment++; // increment expected
                send_ack(sock, &cliaddr, len, client_id, seg_no);
                continue;
            }
        } else {
            // ignore other packet types at server (server expects DATA)
            printf("Server -> Received non-DATA packet, ignoring\n");
            continue;
        }
    }

    close(sock);
    return 0;
}