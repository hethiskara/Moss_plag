/*
 * Simple UDP server implementing the custom protocol for COEN 233 assignment 1.
 * Listens on a port, receives DATA packets, validates them (sequence, length, end
 * identifier, duplicates) and responds with ACK or REJECT packets with appropriate
 * subcodes.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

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

static void send_ack(int sock, struct sockaddr_in *cliaddr, socklen_t addrlen, uint8_t client_id, uint8_t seg_no) {
    uint8_t buf[8];
    uint16_t start = htons(START_ID);
    uint16_t type = htons(TYPE_ACK);
    uint16_t end = htons(END_ID);
    int pos = 0;
    memcpy(buf + pos, &start, 2); pos += 2;
    buf[pos++] = client_id;
    memcpy(buf + pos, &type, 2); pos += 2;
    buf[pos++] = seg_no;
    memcpy(buf + pos, &end, 2); pos += 2;
    sendto(sock, buf, pos, 0, (struct sockaddr*)cliaddr, addrlen);
    printf("[SERVER] Sent ACK for segment %d to client %d\n", seg_no, client_id);
}

static void send_reject(int sock, struct sockaddr_in *cliaddr, socklen_t addrlen, uint8_t client_id, uint16_t rej_code, uint8_t seg_no) {
    uint8_t buf[10];
    uint16_t start = htons(START_ID);
    uint16_t type = htons(TYPE_REJECT);
    uint16_t rej = htons(rej_code);
    uint16_t end = htons(END_ID);
    int pos = 0;
    memcpy(buf + pos, &start, 2); pos += 2;
    buf[pos++] = client_id;
    memcpy(buf + pos, &type, 2); pos += 2;
    memcpy(buf + pos, &rej, 2); pos += 2;
    buf[pos++] = seg_no;
    memcpy(buf + pos, &end, 2); pos += 2;
    sendto(sock, buf, pos, 0, (struct sockaddr*)cliaddr, addrlen);
    printf("[SERVER] Sent REJECT (0x%04X) for segment %d to client %d\n", rej_code, seg_no, client_id);
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        return 1;
    }
    int port = atoi(argv[1]);

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    struct sockaddr_in servaddr, cliaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(port);

    if (bind(sock, (struct sockaddr*)&servaddr, sizeof(servaddr)) < 0) { perror("bind"); return 1; }

    printf("[SERVER] Listening on port %d\n", port);

    uint8_t buf[MAX_BUF];
    socklen_t len = sizeof(cliaddr);
    int expected_seg = 1; // expect segments starting at 1
    while (1) {
        ssize_t n = recvfrom(sock, buf, sizeof(buf), 0, (struct sockaddr*)&cliaddr, &len);
        if (n < 0) { perror("recvfrom"); break; }

        printf("[SERVER] Received %zd bytes\n", n);

        if (n < 8) { // minimal sanity size
            printf("[SERVER] Packet too short, ignoring\n");
            continue;
        }

        int pos = 0;
        uint16_t start;
        memcpy(&start, buf + pos, 2); pos += 2;
        start = ntohs(start);

        uint8_t client_id = buf[pos++];

        uint16_t ptype;
        memcpy(&ptype, buf + pos, 2); pos += 2;
        ptype = ntohs(ptype);

        if (ptype != TYPE_DATA) {
            printf("[SERVER] Non-DATA packet received (type 0x%04X) - ignoring\n", ptype);
            continue;
        }

        uint8_t seg_no = buf[pos++];
        uint8_t length = buf[pos++];

        int payload_len = length;
        int remaining = n - pos;

        // Check end identifier present at the end
        int end_present = 0;
        if (n >= 2) {
            uint16_t end;
            memcpy(&end, buf + n - 2, 2);
            end = ntohs(end);
            if (end == END_ID) end_present = 1;
        }

        if (!end_present) {
            send_reject(sock, &cliaddr, len, client_id, REJ_END_MISSING, seg_no);
            continue;
        }

        // compute actual payload length (exclude end 2 bytes)
        int actual_payload = n - pos - 2; // subtract end

        if (actual_payload != payload_len) {
            send_reject(sock, &cliaddr, len, client_id, REJ_LENGTH_MISMATCH, seg_no);
            continue;
        }

        // Out of sequence or duplicate
        if (seg_no == expected_seg) {
            // OK
            printf("[SERVER] Received expected segment %d (client %d)\n", seg_no, client_id);
            send_ack(sock, &cliaddr, len, client_id, seg_no);
            expected_seg++;
            if (expected_seg > 5) expected_seg = 1; // wrap for repeat tests
        } else if (seg_no > expected_seg) {
            // out of sequence
            send_reject(sock, &cliaddr, len, client_id, REJ_OUT_OF_SEQUENCE, seg_no);
        } else { // seg_no < expected_seg
            // duplicate
            send_reject(sock, &cliaddr, len, client_id, REJ_DUPLICATE, seg_no);
        }
    }

    close(sock);
    return 0;
}
