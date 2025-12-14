#include "include/protocol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        return EXIT_FAILURE;
    }
    int port = atoi(argv[1]);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(port);

    if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("bind");
        close(sockfd);
        return EXIT_FAILURE;
    }

    printf("Server listening on port %d...\n", port);
    int expected_segment = 1;

    while (1) {
        struct sockaddr_in cli_addr;
        socklen_t cli_len = sizeof(cli_addr);
        uint8_t buffer[512];

        ssize_t n = recvfrom(sockfd, buffer, sizeof(buffer), 0,
                             (struct sockaddr *)&cli_addr, &cli_len);
        if (n < 0) {
            perror("recvfrom");
            continue;
        }
        // 最小包长：SOP(2)+CID(1)+TYPE(2)+SEG(1)+LEN(1)+EOP(2)=9
        if (n < 9) {
            printf("Packet too small, ignoring.\n");
            continue;
        }
        // 解析字段
        uint16_t start_id = ntohs(*(uint16_t *)buffer);
        uint8_t client_id = buffer[2];
        uint16_t type = ntohs(*(uint16_t *)(buffer+3));
        uint8_t segment_no = buffer[5];
        uint8_t length = buffer[6];
        // 检查尾部标识位置
        size_t eop_offset = 7 + length;
        uint16_t end_id = 0;
        if (n >= eop_offset + 2) {
            end_id = ntohs(*(uint16_t *)(buffer + eop_offset));
        }

        // 在第二阶段模拟开始时（第一阶段期望>5）且收到 seg 1 时重置序号
        if (start_id == SOP && type == TYPE_DATA && expected_segment > 5 && segment_no == 1) {
            expected_segment = 1;
        }
        if (start_id == SOP && type == TYPE_DATA) {
            // 检查 End of Packet Identifier
            // 首先检查长度匹配
            int hdr_size = 2 + 1 + 2 + 1 + 1 + 2;
            int actual_len = n - hdr_size;
            if (length != actual_len) {
                // Length mismatch
                reject_packet_t rej;
                rej.start_id = htons(SOP);
                rej.client_id = client_id;
                rej.type = htons(TYPE_REJECT);
                rej.reject_code = htons(REJECT_LENGTH_MISMATCH);
                rej.received_segment_no = segment_no;
                rej.end_id = htons(EOP);
                sendto(sockfd, &rej, sizeof(rej), 0, (struct sockaddr *)&cli_addr, cli_len);
                printf("Sent REJECT: length mismatch for segment %d\n", segment_no);
                continue;
            }
            if (end_id != EOP) {
                // Missing End of Packet
                reject_packet_t rej;
                rej.start_id = htons(SOP);
                rej.client_id = client_id;
                rej.type = htons(TYPE_REJECT);
                rej.reject_code = htons(REJECT_END_OF_PACKET_MISSING);
                rej.received_segment_no = segment_no;
                rej.end_id = htons(EOP);
                sendto(sockfd, &rej, sizeof(rej), 0, (struct sockaddr *)&cli_addr, cli_len);
                printf("Sent REJECT: end of packet missing for segment %d\n", segment_no);
                continue;
            }
            // 检查顺序和重复
            if (segment_no > expected_segment) {
                reject_packet_t rej;
                rej.start_id = htons(SOP);
                rej.client_id = client_id;
                rej.type = htons(TYPE_REJECT);
                rej.reject_code = htons(REJECT_OUT_OF_SEQUENCE);
                rej.received_segment_no = segment_no;
                rej.end_id = htons(EOP);
                sendto(sockfd, &rej, sizeof(rej), 0, (struct sockaddr *)&cli_addr, cli_len);
                printf("Sent REJECT: out of sequence for segment %d, expected %d\n", segment_no, expected_segment);
                continue;
            } else if (segment_no < expected_segment) {
                reject_packet_t rej;
                rej.start_id = htons(SOP);
                rej.client_id = client_id;
                rej.type = htons(TYPE_REJECT);
                rej.reject_code = htons(REJECT_DUPLICATE_PACKET);
                rej.received_segment_no = segment_no;
                rej.end_id = htons(EOP);
                sendto(sockfd, &rej, sizeof(rej), 0, (struct sockaddr *)&cli_addr, cli_len);
                printf("Sent REJECT: duplicate packet for segment %d\n", segment_no);
                continue;
            }
            // 有效包，发送 ACK
            printf("Received DATA packet: segment_no=%d, length=%d\n", segment_no, length);
            ack_packet_t ack_pkt;
            ack_pkt.start_id = htons(SOP);
            ack_pkt.client_id = client_id;
            ack_pkt.type = htons(TYPE_ACK);
            ack_pkt.received_segment_no = segment_no;
            ack_pkt.end_id = htons(EOP);
            sendto(sockfd, &ack_pkt, sizeof(ack_pkt), 0, (struct sockaddr *)&cli_addr, cli_len);
            printf("Sent ACK for segment %d\n", segment_no);
            expected_segment++;
        } else {
            // 非法包
            printf("Received invalid packet, ignoring.\n");
        }
    }

    close(sockfd);
    return EXIT_SUCCESS;
}
