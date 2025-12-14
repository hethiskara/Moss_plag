#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PORT 9001
#define BUF_SIZE 1024

#define START_ID  0xFFFF
#define END_ID    0xFFFF

#define TYPE_DATA  0xFFF1
#define TYPE_ACK   0xFFF2
#define TYPE_REJ   0xFFF3

#define REJ_OUT_OF_SEQ   0xFFF4
#define REJ_LEN_MISMATCH 0xFFF5
#define REJ_END_MISSING  0xFFF6
#define REJ_DUPLICATE    0xFFF7

// packed structs to match exact byte layout
#pragma pack(push,1)
typedef struct {
    uint16_t start_id;   // 2
    uint8_t  client_id;  // 1
    uint16_t type;       // 2
    uint8_t  seg_no;     // 1
    uint8_t  length;     // 1
    char     payload[255]; // up to 255
    uint16_t end_id;     // 2
} DataPacket;

typedef struct {
    uint16_t start_id;
    uint8_t  client_id;
    uint16_t type;
    uint8_t  recv_seg;
    uint16_t end_id;
} AckPacket;

typedef struct {
    uint16_t start_id;
    uint8_t  client_id;
    uint16_t type;
    uint16_t rej_code;
    uint8_t  recv_seg;
    uint16_t end_id;
} RejectPacket;
#pragma pack(pop)

// helper to send ACK
void send_ack(int sockfd, struct sockaddr_in *cli, socklen_t len, uint8_t seg) {
    AckPacket a;
    a.start_id = htons(START_ID);
    a.client_id = 1;
    a.type = htons(TYPE_ACK);
    a.recv_seg = seg;
    a.end_id = htons(END_ID);
    sendto(sockfd, &a, sizeof(a), 0, (struct sockaddr*)cli, len);
}

// helper to send REJECT
void send_reject(int sockfd, struct sockaddr_in *cli, socklen_t len, uint8_t seg, uint16_t code) {
    RejectPacket r;
    r.start_id = htons(START_ID);
    r.client_id = 1;
    r.type = htons(TYPE_REJ);
    r.rej_code = htons(code);
    r.recv_seg = seg;
    r.end_id = htons(END_ID);
    sendto(sockfd, &r, sizeof(r), 0, (struct sockaddr*)cli, len);
}

// print incoming packet (for debugging/demo)
void debug_pkt(DataPacket *p) {
    uint16_t start = ntohs(p->start_id);
    uint16_t type = ntohs(p->type);
    uint16_t end = ntohs(p->end_id);
    printf("IN: start=0x%X type=0x%X seg=%d len=%d end=0x%X payload=\"%s\"\n",
           start, type, p->seg_no, p->length, end, p->payload);
}

int main() {
    int sockfd;
    struct sockaddr_in serv, cli;
    socklen_t cli_len = sizeof(cli);

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("socket"); exit(1); }

    memset(&serv, 0, sizeof(serv));
    serv.sin_family = AF_INET;
    serv.sin_addr.s_addr = INADDR_ANY;
    serv.sin_port = htons(PORT);

    if (bind(sockfd, (struct sockaddr*)&serv, sizeof(serv)) < 0) {
        perror("bind"); close(sockfd); exit(1);
    }

    printf("Server listening on port %d\n", PORT);

    uint8_t expected = 1;
    int first_batch_count = 0;

    while (1) {
        DataPacket pkt;
        ssize_t n = recvfrom(sockfd, &pkt, sizeof(pkt), 0, (struct sockaddr*)&cli, &cli_len);
        if (n < 0) { perror("recvfrom"); continue; }

        // decode network order fields
        uint16_t start = ntohs(pkt.start_id);
        uint16_t type  = ntohs(pkt.type);
        uint16_t end   = ntohs(pkt.end_id);

        // only handle DATA packets
        if (type != TYPE_DATA) continue;

        // debug print (optional)
        // debug_pkt(&pkt);

        // Case: missing start or end? If start wrong, ignore. If end wrong -> REJECT end missing
        if (start != START_ID) {
            // ignore badly framed packet
            printf("Received packet with bad START (ignored)\n");
            continue;
        }
        if (end != END_ID) {
            printf("Packet %d missing End of Packet identifier\n", pkt.seg_no);
            send_reject(sockfd, &cli, cli_len, pkt.seg_no, REJ_END_MISSING);
            continue;
        }

        // length mismatch?
        size_t actual_payload_len = strnlen(pkt.payload, sizeof(pkt.payload));
        if (pkt.length != actual_payload_len) {
            printf("Packet %d length mismatch (len field=%d actual=%zu)\n", pkt.seg_no, pkt.length, actual_payload_len);
            send_reject(sockfd, &cli, cli_len, pkt.seg_no, REJ_LEN_MISMATCH);
            continue;
        }

        // sequence checks: duplicate, out-of-sequence, or correct
        if (pkt.seg_no == expected) {
            // correct
            printf("ACK sent for packet %d\n", pkt.seg_no);
            send_ack(sockfd, &cli, cli_len, pkt.seg_no);
            expected++;
            // track first batch of 5 to reset expectation for phase 2
            if (first_batch_count < 5) {
                first_batch_count++;
                if (first_batch_count == 5) {
                    // after first 5 correct packets, reset expected to 1
                    // to accept the second batch which reuses segment numbers 1..5
                    expected = 1;
                    printf("First batch finished: resetting expected segment to 1 for Phase 2\n");
                }
            }
        } else if (pkt.seg_no < expected) {
            // duplicate
            printf("Packet %d duplicate (expected %d)\n", pkt.seg_no, expected);
            send_reject(sockfd, &cli, cli_len, pkt.seg_no, REJ_DUPLICATE);
        } else { // pkt.seg_no > expected
            // out of sequence
            printf("Packet %d out of sequence (expected %d)\n", pkt.seg_no, expected);
            send_reject(sockfd, &cli, cli_len, pkt.seg_no, REJ_OUT_OF_SEQ);
        }
    }

    close(sockfd);
    return 0;
}