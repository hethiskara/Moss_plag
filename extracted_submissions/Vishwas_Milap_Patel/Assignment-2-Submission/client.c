#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <unistd.h>
#include <netinet/in.h>
#include "protocol.h"
#include "utils.h"

int main() {
    int sockfd;
    struct sockaddr_in server_addr;
    socklen_t addr_len = sizeof(server_addr);
    access_request_packet req_pkt;
    access_response_packet resp_pkt;
    
    // Create socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        return 1;
    }
    
    // Setup server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    
    printf("=== Access Permission Request Client ===\n\n");
    
    // Test cases: You can modify these to test different scenarios
    struct {
        const char *subscriber;
        uint8_t technology;
        const char *payload;
    } test_cases[] = {
        {"408-554-6805", TECH_4G, "Request access"},  // Should be ACC_OK (paid, 4G)
        {"408-666-8821", TECH_3G, "Request access"},  // Should be NOT_PAID (not paid, 3G)
        {"408-680-8821", TECH_2G, "Request access"},  // Should be ACC_OK (paid, 2G)
        {"408-999-9999", TECH_5G, "Request access"}, // Should be NOT_EXIST (not in database)
        {"408-554-6805", TECH_5G, "Request access"},  // Should be NOT_EXIST (wrong technology)
    };
    
    int num_tests = sizeof(test_cases) / sizeof(test_cases[0]);
    
    for (int i = 0; i < num_tests; i++) {
        uint8_t segment_no = i + 1;
        
        // Build request packet
        build_access_request(&req_pkt, 1, segment_no, test_cases[i].technology,
                           test_cases[i].subscriber, test_cases[i].payload);
        
        printf("Test %d: Requesting access for %s (%dG)\n", 
               i + 1, test_cases[i].subscriber, test_cases[i].technology);
        
        int retries = 0;
        int response_received = 0;
        
        while (retries < 3 && !response_received) {
            // Convert to network byte order before sending
            access_request_packet pkt_to_send = req_pkt;
            pkt_to_send.start_id = htons(pkt_to_send.start_id);
            pkt_to_send.acc_per = htons(pkt_to_send.acc_per);
            pkt_to_send.end_id = htons(pkt_to_send.end_id);
            
            sendto(sockfd, &pkt_to_send, sizeof(pkt_to_send), 0,
                   (struct sockaddr*)&server_addr, addr_len);
            
            // Setup timer (3 seconds)
            fd_set fds;
            FD_ZERO(&fds);
            FD_SET(sockfd, &fds);
            
            struct timeval t;
            t.tv_sec = 3;
            t.tv_usec = 0;
            
            int activity = select(sockfd + 1, &fds, NULL, NULL, &t);
            
            if (activity > 0) {
                // Got response - peek at the type field (offset 3: after start_id(2) + client_id(1))
                uint8_t buffer[10];
                recvfrom(sockfd, buffer, sizeof(buffer),
                         MSG_PEEK, (struct sockaddr*)&server_addr, &addr_len);
                
                // Type field is at offset 3
                uint16_t resp_type;
                memcpy(&resp_type, &buffer[3], sizeof(uint16_t));
                resp_type = ntohs(resp_type);
                
                // Receive full response
                recvfrom(sockfd, &resp_pkt, sizeof(resp_pkt), 0, NULL, NULL);
                
                // Convert from network byte order
                resp_pkt.start_id = ntohs(resp_pkt.start_id);
                resp_pkt.type = ntohs(resp_pkt.type);
                resp_pkt.end_id = ntohs(resp_pkt.end_id);
                
                // Convert subscriber number to string
                char subscriber_str[20];
                subscriber_bytes_to_str(resp_pkt.subscriber_no, subscriber_str, 20);
                
                // Display response
                if (resp_pkt.type == ACC_OK) {
                    printf("  ✓ Access GRANTED (0XFFFB)\n");
                    printf("  Message: %s\n", resp_pkt.payload);
                } else if (resp_pkt.type == NOT_PAID) {
                    printf("  ✗ Access DENIED - Not Paid (0XFFF9)\n");
                    printf("  Message: %s\n", resp_pkt.payload);
                } else if (resp_pkt.type == NOT_EXIST) {
                    printf("  ✗ Access DENIED - Not Exist (0XFFFA)\n");
                    printf("  Message: %s\n", resp_pkt.payload);
                } else {
                    printf("  Unknown response type: 0X%04X\n", resp_pkt.type);
                }
                
                response_received = 1;
            } else {
                printf("  ACK timer expired. Resending request...\n");
                retries++;
            }
        }
        
        if (retries == 3 && !response_received) {
            printf("  ✗ Server does not respond\n");
        }
        
        printf("\n");
    }
    
    close(sockfd);
    return 0;
}

