#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>
#include "protocol2.h"

// Global socket
int sockfd;
struct sockaddr_in server_addr;
socklen_t server_addr_len = sizeof(server_addr);

// Build, send access request and handle response with retry/timeout logic
void sendAccessRequest(uint8_t client_id, uint8_t segment_no, 
                       uint32_t subscriber_no, uint8_t technology) {
    
    struct AccessPermissionPacket req_packet;
    req_packet.start_id = START_OF_PACKET_ID;
    req_packet.client_id = client_id;
    req_packet.packet_type = PACKET_TYPE_ACC_PER;
    req_packet.segment_no = segment_no;
    req_packet.length = 5;
    req_packet.technology = technology;
    req_packet.subscriber_no = subscriber_no;
    req_packet.end_id = END_OF_PACKET_ID;

    int retry_count = 0;
    
    while (retry_count <= 3) {
        
        printf("Sending Access Request for Sub %u (Tech %d), Seg %d...\n", 
               subscriber_no, technology, segment_no);
        sendto(sockfd, &req_packet, sizeof(req_packet), 0, 
               (struct sockaddr*)&server_addr, server_addr_len);

        char buffer[sizeof(struct AccessOKPacket)];
        
        ssize_t n = recvfrom(sockfd, buffer, sizeof(buffer), 0, 
                             (struct sockaddr *)&server_addr, &server_addr_len);

        if (n < 0) {
            printf("  -> ACK timer expired for segment %d. (Retry %d/3)\n", 
                   segment_no, retry_count + 1);
            retry_count++;
        } else {
            uint16_t* packet_type_ptr = (uint16_t*)(buffer + 3);
            
            if (*packet_type_ptr == PACKET_TYPE_ACC_OK) {
                printf("  -> Received Response: ACCESS OK\n");
            } else if (*packet_type_ptr == PACKET_TYPE_NOT_PAID) {
                printf("  -> Received Response: NOT PAID\n");
            } else if (*packet_type_ptr == PACKET_TYPE_NOT_EXIST) {
                printf("  -> Received Response: NOT EXIST\n");
            } else {
                printf("  -> Received unknown packet type: 0X%X\n", *packet_type_ptr);
            }
            return;
        }
    }

    printf("\n*** Server does not respond ***\n");
    close(sockfd);
    exit(EXIT_FAILURE);
}

int main() {
    uint8_t client_id = 202;
    uint8_t segment = 1;

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    struct timeval tv;
    tv.tv_sec = 3;
    tv.tv_usec = 0;
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
        perror("Error setting socket timeout");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    printf("Client started. Connecting to server at 127.0.0.1:%d\n", SERVER_PORT);

    printf("\n--- CASE 1: Valid, Paid Subscriber ---\n");
    sendAccessRequest(client_id, segment++, 4085546805, 4);

    printf("\n--- CASE 2: Valid, Unpaid Subscriber ---\n");
    sendAccessRequest(client_id, segment++, 4086668821, 3);
    
    printf("\n--- CASE 3: Subscriber Not Found ---\n");
    sendAccessRequest(client_id, segment++, 9999999999, 5);

    printf("\n--- CASE 4: Valid Subscriber, Tech Mismatch ---\n");
    sendAccessRequest(client_id, segment++, 4086808821, 5);

    printf("\n--- Simulation complete ---\n");

    close(sockfd);
    return 0;
}