#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/time.h>

#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 9001

#define START_ID  0xFFFF
#define END_ID    0xFFFF

#define TYPE_DATA 0xFFF1
#define TYPE_ACK  0xFFF2
#define TYPE_REJ  0xFFF3

#define REJ_OUT_OF_SEQ   0xFFF4
#define REJ_LEN_MISMATCH 0xFFF5
#define REJ_END_MISSING  0xFFF6
#define REJ_DUPLICATE    0xFFF7

#define ACK_TIMEOUT_SEC 3
#define MAX_RETRY 3

#pragma pack(push,1)
typedef struct {
    uint16_t start_id;
    uint8_t  client_id;
    uint16_t type;
    uint8_t  seg_no;
    uint8_t  length;
    char     payload[255];
    uint16_t end_id;
} DataPacket;

#pragma pack(pop)

#pragma pack(push,1)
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

void build_packet(DataPacket *p, uint8_t seg, const char *msg) {
    p->start_id = htons(START_ID);
    p->client_id = 1;
    p->type = htons(TYPE_DATA);
    p->seg_no = seg;
    strncpy(p->payload, msg, sizeof(p->payload)-1);
    p->payload[sizeof(p->payload)-1] = 0;
    p->length = (uint8_t)strlen(p->payload);
    p->end_id = htons(END_ID);
}

// decode and print server response bytes
// returns 1 if ACK received for this seg, 0 otherwise
int decode_response(char *buf, ssize_t n) {
    if (n < 6) return 0; // too small
    uint16_t start = ntohs(*(uint16_t*)(buf));
    uint16_t type  = ntohs(*(uint16_t*)(buf+3));

    if (type == TYPE_ACK) {
        // AckPacket layout: start(2) client(1) type(2) recv_seg(1) end(2)
        uint8_t seg = *(uint8_t*)(buf+5);
        printf("ACK received for packet %d\n", seg);
        return 1;
    } else if (type == TYPE_REJ) {
        // Reject: start(2) client(1) type(2) rej_code(2) recv_seg(1) end(2)
        uint16_t rej = ntohs(*(uint16_t*)(buf+5));
        uint8_t seg = *(uint8_t*)(buf+7);
        if (rej == REJ_OUT_OF_SEQ) printf("REJECT (OUT OF SEQUENCE) for packet %d\n", seg);
        else if (rej == REJ_LEN_MISMATCH) printf("REJECT (LENGTH MISMATCH) for packet %d\n", seg);
        else if (rej == REJ_END_MISSING) printf("REJECT (END MISSING) for packet %d\n", seg);
        else if (rej == REJ_DUPLICATE) printf("REJECT (DUPLICATE) for packet %d\n", seg);
        else printf("REJECT (code 0x%X) for packet %d\n", rej, seg);
        return 0;
    }
    return 0;
}

// send packet with ACK timeout/retry; on REJECT we decode and stop retrying that packet.
void send_with_retry(int sockfd, struct sockaddr_in *srv, socklen_t srvlen, DataPacket *pkt) {
    char buf[512];
    int tries = 0;
    while (tries < MAX_RETRY) {
        ssize_t sent = sendto(sockfd, pkt, sizeof(DataPacket), 0, (struct sockaddr*)srv, srvlen);
        if (sent < 0) { perror("sendto"); return; }

        // set recv timeout
        struct timeval tv; tv.tv_sec = ACK_TIMEOUT_SEC; tv.tv_usec = 0;
        setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof tv);

        ssize_t n = recvfrom(sockfd, buf, sizeof(buf), 0, NULL, NULL);
        if (n > 0) {
            // decode response
            int is_ack = decode_response(buf, n);
            if (is_ack) return; // done for this packet
            else return; // REJECT: print and stop retrying (assignment expects REJECT printed)
        } else {
            tries++;
            printf("Timeout for packet %d, retry %d\n", pkt->seg_no, tries);
        }
    }
    if (tries == MAX_RETRY) {
        printf("Server does not respond for packet %d\n", pkt->seg_no);
    }
}

int main() {
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("socket"); return 1; }

    struct sockaddr_in srv;
    memset(&srv,0,sizeof(srv));
    srv.sin_family = AF_INET;
    srv.sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, SERVER_IP, &srv.sin_addr);

    socklen_t srvlen = sizeof(srv);

    printf("\n=== PHASE 1: send 5 correct packets (1..5) ===\n");
    for (uint8_t i = 1; i <= 5; ++i) {
        DataPacket p;
        build_packet(&p, i, "Hello");
        send_with_retry(sockfd, &srv, srvlen, &p);
    }

    printf("\n=== PHASE 2: send 5 packets (1..5) again: 1 correct + 4 faulty ===\n");
    // Packet 1: correct
    DataPacket p1; build_packet(&p1, 1, "CorrectAgain");
    send_with_retry(sockfd, &srv, srvlen, &p1);

    // Packet 2: length mismatch (set length wrong)
    DataPacket p2; build_packet(&p2, 2, "BadLength");
    p2.length = p2.length + 5;   // corrupt length field
    send_with_retry(sockfd, &srv, srvlen, &p2);

    // Packet 3: missing end-of-packet identifier (corrupt end)
    DataPacket p3; build_packet(&p3, 3, "BadEnd");
    p3.end_id = htons(0x0000);   // wrong end ID
    send_with_retry(sockfd, &srv, srvlen, &p3);

    // Packet 4: duplicate (same seg_no as packet 1)
    DataPacket p4; build_packet(&p4, 1, "Duplicate");
    send_with_retry(sockfd, &srv, srvlen, &p4);

    // Packet 5: out-of-sequence (send a high segment number)
    DataPacket p5; build_packet(&p5, 20, "OutOfSeq");
    send_with_retry(sockfd, &srv, srvlen, &p5);

    close(sockfd);
    return 0;
}