#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>
#include "protocol.h"

// Simulation error types
typedef enum {
    PACKET_GOOD,
    PACKET_OUT_OF_SEQUENCE,
    PACKET_LENGTH_MISMATCH,
    PACKET_END_ID_MISSING,
    PACKET_DUPLICATE
} PacketErrorType;

// Global socket
int sockfd;
struct sockaddr_in server_addr;
socklen_t server_addr_len = sizeof(server_addr);

// Build and send data packet (with optional error simulation)
void buildAndSend(uint8_t client_id, uint8_t segment_no, PacketErrorType errorType) {
    
    struct DataPacket data_packet;
    
    data_packet.start_id = START_OF_PACKET_ID;
    data_packet.client_id = client_id;
    data_packet.packet_type = PACKET_TYPE_DATA;
    data_packet.segment_no = segment_no;
    
    char payload_str[255];
    sprintf(payload_str, "Payload for segment %d", segment_no);
    strcpy(data_packet.payload, payload_str);
    
    data_packet.length = strlen(data_packet.payload);
    data_packet.end_id = END_OF_PACKET_ID;

    switch (errorType) {
        case PACKET_GOOD:
            break;
        case PACKET_OUT_OF_SEQUENCE:
            data_packet.segment_no = segment_no + 1;
            printf("  (Simulating OUT OF SEQUENCE: sending segment %d instead of %d)\n", data_packet.segment_no, segment_no);
            break;
        case PACKET_LENGTH_MISMATCH:
            data_packet.length = 10;
            printf("  (Simulating LENGTH MISMATCH: setting length to 10)\n");
            break;
        case PACKET_END_ID_MISSING:
            data_packet.end_id = 0XFFF0;
            printf("  (Simulating END ID MISSING: setting end_id to 0XFFF0)\n");
            break;
        case PACKET_DUPLICATE:
            data_packet.segment_no = segment_no - 1;
             printf("  (Simulating DUPLICATE: sending segment %d instead of %d)\n", data_packet.segment_no, segment_no);
            break;
    }

    sendto(sockfd, &data_packet, sizeof(data_packet), 0, (struct sockaddr*)&server_addr, server_addr_len);
    printf("Sent DATA packet: Segment %d\n", data_packet.segment_no);
}


// Send packet and handle ACK/REJECT response with 3-second timer and retry logic
void sendAndReceive(uint8_t client_id, uint8_t segment_no, PacketErrorType errorType) {
    
    int retry_count = 0;
    
    while (retry_count <= 3) {
        
        buildAndSend(client_id, segment_no, errorType);

        char buffer[sizeof(struct RejectPacket)];
        
        ssize_t n = recvfrom(sockfd, buffer, sizeof(buffer), 0, 
                             (struct sockaddr *)&server_addr, &server_addr_len);

        if (n < 0) {
            printf("  -> ACK timer expired for segment %d. (Retry %d/3)\n", segment_no, retry_count + 1);
            retry_count++;
        } else {
            uint16_t* packet_type_ptr = (uint16_t*)(buffer + 3);
            
            if (*packet_type_ptr == PACKET_TYPE_ACK) {
                struct AckPacket* ack = (struct AckPacket*)buffer;
                printf("  -> Received ACK for segment %d\n", ack->segment_no);
            } else if (*packet_type_ptr == PACKET_TYPE_REJECT) {
                struct RejectPacket* rej = (struct RejectPacket*)buffer;
                printf("  -> Received REJECT for segment %d (Sub-code: 0X%X)\n", rej->segment_no, rej->sub_code);
            }
            return;
        }
    }

    printf("\n*** Server does not respond ***\n");
    close(sockfd);
    exit(EXIT_FAILURE);
}

int main() {
    uint8_t client_id = 101;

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

    printf("\n--- PHASE 1: Sending 5 correct packets ---\n");
    for (int i = 1; i <= 5; i++) {
        sendAndReceive(client_id, (uint8_t)i, PACKET_GOOD);
    }

    printf("\n--- PHASE 2: Sending 1 correct and 4 error packets ---\n");
    
    sendAndReceive(client_id, 1, PACKET_GOOD);
    sendAndReceive(client_id, 2, PACKET_OUT_OF_SEQUENCE);
    sendAndReceive(client_id, 2, PACKET_LENGTH_MISMATCH);
    sendAndReceive(client_id, 2, PACKET_END_ID_MISSING);
    sendAndReceive(client_id, 2, PACKET_DUPLICATE);

    printf("\n--- Simulation complete ---\n");

    close(sockfd);
    return 0;
}