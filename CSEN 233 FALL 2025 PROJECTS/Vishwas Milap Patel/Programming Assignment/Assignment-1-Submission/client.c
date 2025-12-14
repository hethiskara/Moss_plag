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

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    data_packet pkt;
    int seq = 1;

    // ---------------- FIRST BATCH: Send 5 packets (all correct) ----------------
    printf("=== Sending first batch of 5 packets (all correct) ===\n");
    
    for (int i = 1; i <= 5; i++) {
        char msg[50];
        sprintf(msg, "Hello-%d", i);

        build_data_packet(&pkt, 1, seq, msg);

        int retries = 0;
        int ack_received = 0;

        while (retries < 3 && !ack_received) {
            // Convert to network byte order before sending
            // Note: segment_no is 1 byte, so no conversion needed
            data_packet pkt_to_send = pkt;
            pkt_to_send.start_id = htons(pkt_to_send.start_id);
            pkt_to_send.type = htons(pkt_to_send.type);
            pkt_to_send.end_id = htons(pkt_to_send.end_id);
            
            sendto(sockfd, &pkt_to_send, sizeof(pkt_to_send), 0,
                   (struct sockaddr*)&server_addr, addr_len);

            // ---- Timer ----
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
                
                // Type field is at offset 3 (after start_id (2 bytes) + client_id (1 byte))
                uint16_t resp_type;
                memcpy(&resp_type, &buffer[3], sizeof(uint16_t));
                resp_type = ntohs(resp_type);

                if (resp_type == ACK_PKT) {
                    ack_packet ack;
                    recvfrom(sockfd, &ack, sizeof(ack), 0, NULL, NULL);
                    // Convert from network byte order (segment_no is 1 byte, no conversion needed)
                    ack.start_id = ntohs(ack.start_id);
                    ack.type = ntohs(ack.type);
                    ack.end_id = ntohs(ack.end_id);
                    printf("ACK received for packet %d\n", ack.segment_no);
                    seq++;
                    ack_received = 1;
                    break;
                } else {
                    reject_packet rej;
                    recvfrom(sockfd, &rej, sizeof(rej), 0, NULL, NULL);
                    // Convert from network byte order (segment_no is 1 byte, no conversion needed)
                    rej.start_id = ntohs(rej.start_id);
                    rej.type = ntohs(rej.type);
                    rej.subcode = ntohs(rej.subcode);
                    rej.end_id = ntohs(rej.end_id);
                    
                    // Display reject message based on subcode
                    if (rej.subcode == REJECT_OUT_OF_SEQUENCE) {
                        printf("REJECT: Out of sequence (0XFFF4) for packet %d\n", rej.segment_no);
                    } else if (rej.subcode == REJECT_LENGTH_MISMATCH) {
                        printf("REJECT: Length mismatch (0XFFF5) for packet %d\n", rej.segment_no);
                    } else if (rej.subcode == REJECT_END_MISSING) {
                        printf("REJECT: End of packet missing (0XFFF6) for packet %d\n", rej.segment_no);
                    } else if (rej.subcode == REJECT_DUPLICATE) {
                        printf("REJECT: Duplicate packet (0XFFF7) for packet %d\n", rej.segment_no);
                    } else {
                        printf("REJECT 0x%04X for pkt %d\n", rej.subcode, rej.segment_no);
                    }
                    // On REJECT, we still increment seq to move to next test case
                    seq++;
                    break;
                }
            }
            else {
                printf("ACK timer expired. Resending packet %d...\n", pkt.segment_no);
                retries++;
            }
        }

        if (retries == 3 && !ack_received) {
            printf("Server does not respond\n");
            seq++; // Move to next packet even if no response
        }
    }

    // ---------------- SECOND BATCH: Send 5 packets (1 correct, 4 with errors) ----------------
    printf("\n=== Sending second batch of 5 packets (1 correct, 4 with errors) ===\n");
    
    // Continue from where first batch ended (seq should be 6 now)
    // seq is already 6 from first batch
    
    for (int i = 1; i <= 5; i++) {
        char msg[50];
        sprintf(msg, "Hello-%d", i + 5); // Messages for packets 6-10

        build_data_packet(&pkt, 1, seq, msg);

        // Introduce errors for packets 7-10 (i=2,3,4,5) in second batch
        // Packet 6 (i=1) is correct
        if (i == 2) {
            pkt.segment_no = 99;          // Out of sequence
            printf("Sending packet with OUT OF SEQUENCE error (segment_no = 99, expected %d)\n", seq);
        }
        if (i == 3) {
            // Length mismatch: use the sequence number that server expects (seq-1, since previous was rejected)
            // After packet 6 is ACKed, server expects 7. After packet 7 is rejected, server still expects 7.
            // So we send packet 8 with seq=7 to match expected, but with wrong length
            pkt.segment_no = seq - 1;     // Match expected sequence number
            pkt.length = 5;               // Length mismatch (actual payload is longer)
            // Don't modify payload - keep the full string so length field (5) != actual length (7)
            printf("Sending packet with LENGTH MISMATCH error (segment_no = %d, length field = 5, actual = %zu)\n", pkt.segment_no, strlen(pkt.payload));
        }
        if (i == 4) {
            // Missing end: use the sequence number that server expects
            // After packet 8 is rejected, server still expects 7, so we send packet 9 with seq=7
            // seq is 9 at this point (after 2 REJECTs), so seq-2=7
            pkt.segment_no = seq - 2;     // Match expected sequence number (7)
            pkt.end_id = 0xFF00;          // Missing end
            printf("Sending packet with MISSING END OF PACKET error (segment_no = %d, end_id = 0XFF00)\n", pkt.segment_no);
        }
        if (i == 5) {
            // Duplicate: send as previous sequence number (6, which is less than expected 7)
            // After packet 9 is rejected, server still expects 7, so we send packet 10 with seq=6 (duplicate)
            // seq is 10 at this point (after 3 REJECTs), so seq-4=6
            pkt.segment_no = seq - 4;     // Duplicate (send as sequence number 6, which is less than expected 7)
            printf("Sending packet with DUPLICATE error (segment_no = %d, expected %d)\n", pkt.segment_no, seq);
        }

        int retries = 0;
        int ack_received = 0;

        while (retries < 3 && !ack_received) {
            // Convert to network byte order before sending
            // Note: segment_no is 1 byte, so no conversion needed
            data_packet pkt_to_send = pkt;
            pkt_to_send.start_id = htons(pkt_to_send.start_id);
            pkt_to_send.type = htons(pkt_to_send.type);
            pkt_to_send.end_id = htons(pkt_to_send.end_id);
            
            sendto(sockfd, &pkt_to_send, sizeof(pkt_to_send), 0,
                   (struct sockaddr*)&server_addr, addr_len);

            // ---- Timer ----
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
                
                // Type field is at offset 3 (after start_id (2 bytes) + client_id (1 byte))
                uint16_t resp_type;
                memcpy(&resp_type, &buffer[3], sizeof(uint16_t));
                resp_type = ntohs(resp_type);

                if (resp_type == ACK_PKT) {
                    ack_packet ack;
                    recvfrom(sockfd, &ack, sizeof(ack), 0, NULL, NULL);
                    // Convert from network byte order (segment_no is 1 byte, no conversion needed)
                    ack.start_id = ntohs(ack.start_id);
                    ack.type = ntohs(ack.type);
                    ack.end_id = ntohs(ack.end_id);
                    printf("ACK received for packet %d\n", ack.segment_no);
                    seq++;
                    ack_received = 1;
                    break;
                } else {
                    reject_packet rej;
                    recvfrom(sockfd, &rej, sizeof(rej), 0, NULL, NULL);
                    // Convert from network byte order (segment_no is 1 byte, no conversion needed)
                    rej.start_id = ntohs(rej.start_id);
                    rej.type = ntohs(rej.type);
                    rej.subcode = ntohs(rej.subcode);
                    rej.end_id = ntohs(rej.end_id);
                    
                    // Display reject message based on subcode
                    if (rej.subcode == REJECT_OUT_OF_SEQUENCE) {
                        printf("REJECT: Out of sequence (0XFFF4) for packet %d\n", rej.segment_no);
                    } else if (rej.subcode == REJECT_LENGTH_MISMATCH) {
                        printf("REJECT: Length mismatch (0XFFF5) for packet %d\n", rej.segment_no);
                    } else if (rej.subcode == REJECT_END_MISSING) {
                        printf("REJECT: End of packet missing (0XFFF6) for packet %d\n", rej.segment_no);
                    } else if (rej.subcode == REJECT_DUPLICATE) {
                        printf("REJECT: Duplicate packet (0XFFF7) for packet %d\n", rej.segment_no);
                    } else {
                        printf("REJECT 0x%04X for pkt %d\n", rej.subcode, rej.segment_no);
                    }
                    // On REJECT, we still increment seq to move to next test case
                    seq++;
                    break;
                }
            }
            else {
                printf("ACK timer expired. Resending packet %d...\n", pkt.segment_no);
                retries++;
            }
        }

        if (retries == 3 && !ack_received) {
            printf("Server does not respond\n");
            seq++; // Move to next packet even if no response
        }
    }

    return 0;
}
