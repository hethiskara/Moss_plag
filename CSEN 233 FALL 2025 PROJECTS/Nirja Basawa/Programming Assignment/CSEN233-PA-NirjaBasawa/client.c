// client.c
// Nirja Basawa
// SCU ID: 07700009598
// compile --> gcc -o client client.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "packet.h"

#define SERVER_PORT 8080
#define SERVER_IP   "127.0.0.1"

// wait for ACK or REJECT 
// return 1 if ack/reject received, 0 if timeout, -1 if recv() error
int wait_for_ack(int sockfd, AckPacket *ack, int timeout_sec) {
    fd_set fds;
    struct timeval tv;

    FD_ZERO(&fds);
    FD_SET(sockfd, &fds);

    tv.tv_sec = timeout_sec;
    tv.tv_usec = 0;

    int rv = select(sockfd + 1, &fds, NULL, NULL, &tv);
    if (rv == -1) return -1;    // error
    if (rv == 0) return 0;      // timeout

    // socket receives data into ack buffer
    int n = recv(sockfd, ack, sizeof(*ack), 0);
    return n > 0 ? 1 : -1;
}

// send packet by building a contiguous send buffer
void send_packet_and_wait(int sockfd, struct sockaddr_in *serv_addr, DataPacket *packet) {
    socklen_t addr_len = sizeof(*serv_addr);
    int attempts = 0;
    int acked = 0;

    while (attempts < 3 && !acked) {
        // total packet size: header (7) + payload (packet->length) + end_id (2)
        int packet_size = 7 + packet->length + 2;
        uint8_t *buf = malloc(packet_size);
        if (!buf) { perror("malloc"); return; }

        // start_id (2 bytes, network endian)
        uint16_t start_net = htons(packet->start_id);
        memcpy(buf + 0, &start_net, 2);

        // client_id (1)
        buf[2] = packet->client_id;

        // type (2 bytes, network endian)
        uint16_t type_net = htons(packet->type);
        memcpy(buf + 3, &type_net, 2);

        // seg_no (1)
        buf[5] = packet->seg_no;

        // length (1)
        buf[6] = packet->length;

        // payload (packet->length bytes)
        if (packet->length > 0) {
            memcpy(buf + 7, packet->payload, packet->length);
        }

        // end_id (2 bytes, network order) placed at offset 7 + length
        uint16_t end_net = htons(packet->end_id);
        memcpy(buf + 7 + packet->length, &end_net, 2);

        printf("DEBUG: packet_size = %d\n", packet_size);

        // send UDP packet
        sendto(sockfd, buf, packet_size, 0, (struct sockaddr*)serv_addr, addr_len);
        free(buf);

        printf("Sent packet seg %u (attempt %d)\n", packet->seg_no, attempts + 1);

        // wait for ACK/REJECT response with ack_timer - 3 seconds before timeout
        AckPacket ack;
        int res = wait_for_ack(sockfd, &ack, 3);

        if (res == 1) {
            uint16_t rtype = ntohs(ack.type);

            if (rtype == ACK_TYPE && ack.received_seg_no == packet->seg_no) {
                printf("ACK received for seg %u\n", packet->seg_no);
                acked = 1;
                break;
            }

            if (rtype == REJECT_TYPE) {
                RejectPacket *r = (RejectPacket*)&ack;
                printf("Received REJECT (code 0x%04X) for seg %u\n",
                       ntohs(r->reject_code), r->received_seg_no);
                // don't send packet
                return;
            }
        } else if (res == 0) {
            printf("Timeout waiting for ACK for seg %u\n", packet->seg_no);
        } else {
            printf("recv() error\n");
        }

        attempts++;
    }

    if (!acked)
        printf("Server not responding for seg %u\n", packet->seg_no);
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr;

    // create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("socket"); exit(1); }

    // server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family      = AF_INET;
    server_addr.sin_port        = htons(SERVER_PORT);
    inet_aton(SERVER_IP, &server_addr.sin_addr);

    // -------------------- first 5 correct packets --------------------
    for (uint8_t seg = 1; seg <= 5; seg++) {
        DataPacket p;
        memset(&p, 0, sizeof(p));

        p.start_id = START_ID;
        p.client_id = 1;
        p.type = DATA_TYPE;
        p.seg_no = seg;

        snprintf(p.payload, MAX_PAYLOAD, "Payload for segment %u", seg);
        p.length = (uint8_t)strlen(p.payload);

        p.end_id = END_ID;

        send_packet_and_wait(sockfd, &server_addr, &p);
    }

    // -------------------- second round with simulated errors --------------------
    for (uint8_t seg = 1; seg <= 5; seg++) {
        DataPacket p;
        memset(&p, 0, sizeof(p));

        p.start_id = START_ID;
        p.client_id = 1;
        p.type = DATA_TYPE;
        p.seg_no = seg;

        snprintf(p.payload, MAX_PAYLOAD, "Second round payload %u", seg);
        p.length = (uint8_t)strlen(p.payload);

        p.end_id = END_ID;

        // introduce faults
        if (seg == 2) {
            printf("[SIM] Out-of-sequence: sending seg 4 instead of 2\n");
            p.seg_no = 4;   // wrong seg number
        }
        else if (seg == 3) {
            printf("[SIM] Length mismatch on seg 3\n");
            p.length = (uint8_t)(p.length + 10);    // length mismatch
        }
        else if (seg == 4) {
            printf("[SIM] Missing end flag on seg 4\n");
            p.end_id = 0xFFF0;     // wrong end id
        }
        else if (seg == 5) {
            printf("[SIM] Duplicate packet for seg 5\n");  
        }

        send_packet_and_wait(sockfd, &server_addr, &p);

        if (seg == 5) {
            DataPacket dup = p;
            send_packet_and_wait(sockfd, &server_addr, &dup);   // duplicate packet
        }
    }

    // close socket
    close(sockfd);
    return 0;
}
