/*
Name: Diola Chryselle Dsouza
SCU ID: 07700024957
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "protocol.h"
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <sys/select.h>

#define SERVER_PORT 8080
#define SERVER_IP "127.0.0.1"
#define MAX_RETRIES 3  //Resend the packet for max of 3 times in case of no ACK
#define ACK_TIMEOUT 3  //ACK Timer to be set for 3 seconds

// Global variable initializing segment number
int expected_segment_no = 1;

// Function to create a UDP socket and return it to main
int create_udp_socket() {
    int client_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (client_socket < 0) {
        perror("Socket creation failed\n");
        exit(EXIT_FAILURE);
    }
    
    return client_socket;
}

void setup_server_addr(struct sockaddr_in *server_addr) {
    memset(server_addr, 0, sizeof(*server_addr));
    server_addr->sin_family = AF_INET;
    server_addr->sin_port = htons(SERVER_PORT);
    server_addr->sin_addr.s_addr = inet_addr(SERVER_IP);
}

// Function to create a DATA packet to send to the server
DataPacket create_data_packet(uint8_t client_id, uint8_t segment_no, const char *payload) {
    DataPacket data_packet;
    data_packet.start_packet_id = htons(START_ID);
    data_packet.client_id = client_id;
    data_packet.packet_type = htons(DATA);
    data_packet.segment_no = segment_no;
    data_packet.length = strlen(payload);
    strncpy(data_packet.payload, payload, sizeof(data_packet.payload));
    data_packet.end_packet_id = htons(END_ID);
    return data_packet;
}

// Function to wait for ACK or REJECT from the server
// Returns: 1 for ACK, 0 for timeout, -1 for REJECT
int wait_for_response(int client_socket, uint8_t expected_segment, struct sockaddr_in *server_addr) {
    fd_set readfds;
    struct timeval timeout;
    char buffer[sizeof(RejectPacket)]; // Large enough for ACK or REJECT
    socklen_t len = sizeof(*server_addr);
    
    FD_ZERO(&readfds);
    FD_SET(client_socket, &readfds);
    
    timeout.tv_sec = ACK_TIMEOUT;
    timeout.tv_usec = 0;
    
    int activity = select(client_socket + 1, &readfds, NULL, NULL, &timeout);
    
    if (activity > 0) {
        ssize_t received = recvfrom(client_socket, buffer, sizeof(buffer), 0, 
                                  (struct sockaddr*)server_addr, &len);
        
        if (received > 0) {
            // Check if it's an ACK packet
            if (received == sizeof(AckPacket)) {
                AckPacket *ack_packet = (AckPacket*)buffer;
                if (ntohs(ack_packet->start_packet_id) == START_ID &&
                    ntohs(ack_packet->packet_type) == ACK &&
                    ntohs(ack_packet->end_packet_id) == END_ID &&
                    ack_packet->received_seg_no == expected_segment) {
                    printf("Received ACK for segment %d\n", expected_segment);
                    return 1; // ACK Received - Success
                }
            }
            
            // Check if it's a REJECT packet
            if (received == sizeof(RejectPacket)) {
                RejectPacket *reject_packet = (RejectPacket*)buffer;
                if (ntohs(reject_packet->start_packet_id) == START_ID &&
                    ntohs(reject_packet->packet_type) == REJECT &&
                    ntohs(reject_packet->end_packet_id) == END_ID) {
                    
                    const char *reject_type = "";
                    switch (ntohs(reject_packet->reject_subcode)) {
                        case REJECT_OUT_OF_SEQUENCE: reject_type = "Out of Sequence"; break;
                        case REJECT_LENGTH_MISMATCH: reject_type = "Length Mismatch"; break;
                        case REJECT_END_MISSING: reject_type = "End of Packet Missing"; break;
                        case REJECT_DUPLICATE: reject_type = "Duplicate Packet"; break;
                        default: reject_type = "Unknown"; break;
                    }
                    
                    printf("Received REJECT for segment %d - %s (Code: 0x%04X)\n\n", 
                           reject_packet->received_seg_no, reject_type, 
                           ntohs(reject_packet->reject_subcode));
                    return -1; // REJECT Received - Stop retrying
                }
            }
        }
    } else if (activity == 0) {
        printf("Timeout waiting for response for segment %d\n", expected_segment);
    } else {
        perror("Select error");
    }
    
    return 0; // Timeout or error
}

// Function to send packet with retry logic with maximum 3 retries (only for timeouts, not for REJECTs)
void resend_packet(int client_socket, DataPacket *packet, struct sockaddr_in *server_addr) {
    int num_retries = 0;
    socklen_t len = sizeof(*server_addr);
    
    // Send original packet first
    printf("Sending segment %d (attempt %d)\n", packet->segment_no, 1);
    sendto(client_socket, packet, sizeof(DataPacket), 0, 
           (struct sockaddr*)server_addr, len);
    
    // // While loop executes until it runs out of retries (only for timeouts)
    while (num_retries < MAX_RETRIES) {
        int response = wait_for_response(client_socket, packet->segment_no, server_addr);
        
        if (response == 1) {
            return; // Success - ACK received
        } else if (response == -1) {
            return; // REJECT received - STOP retrying immediately
        }
        
        // Only reach here if timeout occurred (response == 0)
        num_retries++;
        if (num_retries >= MAX_RETRIES) {
            printf("Server does not respond\n");
            close(client_socket);
            printf("Connection closed\n");
            exit(0);
        }
        
        printf("Retransmitting segment %d (attempt %d)\n", packet->segment_no, num_retries + 1);
        sendto(client_socket, packet, sizeof(DataPacket), 0, 
               (struct sockaddr*)server_addr, len);
    }
}

// Function to send valid data packets to the server
void send_correct_packets(int client_socket, struct sockaddr_in *server_addr) {
    printf("\n=== Sending 5 correct packets ===\n");
    
    for (int i = 1; i <= 5; i++) {
        char payload[255];
        snprintf(payload, sizeof(payload), "Normal data packet %d", i);
        
        DataPacket packet = create_data_packet(1, i, payload);
        resend_packet(client_socket, &packet, server_addr);
        sleep(1); // Delay between sending packets
    }
}

// Function to send data packets to the server such that one is correct packet and remanining with errors (REJECT subcodes)
void send_incorrect_packets(int client_socket, struct sockaddr_in *server_addr) {
    printf("\n=== Sending 1 correct packet and 4 packets with errors ===\n");
    
    // Packet 1: Correct packet
    DataPacket packet1 = create_data_packet(1, 6, "Correct packet 1");
    resend_packet(client_socket, &packet1, server_addr);
    sleep(1);  
    
    // Reject packet Case 1 - Packet 2: Out of sequence (send packet 8 instead of expected segment number 7)
    printf("\n**** Case 1: Out of sequence Scenario ****\n");
    DataPacket packet3 = create_data_packet(1, 8, "Out of sequence packet");
    printf("Sending out of sequence packet (segment 8 instead of 7)\n");
    resend_packet(client_socket, &packet3, server_addr);
    sleep(1);
    
    // Reject Packet Case 2 - Length mismatch
    printf("\n**** Case 2: Length mismatch Scenario ****\n");
    DataPacket packet2 = create_data_packet(1, 7, "Length mismatch");
    packet2.length = 100; // Incorrect length
    printf("Sending packet with length mismatch\n");
    resend_packet(client_socket, &packet2, server_addr);
    sleep(1);
    
    // Reject Packet Case 3 - Missing end of packet identifier
    printf("\n**** Case 3: Missing end of packet identifier Scenario ****\n");
    DataPacket packet4 = create_data_packet(1, 9, "Missing end of packet ID");
    packet4.end_packet_id = htons(0xFFF0); // Incorrect End of packet ID
    printf("Sending packet with missing end of packet ID\n");
    resend_packet(client_socket, &packet4, server_addr);
    sleep(1);
    
    // Reject Packet Case 4 - Duplicate packet
    printf("\n**** Case 4: Duplicate Packet Scenario ****\n");
    printf("Sending duplicate packet (segment 6 again)\n");
    resend_packet(client_socket, &packet1, server_addr);
}

int main() {
    int client_socket = create_udp_socket();
    struct sockaddr_in server_addr;
    setup_server_addr(&server_addr);
    
    printf("Client started. Server: %s:%d\n", SERVER_IP, SERVER_PORT);
    
    // Send first set of 5 correct packets
    send_correct_packets(client_socket, &server_addr);
    
    // Send second set of 5 packets with 1 correct and 4 with errors
    send_incorrect_packets(client_socket, &server_addr);
    
    close(client_socket);
    return 0;
}


