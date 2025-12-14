/*
 * UDP client implementing the custom protocol for COEN 233 assignment 1.
 * Sends DATA packets and handles ACK and REJECT responses. Implements an
 * ack timer (3 seconds) and retransmit up to 3 times before giving up.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <time.h>

#define START_ID 0xFFFF
#define END_ID 0xFFFF

#define TYPE_DATA   0xFFF1
#define TYPE_ACK    0xFFF2
#define TYPE_REJECT 0xFFF3

#define REJ_OUT_OF_SEQUENCE 0xFFF4
#define REJ_LENGTH_MISMATCH 0xFFF5
#define REJ_END_MISSING     0xFFF6
#define REJ_DUPLICATE       0xFFF7

#define MAX_BUF 1024

// Build a DATA packet into buf, return length. If corrupt_mode is non-zero,
// apply a specific corruption: 1=out_of_seq, 2=length_mismatch, 3=missing_end, 4=duplicate_flag (no change here)
int build_data_packet(uint8_t *buf, uint8_t client_id, uint8_t seg_no, const char *payload, uint8_t length, int corrupt_mode) {
    int pos = 0;
    uint16_t start = htons(START_ID);
    uint16_t type = htons(TYPE_DATA);
    memcpy(buf + pos, &start, 2); pos += 2;
    buf[pos++] = client_id;
    memcpy(buf + pos, &type, 2); pos += 2;

    uint8_t seg = seg_no;
    uint8_t lenfield = length;
    if (corrupt_mode == 1) {
        // out of sequence: bump segment no by +1
        seg = seg_no + 1;
        printf("[CLIENT] (corrupt) sending out-of-sequence segment %d instead of %d\n", seg, seg_no);
    }
    if (corrupt_mode == 2) {
        // length mismatch: set length field to incorrect value
        lenfield = length + 5; // deliberately wrong
        printf("[CLIENT] (corrupt) sending length mismatch (field=%d actual=%d)\n", lenfield, length);
    }

    buf[pos++] = seg;
    buf[pos++] = lenfield;
    memcpy(buf + pos, payload, length); pos += length;

    if (corrupt_mode != 3) {
        uint16_t end = htons(END_ID);
        memcpy(buf + pos, &end, 2); pos += 2;
    } else {
        // missing end: do not append end bytes
        printf("[CLIENT] (corrupt) sending packet with missing END identifier\n");
    }

    return pos;
}

// wait for response with timeout_seconds; returns bytes received or 0 for timeout
ssize_t wait_for_response(int sock, uint8_t *buf, int bufsize, int timeout_seconds, struct sockaddr_in *from, socklen_t *fromlen) {
    fd_set rfds;
    struct timeval tv;
    FD_ZERO(&rfds);
    FD_SET(sock, &rfds);
    tv.tv_sec = timeout_seconds;
    tv.tv_usec = 0;
    int rv = select(sock + 1, &rfds, NULL, NULL, &tv);
    if (rv == -1) { perror("select"); return -1; }
    if (rv == 0) {
        return 0; // timeout
    }
    return recvfrom(sock, buf, bufsize, 0, (struct sockaddr*)from, fromlen);
}

void print_reject_reason(uint16_t code) {
    switch (code) {
        case REJ_OUT_OF_SEQUENCE: printf("REJECT: Out of sequence (0x%04X)\n", code); break;
        case REJ_LENGTH_MISMATCH: printf("REJECT: Length mismatch (0x%04X)\n", code); break;
        case REJ_END_MISSING:     printf("REJECT: End of packet missing (0x%04X)\n", code); break;
        case REJ_DUPLICATE:       printf("REJECT: Duplicate packet (0x%04X)\n", code); break;
        default: printf("REJECT: Unknown subcode 0x%04X\n", code); break;
    }
}

int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <server-ip> <server-port> <client-id (1-255)>\n", argv[0]);
        return 1;
    }
    const char *server_ip = argv[1];
    int port = atoi(argv[2]);
    int client_id = atoi(argv[3]);
    if (client_id <= 0 || client_id > 255) { fprintf(stderr, "client-id must be 1..255\n"); return 1; }

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(port);
    if (inet_pton(AF_INET, server_ip, &servaddr.sin_addr) != 1) { perror("inet_pton"); return 1; }

    uint8_t recvbuf[MAX_BUF];
    socklen_t addrlen = sizeof(servaddr);

    // Phase 1: send 5 correct packets
    printf("\n====== [CLIENT] Phase 1: sending 5 correct packets ====== \n\n");
    for (uint8_t seg = 1; seg <= 5; seg++) {
        char payload[256];
        snprintf(payload, sizeof(payload), "This is packet %d", seg);
        uint8_t payload_len = (uint8_t)strlen(payload);

        uint8_t sendbuf[512];
        int pktlen = build_data_packet(sendbuf, (uint8_t)client_id, seg, payload, payload_len, 0);

        int retries = 0;
        int got_response = 0;
        while (retries < 3 && !got_response) {
            ssize_t sent = sendto(sock, sendbuf, pktlen, 0, (struct sockaddr*)&servaddr, addrlen);
            if (sent < 0) { perror("sendto"); break; }
            printf("[CLIENT] Sent DATA segment %d (attempt %d)\n", seg, retries + 1);

            ssize_t r = wait_for_response(sock, recvbuf, sizeof(recvbuf), 3, &servaddr, &addrlen);
            if (r == 0) {
                // timeout
                retries++;
                printf("[CLIENT] ACK timer expired for segment %d (will retry)\n", seg);
                if (retries == 3) {
                    printf("Server does not respond\n");
                    close(sock);
                    return 1;
                }
            } else if (r < 0) {
                perror("recvfrom"); break;
            } else {
                // parse response
                uint16_t start; memcpy(&start, recvbuf, 2); start = ntohs(start);
                uint8_t r_client = recvbuf[2];
                uint16_t rtype; memcpy(&rtype, recvbuf + 3, 2); rtype = ntohs(rtype);
                if (rtype == TYPE_ACK) {
                    uint8_t rseg = recvbuf[5];
                    printf("[CLIENT] Received ACK for segment %d from server\n", rseg);
                    got_response = 1;
                } else if (rtype == TYPE_REJECT) {
                    uint16_t rejsub; memcpy(&rejsub, recvbuf + 5, 2); rejsub = ntohs(rejsub);
                    uint8_t rseg = recvbuf[7];
                    printf("[CLIENT] Received REJECT for segment %d: ", rseg);
                    print_reject_reason(rejsub);
                    got_response = 1; // don't retry on explicit reject
                }
            }
        }
    }

    // Phase 2: send 5 packets with errors (one correct, four with errors)
    printf("\n\n\n====== [CLIENT] Phase 2: sending 5 packets with injected errors ======\n\n\n");

    // We'll send: seg1 correct, seg2 out-of-sequence, seg3 length mismatch, seg4 missing end, seg5 duplicate (send seg5 twice)
    for (uint8_t seg = 1; seg <= 5; seg++) {
        char payload[256];
        snprintf(payload, sizeof(payload), "Phase2 packet %d", seg);
        uint8_t payload_len = (uint8_t)strlen(payload);
        int corrupt_mode = 0;
        if (seg == 2) corrupt_mode = 1; // out-of-sequence
        if (seg == 3) corrupt_mode = 2; // length mismatch
        if (seg == 4) corrupt_mode = 3; // missing end
        if (seg == 5) corrupt_mode = 0; // we'll simulate duplicate by sending twice

        uint8_t sendbuf[512];
        int pktlen = build_data_packet(sendbuf, (uint8_t)client_id, seg, payload, payload_len, corrupt_mode);

        int attempts = 0;
        int got_response = 0;
        while (attempts < 3 && !got_response) {
            ssize_t sent = sendto(sock, sendbuf, pktlen, 0, (struct sockaddr*)&servaddr, addrlen);
            if (sent < 0) { perror("sendto"); break; }
            printf("[CLIENT] Sent DATA segment %d (phase2, attempt %d)\n", seg, attempts + 1);

            ssize_t r = wait_for_response(sock, recvbuf, sizeof(recvbuf), 3, &servaddr, &addrlen);
            if (r == 0) {
                attempts++;
                printf("[CLIENT] ACK timer expired for segment %d (will retry)\n", seg);
                if (attempts == 3) {
                    printf("Server does not respond\n");
                    close(sock);
                    return 1;
                }
            } else if (r < 0) { perror("recvfrom"); break; }
            else {
                uint16_t start; memcpy(&start, recvbuf, 2); start = ntohs(start);
                uint8_t r_client = recvbuf[2];
                uint16_t rtype; memcpy(&rtype, recvbuf + 3, 2); rtype = ntohs(rtype);
                if (rtype == TYPE_ACK) {
                    uint8_t rseg = recvbuf[5];
                    printf("[CLIENT] Received ACK for segment %d from server\n", rseg);
                    got_response = 1;
                } else if (rtype == TYPE_REJECT) {
                    uint16_t rejsub; memcpy(&rejsub, recvbuf + 5, 2); rejsub = ntohs(rejsub);
                    uint8_t rseg = recvbuf[7];
                    printf("[CLIENT] Received REJECT for segment %d: ", rseg);
                    print_reject_reason(rejsub);
                    got_response = 1; // don't retry on explicit reject
                }
            }
        }

        // If seg 5 we also send a duplicate packet immediately to trigger duplicate handling
        if (seg == 5) {
            printf("[CLIENT] Sending duplicate of segment 5 to simulate duplicate\n");
            ssize_t sent = sendto(sock, sendbuf, pktlen, 0, (struct sockaddr*)&servaddr, addrlen);
            if (sent >= 0) {
                ssize_t r = wait_for_response(sock, recvbuf, sizeof(recvbuf), 3, &servaddr, &addrlen);
                if (r > 0) {
                    uint16_t rtype; memcpy(&rtype, recvbuf + 3, 2); rtype = ntohs(rtype);
                    if (rtype == TYPE_REJECT) {
                        uint16_t rejsub; memcpy(&rejsub, recvbuf + 5, 2); rejsub = ntohs(rejsub);
                        uint8_t rseg = recvbuf[7];
                        printf("[CLIENT] Received REJECT for duplicate segment %d: ", rseg);
                        print_reject_reason(rejsub);
                    } else if (rtype == TYPE_ACK) {
                        uint8_t rseg = recvbuf[5];
                        printf("[CLIENT] (duplicate) Received ACK for segment %d\n", rseg);
                    }
                } else if (r == 0) {
                    printf("[CLIENT] No response to duplicate send (timeout)\n");
                }
            }
        }
    }

    close(sock);
    printf("[CLIENT] Done\n");
    return 0;
}
