#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "protocol.h"

// Send REJECT packet
void sendRejectPacket(int sockfd, struct sockaddr_in client_addr, socklen_t len,
                      uint8_t client_id, uint16_t sub_code, uint8_t segment_no) {
    
    struct RejectPacket reject_packet;
    reject_packet.start_id = START_OF_PACKET_ID;
    reject_packet.client_id = client_id;
    reject_packet.packet_type = PACKET_TYPE_REJECT;
    reject_packet.sub_code = sub_code;
    reject_packet.segment_no = segment_no;
    reject_packet.end_id = END_OF_PACKET_ID;

    sendto(sockfd, &reject_packet, sizeof(reject_packet), 0, (struct sockaddr*)&client_addr, len);
    printf("  -> Sent REJECT (Sub-code: 0X%X) for segment %d\n", sub_code, segment_no);
}

// Send ACK packet
void sendAckPacket(int sockfd, struct sockaddr_in client_addr, socklen_t len,
                   uint8_t client_id, uint8_t segment_no) {
    
    struct AckPacket ack_packet;
    ack_packet.start_id = START_OF_PACKET_ID;
    ack_packet.client_id = client_id;
    ack_packet.packet_type = PACKET_TYPE_ACK;
    ack_packet.segment_no = segment_no;
    ack_packet.end_id = END_OF_PACKET_ID;

    sendto(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr*)&client_addr, len);
    printf("  -> Sent ACK for segment %d\n", segment_no);
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    char buffer[sizeof(struct DataPacket)];
    uint8_t expected_segment_no = 1;

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(SERVER_PORT);

    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", SERVER_PORT);

    while (1) {
        ssize_t n = recvfrom(sockfd, buffer, sizeof(buffer), 0, 
                             (struct sockaddr *)&client_addr, &client_addr_len);
        
        if (n < 0) {
            perror("recvfrom failed");
            continue;
        }

        struct DataPacket *data_packet = (struct DataPacket *)buffer;
        
        printf("\nReceived packet (Segment %d) from Client %d.\n", data_packet->segment_no, data_packet->client_id);

        if (data_packet->end_id != END_OF_PACKET_ID) {
            sendRejectPacket(sockfd, client_addr, client_addr_len, data_packet->client_id, 
                             REJECT_END_OF_PACKET, data_packet->segment_no);
            continue;
        }

        if (data_packet->length != strlen(data_packet->payload)) {
             sendRejectPacket(sockfd, client_addr, client_addr_len, data_packet->client_id, 
                             REJECT_LENGTH_MISMATCH, data_packet->segment_no);
            continue;
        }

        if (data_packet->segment_no < expected_segment_no) {
            sendRejectPacket(sockfd, client_addr, client_addr_len, data_packet->client_id, 
                             REJECT_DUPLICATE_PACKET, data_packet->segment_no);
            continue;
        }

        if (data_packet->segment_no > expected_segment_no) {
            sendRejectPacket(sockfd, client_addr, client_addr_len, data_packet->client_id, 
                             REJECT_OUT_OF_SEQUENCE, data_packet->segment_no);
            continue;
        }

        if (data_packet->segment_no == expected_segment_no) {
            sendAckPacket(sockfd, client_addr, client_addr_len, data_packet->client_id, 
                          data_packet->segment_no);
            expected_segment_no++;
        }

        if (expected_segment_no > 5) {
            printf("--- Resetting for next 5-packet sequence ---\n");
            expected_segment_no = 1;
        }
    }

    close(sockfd);
    return 0;
}