// server.c
// Nirja Basawa
// SCU ID: 07700009598
// compile --> gcc -o server server.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "packet.h"

#define SERVER_PORT 8080

int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);

    // create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("socket failed"); exit(1); }

    // prep server address structure
    memset(&server_addr,0,sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(SERVER_PORT);

    // bind socket to port
    if (bind(sockfd,(struct sockaddr*)&server_addr,sizeof(server_addr)) < 0) {
        perror("bind failed");
        exit(1);
    }

    printf("Server running on UDP port %d\n", SERVER_PORT);

    // track sequence number
    uint8_t expected_seg = 1;
    uint8_t last_processed = 0;

    while (1) {
        // UDP packet into buffer
        uint8_t buffer[1024];
        int bytes = recvfrom(sockfd, buffer, sizeof(buffer), 0,
                             (struct sockaddr*)&client_addr, &addr_len);
        if (bytes <= 0) continue;

        // ---------- parse packet into datapacket struct ----------
        DataPacket p;
        memset(&p, 0, sizeof(p));

        memcpy(&p.start_id,  buffer + 0, 2);
        p.start_id = ntohs(p.start_id);

        memcpy(&p.client_id, buffer + 2, 1);

        memcpy(&p.type, buffer + 3, 2);
        p.type = ntohs(p.type);

        memcpy(&p.seg_no, buffer + 5, 1);

        memcpy(&p.length, buffer + 6, 1);

        // payload starts at buffer offset 7
        if (p.length > 0) {
            memcpy(p.payload, buffer + 7, p.length);
            p.payload[p.length] = '\0'; // null terminate for safety
        }

        // end_id is immediately after payload
        int end_offset = 7 + p.length;
        memcpy(&p.end_id, buffer + end_offset, 2);
        p.end_id = ntohs(p.end_id);

        // ---------- debug datapacket struct output ----------
        printf("\nReceived packet, bytes=%d:\n", bytes);
        printf("    Start ID: 0x%04X\n", p.start_id);
        printf("    End ID:   0x%04X\n", p.end_id);
        printf("    Type:     0x%04X\n", p.type);
        printf("    Client:   %u\n", p.client_id);
        printf("    Segment:  %u\n", p.seg_no);
        printf("    Length:   %u\n", p.length);
        printf("    Payload:  %s\n", p.payload);

        // ---------- validate packet ----------

        // missing start
        if (p.start_id != START_ID) continue;

        // missing end ID
        if (p.end_id != END_ID) {
            RejectPacket r = {
                htons(START_ID),
                p.client_id,
                htons(REJECT_TYPE),
                p.seg_no,
                htons(REJ_END_MISSING),
                htons(END_ID)
            };
            sendto(sockfd, &r, sizeof(r), 0,
                   (struct sockaddr*)&client_addr, addr_len);
            printf("Sent REJECT (END missing) for seg %u\n", p.seg_no);

            // this sequence number was processed
            last_processed = p.seg_no;
            continue;
        }

        // length mismatch
        int expected_payload = (uint8_t)strlen(p.payload);
        printf("DEBUG LENGTH- Expected payload length: %d\n", expected_payload);
        if (p.length != expected_payload) {
            RejectPacket r = {
                htons(START_ID),
                p.client_id,
                htons(REJECT_TYPE),
                p.seg_no,
                htons(REJ_LEN_MISMATCH),
                htons(END_ID)
            };
            sendto(sockfd, &r, sizeof(r), 0,
                   (struct sockaddr*)&client_addr, addr_len);
            printf("Sent REJECT (length mismatch) for seg %u\n", p.seg_no);

            // this sequence number was processed
            last_processed = p.seg_no;
            continue;
        }

         // reset sequence number for new batch
        if (p.seg_no == 1 && expected_seg > 5) {
            expected_seg = 1;
            last_processed = 0;
        }
        // duplicate packet
        if (p.seg_no == last_processed) {
            RejectPacket r = {
                htons(START_ID),
                p.client_id,
                htons(REJECT_TYPE),
                p.seg_no,
                htons(REJ_DUPLICATE),
                htons(END_ID)
            };
            sendto(sockfd, &r, sizeof(r), 0,
                   (struct sockaddr*)&client_addr, addr_len);
            printf("Sent REJECT (duplicate) for seg %u\n", p.seg_no);
            
            // this sequence number was processed
            last_processed = p.seg_no;
            continue;
        }
        
        // out of sequence packet
        if (p.seg_no != expected_seg) {
            RejectPacket r = {
                htons(START_ID),
                p.client_id,
                htons(REJECT_TYPE),
                p.seg_no,
                htons(REJ_OUT_OF_SEQ),
                htons(END_ID)
            };
            sendto(sockfd, &r, sizeof(r), 0,
                   (struct sockaddr*)&client_addr, addr_len);
            printf("Sent REJECT (out of sequence) expected=%u got=%u\n", expected_seg, p.seg_no);
            
            // this sequence number was processed
            last_processed = p.seg_no;
            continue;
        }

        // ---------- valid packet --> send ack ----------
        AckPacket ack = {
            htons(START_ID),
            p.client_id,
            htons(ACK_TYPE),
            p.seg_no,
            htons(END_ID)
        };

        // ack_timer functionality *?
        // sleep(5);
        // send ack
        sendto(sockfd, &ack, sizeof(ack), 0,
               (struct sockaddr*)&client_addr, addr_len);

        printf("ACK sent for segment %u\n", p.seg_no);

        // update sequence number tracking
        last_processed = p.seg_no;
        expected_seg++;
    }

    // close socket
    close(sockfd);
    return 0;
}
