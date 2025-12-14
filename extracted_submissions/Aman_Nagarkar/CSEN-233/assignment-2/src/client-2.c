/*
 * UDP client (assignment-2) implementing the 'second part' behavior: send five
 * packets where one is correct and four have simulated errors. Handles ACKs,
 * REJECTs, 3-second ack timer, and up to 3 retries per packet.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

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

// Build a DATA packet into buf. corrupt_mode: 0=ok,1=out_of_seq,2=length_mismatch,3=missing_end
int build_data_packet(uint8_t *buf, uint8_t client_id, uint8_t seg_no, const char *payload, uint8_t length, int corrupt_mode) {
    int pos = 0;
    uint16_t start = htons(START_ID);
    uint16_t type = htons(TYPE_DATA);
    memcpy(buf + pos, &start, 2); pos += 2;
    buf[pos++] = client_id;
    memcpy(buf + pos, &type, 2); pos += 2;

    uint8_t seg = seg_no;
    uint8_t lenfield = length;
    if (corrupt_mode == 1) seg = seg_no + 1; // out of sequence
    if (corrupt_mode == 2) lenfield = length + 5; // length mismatch

    buf[pos++] = seg;
    buf[pos++] = lenfield;
    memcpy(buf + pos, payload, length); pos += length;

    if (corrupt_mode != 3) {
        uint16_t end = htons(END_ID);
        memcpy(buf + pos, &end, 2); pos += 2;
    }

    return pos;
}

ssize_t wait_for_response(int sock, uint8_t *buf, int bufsize, int timeout_seconds, struct sockaddr_in *from, socklen_t *fromlen) {
    fd_set rfds;
    struct timeval tv;
    FD_ZERO(&rfds);
    FD_SET(sock, &rfds);
    tv.tv_sec = timeout_seconds;
    tv.tv_usec = 0;
    int rv = select(sock + 1, &rfds, NULL, NULL, &tv);
    if (rv == -1) { perror("select"); return -1; }
    if (rv == 0) return 0;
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
        fprintf(stderr, "Usage: %s <server-ip> <server-port> <client-id>\n", argv[0]);
        return 1;
    }
    const char *server_ip = argv[1];
    int port = atoi(argv[2]);
    int client_id = atoi(argv[3]);

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(port);
    if (inet_pton(AF_INET, server_ip, &servaddr.sin_addr) != 1) { perror("inet_pton"); return 1; }

    uint8_t recvbuf[MAX_BUF];
    socklen_t addrlen = sizeof(servaddr);

    printf("[CLIENT-2] Sending 5 packets (1 correct, 4 with errors) to %s:%d\n", server_ip, port);

    for (uint8_t seg = 1; seg <= 5; seg++) {
        char payload[256];
        snprintf(payload, sizeof(payload), "Assignment2 packet %d", seg);
        uint8_t payload_len = (uint8_t)strlen(payload);

        int corrupt_mode = 0;
        if (seg == 2) corrupt_mode = 1; // out-of-sequence
        if (seg == 3) corrupt_mode = 2; // length mismatch
        if (seg == 4) corrupt_mode = 3; // missing end
        // seg 5 will be used to test duplicate by sending twice

        uint8_t sendbuf[512];
        int pktlen = build_data_packet(sendbuf, (uint8_t)client_id, seg, payload, payload_len, corrupt_mode);

        int attempts = 0;
        int got_response = 0;
        while (attempts < 3 && !got_response) {
            ssize_t sent = sendto(sock, sendbuf, pktlen, 0, (struct sockaddr*)&servaddr, addrlen);
            if (sent < 0) { perror("sendto"); break; }
            printf("[CLIENT-2] Sent DATA segment %d (attempt %d)\n", seg, attempts + 1);

            ssize_t r = wait_for_response(sock, recvbuf, sizeof(recvbuf), 3, &servaddr, &addrlen);
            if (r == 0) {
                attempts++;
                printf("[CLIENT-2] ACK timer expired for segment %d (will retry)\n", seg);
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
                    printf("[CLIENT-2] Received ACK for segment %d\n", rseg);
                    got_response = 1;
                } else if (rtype == TYPE_REJECT) {
                    uint16_t rejsub; memcpy(&rejsub, recvbuf + 5, 2); rejsub = ntohs(rejsub);
                    uint8_t rseg = recvbuf[7];
                    printf("[CLIENT-2] Received REJECT for segment %d: ", rseg);
                    print_reject_reason(rejsub);
                    got_response = 1; // don't retry when explicit reject
                }
            }
        }

        if (seg == 5) {
            // send duplicate immediately
            printf("[CLIENT-2] Sending duplicate of segment 5 to trigger duplicate handling\n");
            ssize_t sent = sendto(sock, sendbuf, pktlen, 0, (struct sockaddr*)&servaddr, addrlen);
            if (sent >= 0) {
                ssize_t r = wait_for_response(sock, recvbuf, sizeof(recvbuf), 3, &servaddr, &addrlen);
                if (r > 0) {
                    uint16_t rtype; memcpy(&rtype, recvbuf + 3, 2); rtype = ntohs(rtype);
                    if (rtype == TYPE_REJECT) {
                        uint16_t rejsub; memcpy(&rejsub, recvbuf + 5, 2); rejsub = ntohs(rejsub);
                        uint8_t rseg = recvbuf[7];
                        printf("[CLIENT-2] Received REJECT for duplicate segment %d: ", rseg);
                        print_reject_reason(rejsub);
                    } else if (rtype == TYPE_ACK) {
                        uint8_t rseg = recvbuf[5];
                        printf("[CLIENT-2] (duplicate) Received ACK for segment %d\n", rseg);
                    }
                } else if (r == 0) {
                    printf("[CLIENT-2] No response to duplicate send (timeout)\n");
                }
            }
        }
    }

    close(sock);
    printf("[CLIENT-2] Done\n");
    return 0;
}
