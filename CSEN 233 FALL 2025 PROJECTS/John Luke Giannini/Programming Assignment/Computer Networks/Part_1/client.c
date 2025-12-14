/*
 client.c - COEN 233 Programming Assignment 1 (Client)

- Reads payloads from input.txt
 - Sends 5 correct DATA packets (segments 1–5)
 - Sends 5 more packets: 1 correct + 4 with errors
 - Implements 3-second ACK timer with up to 3 retries
 - Prints ACK/REJECT and timeout messages to the console

 Usage:
      ./client <server_ip> <port>
 Example:
      ./client 127.0.0.1 12345  */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

#include "protocol.h"

#define CLIENT_ID   0x01
#define MAX_RETRIES 3
#define TIMEOUT_SEC 3

//Helper: strip newline from fgets() 
static void trim_newline(char *s) {
    if (!s) return;
    size_t len = strlen(s);
    if (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[len - 1] = '\0';
    }
}

/* Helper: wait for response with timeout using select()
    Returns:
        1 → data available to read
        0 → timeout
        -1 → error
*/
static int wait_for_response(int sockfd) {
    fd_set readfds;
    struct timeval tv;

    FD_ZERO(&readfds);
    FD_SET(sockfd, &readfds);

    tv.tv_sec  = TIMEOUT_SEC;
    tv.tv_usec = 0;

    int ret = select(sockfd + 1, &readfds, NULL, NULL, &tv);
    if (ret < 0) {
        return -1;  // select error
    } else if (ret == 0) {
        return 0;   // timeout
    } else {
        return 1;   // data ready
    }
}

/* Build a "normal" DATA packet */
static void build_data_packet(DataPacket *pkt,
                              uint8_t segment_no,
                              const char *payload) {
    memset(pkt, 0, sizeof(*pkt));

    pkt->start_id    = htons(START_OF_PACKET_ID);
    pkt->client_id   = CLIENT_ID;
    pkt->packet_type = htons(PACKET_TYPE_DATA);
    pkt->segment_no  = segment_no;

    uint8_t len = (uint8_t)strlen(payload);
    if (len > MAX_PAYLOAD_SIZE) {
        len = MAX_PAYLOAD_SIZE;
    }
    pkt->length = len;
    memcpy(pkt->payload, payload, len);

    pkt->end_id = htons(END_OF_PACKET_ID);
}

/*  Send one DATA packet with retry logic + ACK timer
    Returns:
        1 → got ACK or REJECT
        0 → "Server does not respond" after retries */
static int send_with_retry(int sockfd,
                           struct sockaddr_in *server,
                           DataPacket *pkt) {

    socklen_t slen = sizeof(*server);
    int attempt = 0;

    while (attempt < MAX_RETRIES) {
        // Send packet to server (send entire struct; unused payload bytes are zeroed
        // by memset() in build_data_packet)
        ssize_t sent = sendto(sockfd,
                              pkt,
                              sizeof(*pkt),
                              0,
                              (struct sockaddr *)server,
                              slen);
        if (sent < 0) {
            perror("sendto failed");
            return 0;
        }

        printf("Sent packet %d (attempt %d)\n",
               pkt->segment_no, attempt + 1);

        // Wait for ACK/REJECT with timeout
        int wait_res = wait_for_response(sockfd);
        if (wait_res < 0) {
            perror("select failed");
            return 0;
        } else if (wait_res == 0) {
            // timeout
            printf("ACK timeout for packet %d, resending...\n",
                   pkt->segment_no);
            attempt++;
            continue;
        }

        // Data is available: receive it
        uint8_t buffer[sizeof(RejectPacket)];
        ssize_t r = recvfrom(sockfd, buffer, sizeof(buffer), 0, NULL, NULL);
        if (r < 0) {
            perror("recvfrom failed");
            return 0;
        }

        // Try to interpret as ACK or REJECT
        if (r >= (ssize_t)sizeof(AckPacket)) {
            AckPacket *ack = (AckPacket *)buffer;
            uint16_t start_id = ntohs(ack->start_id);
            uint16_t type     = ntohs(ack->packet_type);
            uint16_t end_id   = ntohs(ack->end_id);

            if (start_id == START_OF_PACKET_ID &&
                end_id   == END_OF_PACKET_ID &&
                type     == PACKET_TYPE_ACK &&
                ack->received_segment_no == pkt->segment_no) {

                printf("Received ACK for packet %d\n",
                       ack->received_segment_no);
                return 1;
            }
        }

        if (r >= (ssize_t)sizeof(RejectPacket)) {
            RejectPacket *rej = (RejectPacket *)buffer;
            uint16_t start_id = ntohs(rej->start_id);
            uint16_t type     = ntohs(rej->packet_type);
            uint16_t sub      = ntohs(rej->reject_subcode);
            uint16_t end_id   = ntohs(rej->end_id);

            if (start_id == START_OF_PACKET_ID &&
                end_id   == END_OF_PACKET_ID &&
                type     == PACKET_TYPE_REJECT) {

                printf("Received REJECT (0x%X) for packet %d\n",
                       sub, rej->received_segment_no);
                return 1;
            }
        }

        printf("Unknown or invalid response, retrying...\n");
        attempt++;
    }

    // After MAX_RETRIES attempts
    printf("Server does not respond\n");
    return 0;
}

// main function

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr,
                "Usage: %s <server_ip> <port>\n"
                "Example: %s 127.0.0.1 12345\n",
                argv[0], argv[0]);
        exit(EXIT_FAILURE);
    }

    /* Create UDP socket */
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    /* Server address setup */
    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port   = htons(atoi(argv[2]));
    if (inet_pton(AF_INET, argv[1], &server.sin_addr) <= 0) {
        perror("inet_pton failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Client started. Sending to %s:%s\n", argv[1], argv[2]);

    // First round: 5 correct packets
    FILE *fp = fopen(INPUT_FILE, "r");
    if (!fp) {
        perror("Failed to open input.txt");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    char line[256];
    DataPacket pkt;

    for (uint8_t seg = 1; seg <= 5; ++seg) {
        if (!fgets(line, sizeof(line), fp)) {
            snprintf(line, sizeof(line), "Default payload %d", seg);
        }
        trim_newline(line);

        printf("\n[Round 1] Sending segment %d: \"%s\"\n", seg, line);

        build_data_packet(&pkt, seg, line);
        send_with_retry(sockfd, &server, &pkt);
    }

    fclose(fp);

    // Second round: error packets 

    printf("\n--- Round 2: Sending one correct and four erroneous packets ---\n");

    // 1) Correct packet again (segment 1)
    build_data_packet(&pkt, 1, "Second round: correct packet");
    printf("\n[Round 2] Packet 1 (correct)\n");
    send_with_retry(sockfd, &server, &pkt);

    // 2) Out of sequence: send segment 3 instead of 2
    build_data_packet(&pkt, 3, "Second round: out of sequence");
    printf("\n[Round 2] Packet 2 (OUT OF SEQUENCE, segment 3)\n");
    send_with_retry(sockfd, &server, &pkt);

    // 3) Length mismatch: declare longer length than actual
    build_data_packet(&pkt, 2, "Short");
    pkt.length = pkt.length + 5;  // lie about length
    printf("\n[Round 2] Packet 3 (LENGTH MISMATCH)\n");
    send_with_retry(sockfd, &server, &pkt);

    // 4) End of packet missing: wrong end_id
    build_data_packet(&pkt, 4, "Second round: bad end ID");
    pkt.end_id = htons(0xFFF0);   // not END_OF_PACKET_ID
    printf("\n[Round 2] Packet 4 (END OF PACKET MISSING / WRONG)\n");
    send_with_retry(sockfd, &server, &pkt);

    // 5) Duplicate packet: resend a segment number that was already used
    build_data_packet(&pkt, 1, "Second round: duplicate segment 1");
    printf("\n[Round 2] Packet 5 (DUPLICATE: segment 1 again)\n");
    send_with_retry(sockfd, &server, &pkt);

    printf("\nClient finished sending all packets.\n");
    close(sockfd);
    return 0;
}
