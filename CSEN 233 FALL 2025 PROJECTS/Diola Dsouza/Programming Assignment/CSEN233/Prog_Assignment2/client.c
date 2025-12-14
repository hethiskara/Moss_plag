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

// Function to create a UDP socket and return it to main
int create_udp_socket() {
    int client_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (client_socket < 0) {
        perror("Socket creation failed\n");
        exit(EXIT_FAILURE);
    }
    
    return client_socket;
}

// Function to set up the server address
void setup_server_addr(struct sockaddr_in *server_addr) {
    memset(server_addr, 0, sizeof(*server_addr));
    server_addr->sin_family = AF_INET;
    server_addr->sin_port = htons(SERVER_PORT);
    server_addr->sin_addr.s_addr = inet_addr(SERVER_IP);
}

// Function to convert phone number string to uint64_t
uint64_t phone_to_uint64(const char* phone) {
    uint64_t result = 0;
    for (int i = 0; phone[i] != '\0'; i++) {
        if (phone[i] >= '0' && phone[i] <= '9') {
            result = result * 10 + (phone[i] - '0');
        }
    }
    return result;
}

// Function to create access request packet
AccessRequestPacket create_request_packet(uint8_t client_id, uint8_t segment_no, uint8_t technology, const char *src_subscriber_phone) {
    AccessRequestPacket request_packet;
    request_packet.start_packet_id = htons(START_ID);
    request_packet.client_id = client_id;
    request_packet.packet_type = htons(ACCESS_PERMISSION);
    request_packet.segment_no = segment_no;
    request_packet.length = 7; // 1 byte tech + 5 bytes subscriber + 1 byte (reserved)
    request_packet.technology = technology;
    request_packet.src_subscriber_no = phone_to_uint64(src_subscriber_phone);
    request_packet.end_packet_id = htons(END_ID);
    return request_packet;
}

// Function to wait for response from server with timeout (ACK timer of 3 seconds)
int wait_for_server_response(int client_socket, uint8_t expected_segment, struct sockaddr_in *server_addr, uint16_t *response_type) {
    fd_set readfds;
    struct timeval timeout;
    AccessResponsePacket response_packet;
    socklen_t len = sizeof(*server_addr);
    
    FD_ZERO(&readfds);
    FD_SET(client_socket, &readfds);
    
    timeout.tv_sec = ACK_TIMEOUT;
    timeout.tv_usec = 0;
    
    int activity = select(client_socket + 1, &readfds, NULL, NULL, &timeout);
    
    if (activity > 0) {
        if (recvfrom(client_socket, &response_packet, sizeof(response_packet), 0, (struct sockaddr*)server_addr, &len) > 0) {
            if (ntohs(response_packet.start_packet_id) == START_ID && ntohs(response_packet.end_packet_id) == END_ID && response_packet.segment_no == expected_segment) {
                *response_type = ntohs(response_packet.packet_type);
                return 1; // Response received from server
            }
        }
    } else if (activity == 0) {
        printf("Timeout waiting for response for segment %d\n", expected_segment);
    }
    
    return 0; // Timeout or error receiving response from server
}

// Function to resend access request on not getting a response from server, maximum of 3 retries
void send_request_toserver(int client_socket, AccessRequestPacket *request, struct sockaddr_in *server_addr) {
    int num_retries = 0;
    socklen_t len = sizeof(*server_addr);
    uint16_t response_type;
    
    // Send request for first time (without retry)
    printf("Sending access request (segment %d, attempt %d)\n", request->segment_no, 1);
    printf("  Subscriber: %lu, Technology: %d\n", request->src_subscriber_no, request->technology);
    
    sendto(client_socket, request, sizeof(AccessRequestPacket), 0, (struct sockaddr*)server_addr, len);
    
    // Handle responses with retries
    while (num_retries < MAX_RETRIES) {
        if (wait_for_server_response(client_socket, request->segment_no, server_addr, &response_type)) {
            // Process if response received
            const char *status_msg = "";
            switch (response_type) {
                case ACCESS_OK: status_msg = "ACCESS GRANTED - Subscriber permitted to access network";
                                break;
                case NOT_PAID: status_msg = "ACCESS DENIED - Subscriber has not paid";
                               break;
                case NOT_EXIST: status_msg = "ACCESS DENIED - Subscriber not found or technology does not match";
                                break;
                default: status_msg = "UNKNOWN RESPONSE";
                         break;
            }
            
            printf("  Server responded with: %s (Type: 0x%04X)\n\n", status_msg, response_type);
            return;
        }
        
        // Increment retry count for every resend attempt 
        num_retries++;
        // Conditional check to see if retry count is exhausted
        if (num_retries >= MAX_RETRIES) {
            printf("Server does not respond.\n\n");
            close(client_socket);
            printf(" Connection closed\n");
            exit(0);
        }
        
        printf("Retransmitting request (segment %d, attempt %d)\n", 
               request->segment_no, num_retries + 1);
        sendto(client_socket, request, sizeof(AccessRequestPacket), 0,
               (struct sockaddr*)server_addr, len);
    }
}

// Function to check all access cases
void run_test_cases(int client_socket, struct sockaddr_in *server_addr) {
    printf("\n=== Testing Network Access Cases ===\n");
    
    int segment_no = 1;
    
    // Scenario 1: Valid subscriber with paid status (paid=1)
    printf("**** Test Case 1: Valid Paid Subscriber ****\n");
    AccessRequestPacket request1 = create_request_packet(1, segment_no++, TECH4G, "4085546805");
    send_request_toserver(client_socket, &request1, server_addr);
    sleep(1);
    
    // Scenario 2: Valid subscriber but has not paid (paid=0)
    printf("**** Test Case 2: Valid Subscriber Not Paid ****\n");
    AccessRequestPacket request2 = create_request_packet(1, segment_no++, TECH3G, "4086668821");
    send_request_toserver(client_socket, &request2, server_addr);
    sleep(1);
    
    // Scenario 3: Valid subscriber but wrong technology (Subscriber number with 3G instead of 4G)
    printf("**** Test Case 3: Technology Mismatch ****\n");
    AccessRequestPacket request3 = create_request_packet(1, segment_no++, TECH3G, "4085546805");
    send_request_toserver(client_socket, &request3, server_addr);
    sleep(1);
    
    // Scenario 4: Subscriber not in database
    printf("**** Test Case 4: Subscriber Not in Database ****\n");
    AccessRequestPacket request4 = create_request_packet(1, segment_no++, TECH4G, "4089999999");
    send_request_toserver(client_socket, &request4, server_addr);
    sleep(1);
    
    // Scenario 5: Another valid paid subscriber (paid=1)
    printf("**** Test Case 5: Another Valid Paid Subscriber ****\n");
    AccessRequestPacket request5 = create_request_packet(1, segment_no++, TECH2G, "4086808821");
    send_request_toserver(client_socket, &request5, server_addr);
}

int main() {
    int client_socket = create_udp_socket();
    struct sockaddr_in server_addr;
    setup_server_addr(&server_addr);
    
    printf("Network Access Client Started\n");
    printf("Server: %s:%d\n\n", SERVER_IP, SERVER_PORT);
    
    // Test all access scenarios
    run_test_cases(client_socket, &server_addr);
    
    close(client_socket);
    return 0;
}