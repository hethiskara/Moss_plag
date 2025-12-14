/*
Server Program

- UDP server
- Receives DATA packets from client
- Checks:
    1) End-of-packet ID
    2) Length mismatch
    3) Out-of-sequence
    4) Duplicate packets
- Sends ACK for correct packets
- Sends REJECT with appropriate subcode for errors
- Prints all activity to the console (no output.txt)

Usage:
    ./server <port>
Example:
    ./server 12345
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "protocol.h"

int main(int argc, char *argv[]) {
    int sockfd;
    int portno;
    socklen_t fromlen;
    struct sockaddr_in server_addr, from_addr;
    DataPacket recv_pkt;
    uint8_t expected_segment_no = 1;

    if (argc != 2) {
        fprintf(stderr,
                "Usage: %s <port>\n"
                "Example: %s 12345\n",
                argv[0], argv[0]);
        exit(EXIT_FAILURE);
    }

    portno = atoi(argv[1]);

    /* Create UDP socket */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Error opening socket");
        exit(EXIT_FAILURE);
    }

    /* Bind to the given port on any local interface */
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family      = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port        = htons(portno);

    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Error on binding");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Server running on port %d\n", portno);

    fromlen = sizeof(from_addr);

    while (1) {
        memset(&recv_pkt, 0, sizeof(recv_pkt));

        ssize_t n = recvfrom(sockfd,
                             &recv_pkt,
                             sizeof(recv_pkt),
                             0,
                             (struct sockaddr *)&from_addr,
                             &fromlen);
        if (n < 0) {
            perror("recvfrom failed");
            continue;
        }

        uint16_t start_id    = ntohs(recv_pkt.start_id);
        uint16_t packet_type = ntohs(recv_pkt.packet_type);
        uint16_t end_id      = ntohs(recv_pkt.end_id);
        uint8_t  client_id   = recv_pkt.client_id;
        uint8_t  segment_no  = recv_pkt.segment_no;
        uint8_t  declared_len = recv_pkt.length;

        printf("\nReceived packet: segment=%d, bytes=%ld, type=0x%X\n",
               segment_no, (long)n, packet_type);

        // Only handle DATA packets
        if (packet_type != PACKET_TYPE_DATA) {
            printf("Ignoring non-DATA packet (type=0x%X)\n", packet_type);
            continue;
        }

        // (Optional) Check start-of-packet ID
        if (start_id != START_OF_PACKET_ID) {
            printf("Warning: invalid START_OF_PACKET_ID (0x%X)\n", start_id);
        }

        // ERROR CASE 3: End-of-packet missing/wrong
        if (end_id != END_OF_PACKET_ID) {
            printf("ERROR: End of packet ID missing or incorrect (segment %d)\n",
                   segment_no);

            RejectPacket rej;
            rej.start_id          = htons(START_OF_PACKET_ID);
            rej.client_id         = client_id;
            rej.packet_type       = htons(PACKET_TYPE_REJECT);
            rej.reject_subcode    = htons(REJECT_END_OF_PACKET_MISSING);
            rej.received_segment_no = segment_no;
            rej.end_id            = htons(END_OF_PACKET_ID);

            sendto(sockfd, &rej, sizeof(rej), 0,
                   (struct sockaddr *)&from_addr, fromlen);
            continue;
        }

        /* Compute actual payload length
            We treat payload as a C-string because the client
            zeroes the struct before copying the payload.
         */
        int actual_len = (int)strlen((char *)recv_pkt.payload);

        // ERROR CASE 2: Length mismatch
        if (actual_len != declared_len) {
            printf("ERROR: Length mismatch (declared=%d, actual=%d) segment=%d\n",
                   declared_len, actual_len, segment_no);

            RejectPacket rej;
            rej.start_id          = htons(START_OF_PACKET_ID);
            rej.client_id         = client_id;
            rej.packet_type       = htons(PACKET_TYPE_REJECT);
            rej.reject_subcode    = htons(REJECT_LENGTH_MISMATCH);
            rej.received_segment_no = segment_no;
            rej.end_id            = htons(END_OF_PACKET_ID);

            sendto(sockfd, &rej, sizeof(rej), 0,
                   (struct sockaddr *)&from_addr, fromlen);
            continue;
        }

        /*  Reset expected_segment_no for second batch 
                After the first run of segments 1–5, we may see another 1
                as the start of the second batch. In that case, reset.
         */
        if (segment_no == 1 && expected_segment_no > 5) {
            expected_segment_no = 1;
        }

        /* ERROR CASE 1: Out-of-sequence */
        if (segment_no > expected_segment_no) {
            printf("ERROR: Out of sequence (got=%d, expected=%d)\n",
                   segment_no, expected_segment_no);

            RejectPacket rej;
            rej.start_id          = htons(START_OF_PACKET_ID);
            rej.client_id         = client_id;
            rej.packet_type       = htons(PACKET_TYPE_REJECT);
            rej.reject_subcode    = htons(REJECT_OUT_OF_SEQUENCE);
            rej.received_segment_no = segment_no;
            rej.end_id            = htons(END_OF_PACKET_ID);

            sendto(sockfd, &rej, sizeof(rej), 0,
                   (struct sockaddr *)&from_addr, fromlen);
            continue;
        }

        /* ERROR CASE 4: Duplicate packet */
        if (segment_no < expected_segment_no) {
            printf("ERROR: Duplicate packet (got=%d, expected=%d)\n",
                   segment_no, expected_segment_no);

            RejectPacket rej;
            rej.start_id          = htons(START_OF_PACKET_ID);
            rej.client_id         = client_id;
            rej.packet_type       = htons(PACKET_TYPE_REJECT);
            rej.reject_subcode    = htons(REJECT_DUPLICATE_PACKET);
            rej.received_segment_no = segment_no;
            rej.end_id            = htons(END_OF_PACKET_ID);

            sendto(sockfd, &rej, sizeof(rej), 0,
                   (struct sockaddr *)&from_addr, fromlen);
            continue;
        }

        /* VALID PACKET → send ACK  */
        printf("Valid packet %d → sending ACK\n", segment_no);

        AckPacket ack;
        ack.start_id            = htons(START_OF_PACKET_ID);
        ack.client_id           = client_id;
        ack.packet_type         = htons(PACKET_TYPE_ACK);
        ack.received_segment_no = segment_no;
        ack.end_id              = htons(END_OF_PACKET_ID);

        sendto(sockfd, &ack, sizeof(ack), 0,
               (struct sockaddr *)&from_addr, fromlen);

        expected_segment_no++;
    }

    close(sockfd);
    return 0;
}
