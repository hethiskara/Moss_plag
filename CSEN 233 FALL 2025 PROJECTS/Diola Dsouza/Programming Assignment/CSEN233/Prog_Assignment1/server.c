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
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 4096

// Global variable initializing segment number
int expected_segment_no = 1;

// Function to create a UDP socket and return it to main
int create_udp_socket() {
    int server_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (server_socket < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }
    
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }
    
    return server_socket;
}

// Server creates the ACK and REJECT packets and sends them to the client
// Function to create an ACK packet on receiving a valid DATA packet
AckPacket create_ack_packet(uint8_t client_id, uint8_t segment_no) {
    AckPacket ack_packet;
    ack_packet.start_packet_id = htons(START_ID);
    ack_packet.client_id = client_id;
    ack_packet.packet_type = htons(ACK);
    ack_packet.received_seg_no = segment_no;
    ack_packet.end_packet_id = htons(END_ID);
    return ack_packet;
}

// Function to create a REJECT packet on receiving an invalid DATA packet
RejectPacket create_reject_packet(uint8_t client_id, uint16_t reject_code, uint8_t segment_no) {
    RejectPacket reject_packet;
    reject_packet.start_packet_id = htons(START_ID);
    reject_packet.client_id = client_id;
    reject_packet.packet_type = htons(REJECT);
    reject_packet.reject_subcode = htons(reject_code);
    reject_packet.received_seg_no = segment_no;
    reject_packet.end_packet_id = htons(END_ID);
    return reject_packet;
}


// Function to send ACK packet to the client 
void send_ack_packet(int server_socket, uint8_t client_id, uint8_t segment_no, struct sockaddr_in *client_addr) {
    AckPacket ack = create_ack_packet(client_id, segment_no);
    sendto(server_socket, &ack, sizeof(ack), 0, (struct sockaddr*)client_addr, sizeof(*client_addr));
    printf("ACK sent for segment %d\n", segment_no);
}

// Function to send REJECT packet to the client 
void send_reject_packet(int server_socket, uint8_t client_id, uint16_t reject_subcode, uint8_t segment_no, struct sockaddr_in *client_addr) {
    RejectPacket reject = create_reject_packet(client_id, reject_subcode, segment_no);
    sendto(server_socket, &reject, sizeof(reject), 0, (struct sockaddr*)client_addr, sizeof(*client_addr));
    
    const char *reject_type = "";
    switch (reject_subcode) {
        case REJECT_OUT_OF_SEQUENCE: reject_type = "Out of Sequence"; break;
        case REJECT_LENGTH_MISMATCH: reject_type = "Length Mismatch"; break;
        case REJECT_END_MISSING: reject_type = "End of Packet Missing"; break;
        case REJECT_DUPLICATE: reject_type = "Duplicate Packet"; break;
        default: reject_type = "Unknown"; break;
    }
    
    printf("REJECT sent for segment %d - %s\n", segment_no, reject_type);
}

//Function to handle invalid data packets and flag them under appropriate REJECT subcodes
void handle_data_packets(int server_socket, DataPacket *data_packet, struct sockaddr_in *client_addr) {
    printf("\nReceived packet - Segment: %d, Length: %d\n", 
           data_packet->segment_no, data_packet->length);

    // Case 3: Handles packets missing End of Packet Identifier
    if (ntohs(data_packet->end_packet_id) != END_ID) {
        printf("REJECT: End of packet identifier missing for segment number %d\n", data_packet->segment_no);
        send_reject_packet(server_socket, data_packet->client_id, REJECT_END_MISSING, data_packet->segment_no, client_addr);
        return;
    }

    // Check sequence number of packet and execute if mismatch
    if (data_packet->segment_no != expected_segment_no) {
        //Case 4: Handles duplicate packets
        if (data_packet->segment_no < expected_segment_no) {
            printf("REJECT: Duplicate packet detected with segment number %d\n", 
                   data_packet->segment_no);                                         
            send_reject_packet(server_socket, data_packet->client_id, REJECT_DUPLICATE, data_packet->segment_no, client_addr);
        } 
        //case 1: Handles Out of Sequence packets
        else {
            printf("REJECT: Out of sequence detected. Received segment number %d, but expected segment number %d\n", 
                   data_packet->segment_no, expected_segment_no);
            send_reject_packet(server_socket, data_packet->client_id, REJECT_OUT_OF_SEQUENCE, data_packet->segment_no, client_addr);
        }
        return;
    }
    
    // Case 2: Handles packets whose length field does not match the length of data in the payload field
    if (data_packet->length != strlen(data_packet->payload)) {
        printf("REJECT: Length mismatch with payload field with packet length %d, and length of data in payload field %lu\n", 
               data_packet->length, strlen(data_packet->payload));
        send_reject_packet(server_socket, data_packet->client_id, REJECT_LENGTH_MISMATCH, data_packet->segment_no, client_addr);
        return;
    }
    
    // Handles Valid packet received and sends ACK to client
    printf("ACK: Valid packet received with Segment number %d\n", data_packet->segment_no);
    send_ack_packet(server_socket, data_packet->client_id, data_packet->segment_no, client_addr);
    expected_segment_no++; // Only increment on successful packet
}

void process_packets(int server_socket) {
    struct sockaddr_in client_addr;
    socklen_t len = sizeof(client_addr);
    
    printf("Server listening on port %d\n", PORT);
    
    while (1) {
        char buffer[sizeof(DataPacket)];
        memset(&client_addr, 0, sizeof(client_addr));
        
        int n = recvfrom(server_socket, buffer, sizeof(buffer), 0, 
                        (struct sockaddr*)&client_addr, &len);
        
        if (n > 0) {
            DataPacket *packet = (DataPacket*)buffer;
            
            // Check if it's a data packet
            if (ntohs(packet->packet_type) == DATA && 
                ntohs(packet->start_packet_id) == START_ID) {
                handle_data_packets(server_socket, packet, &client_addr);
            }
        }
    }
}

int main() {
    // Function call to create a UDP socket at server
    int server_socket = create_udp_socket();
    printf("***** Server is listening on the port %d...\n***** Waiting for the packets from clients...\n\n", PORT);
    process_packets(server_socket);
    close(server_socket);
    return 0;
}