#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include "protocol.h"
#include "utils.h"

int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    data_packet recv_pkt;
    int expected_segment = 1;

    // 1. Create socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    // 2. Bind
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr));

    printf("Server running on port 8080...\n");

    while (1) {
        // 3. Receive packet into raw buffer first
        uint8_t raw_buffer[300];
        recvfrom(sockfd, raw_buffer, sizeof(raw_buffer), 0,
                 (struct sockaddr*)&client_addr, &addr_len);
        
        // Manually parse the packet to avoid struct alignment issues
        // Packet format: start_id(2) + client_id(1) + type(2) + segment_no(1) + length(1) + payload(255) + end_id(2)
        recv_pkt.start_id = (raw_buffer[0] << 8) | raw_buffer[1];
        recv_pkt.client_id = raw_buffer[2];
        recv_pkt.type = (raw_buffer[3] << 8) | raw_buffer[4];
        recv_pkt.segment_no = raw_buffer[5];  // 1 byte, no conversion needed
        recv_pkt.length = raw_buffer[6];
        
        // Copy payload (entire 255-byte buffer is sent, but only first 'length' bytes are valid)
        memcpy(recv_pkt.payload, &raw_buffer[7], 255);
        recv_pkt.payload[254] = '\0';  // Ensure null termination for safety (last byte of 255-byte array)
        
        // Get end_id (at fixed offset: 7 + 255 = 262)
        int end_id_offset = 7 + 255;
        recv_pkt.end_id = (raw_buffer[end_id_offset] << 8) | raw_buffer[end_id_offset + 1];

        printf("Received packet %d (expected: %d)\n", recv_pkt.segment_no, expected_segment);

        // ------------- ERROR HANDLING --------------------

        // Case 1: Out of sequence (check first, before other validations)
        if (recv_pkt.segment_no != expected_segment && recv_pkt.segment_no >= expected_segment) {
            printf("ERROR: Packet %d is out of sequence. Expected packet %d. Sending REJECT (0XFFF4)\n", 
                   recv_pkt.segment_no, expected_segment);
            reject_packet rej = {
                htons(START_OF_PKT),
                recv_pkt.client_id,
                htons(REJECT_PKT),
                recv_pkt.segment_no,  // 1 byte, no conversion needed
                htons(REJECT_OUT_OF_SEQUENCE),
                htons(END_OF_PKT)
            };
            sendto(sockfd, &rej, sizeof(rej), 0,
                   (struct sockaddr*)&client_addr, addr_len);
            continue;
        }

        // Case 4: Duplicate packet (check before other validations)
        if (recv_pkt.segment_no < expected_segment) {
            printf("ERROR: Packet %d is a duplicate. Expected packet %d. Sending REJECT (0XFFF7)\n", 
                   recv_pkt.segment_no, expected_segment);
            reject_packet rej = {
                htons(START_OF_PKT),
                recv_pkt.client_id,
                htons(REJECT_PKT),
                recv_pkt.segment_no,  // 1 byte, no conversion needed
                htons(REJECT_DUPLICATE),
                htons(END_OF_PKT)
            };
            sendto(sockfd, &rej, sizeof(rej), 0,
                   (struct sockaddr*)&client_addr, addr_len);
            continue;
        }

        // Case 2: Length mismatch
        // Check if length field matches the actual payload length
        // The payload should have exactly 'length' bytes of data before the null terminator
        size_t actual_len = strlen(recv_pkt.payload);
        
        if (recv_pkt.length != actual_len) {
            printf("ERROR: Length mismatch for packet %d. Length field: %d, Actual payload length: %zu. Sending REJECT (0XFFF5)\n", 
                   recv_pkt.segment_no, recv_pkt.length, actual_len);
            reject_packet rej = {
                htons(START_OF_PKT),
                recv_pkt.client_id,
                htons(REJECT_PKT),
                recv_pkt.segment_no,  // 1 byte, no conversion needed
                htons(REJECT_LENGTH_MISMATCH),
                htons(END_OF_PKT)
            };
            sendto(sockfd, &rej, sizeof(rej), 0,
                   (struct sockaddr*)&client_addr, addr_len);
            continue;
        }

        // Case 3: Missing end of packet
        if (recv_pkt.end_id != END_OF_PKT) {
            printf("ERROR: Missing end of packet identifier for packet %d. End ID: 0X%04X (expected 0XFFFF). Sending REJECT (0XFFF6)\n", 
                   recv_pkt.segment_no, recv_pkt.end_id);
            reject_packet rej = {
                htons(START_OF_PKT),
                recv_pkt.client_id,
                htons(REJECT_PKT),
                recv_pkt.segment_no,  // 1 byte, no conversion needed
                htons(REJECT_END_MISSING),
                htons(END_OF_PKT)
            };
            sendto(sockfd, &rej, sizeof(rej), 0,
                   (struct sockaddr*)&client_addr, addr_len);
            continue;
        }

        // ---------------- SEND ACK ---------------------
        printf("Packet %d is correct. Sending ACK\n", recv_pkt.segment_no);
        ack_packet ack = {
            htons(START_OF_PKT),
            recv_pkt.client_id,
            htons(ACK_PKT),
            recv_pkt.segment_no,  // 1 byte, no conversion needed
            htons(END_OF_PKT)
        };

        sendto(sockfd, &ack, sizeof(ack), 0,
               (struct sockaddr*)&client_addr, addr_len);

        expected_segment++;
    }

    return 0;
}
