#include "include/protocol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <errno.h>

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <server_ip> <port> <client_id>\n", argv[0]);
        return EXIT_FAILURE;
    }
    const char *server_ip = argv[1];
    int port = atoi(argv[2]);
    uint8_t client_id = (uint8_t)atoi(argv[3]);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }
    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    inet_pton(AF_INET, server_ip, &serv_addr.sin_addr);

    // 设置接收超时
    struct timeval tv;
    tv.tv_sec = 3;
    tv.tv_usec = 0;
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    for (uint8_t seg = 1; seg <= 5; seg++) {
        data_packet_t pkt;
        pkt.start_id = htons(SOP);
        pkt.client_id = client_id;
        pkt.type = htons(TYPE_DATA);
        pkt.segment_no = seg;
        // 构造示例负载
        char msg[255];
        int msg_len = snprintf(msg, sizeof(msg), "Segment %d from client %d", seg, client_id);
        pkt.length = (uint8_t)msg_len;
        memcpy(pkt.payload, msg, msg_len);
        pkt.end_id = htons(EOP);

        int retries = 0;
        while (retries < 3) {
            // 构建发送缓冲区，确保 EOP 紧跟 payload 之后
            uint8_t send_buf[512];
            size_t buf_len = 0;
            // Start ID
            *(uint16_t *)(send_buf + buf_len) = htons(SOP);
            buf_len += 2;
            // Client ID
            send_buf[buf_len++] = client_id;
            // Type
            *(uint16_t *)(send_buf + buf_len) = htons(TYPE_DATA);
            buf_len += 2;
            // Segment No
            send_buf[buf_len++] = seg;
            // Length
            send_buf[buf_len++] = pkt.length;
            // Payload
            memcpy(send_buf + buf_len, pkt.payload, pkt.length);
            buf_len += pkt.length;
            // End ID
            *(uint16_t *)(send_buf + buf_len) = htons(EOP);
            buf_len += 2;
            sendto(sockfd, send_buf, buf_len, 0,
                   (struct sockaddr *)&serv_addr, sizeof(serv_addr));
            printf("Sent DATA segment %d, attempt %d\n", seg, retries+1);

            // 等待 ACK 或 REJECT
            uint8_t buf[512];
            struct sockaddr_in from;
            socklen_t from_len = sizeof(from);
            ssize_t n = recvfrom(sockfd, buf, sizeof(buf), 0,
                                 (struct sockaddr *)&from, &from_len);
            if (n < 0) {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    printf("ACK timeout for segment %d, retransmitting (attempt %d)\n", seg, retries+1);
                    retries++;
                    continue;
                } else {
                    perror("recvfrom");
                    close(sockfd);
                    return EXIT_FAILURE;
                }
            }
            // 解析包类型
            uint16_t rstart = ntohs(*(uint16_t *)buf);
            uint16_t rtype = ntohs(*(uint16_t *)(buf+3));
            if (rstart != SOP) continue;

            if (rtype == TYPE_ACK) {
                ack_packet_t *ack = (ack_packet_t *)buf;
                printf("Received ACK for segment %d\n", ack->received_segment_no);
                break;
            } else if (rtype == TYPE_REJECT) {
                reject_packet_t *rej = (reject_packet_t *)buf;
                uint16_t code = ntohs(rej->reject_code);
                printf("Received REJECT for segment %d, code=0x%X\n", rej->received_segment_no, code);
                break;
            }
        }
        if (retries == 3) {
            printf("Server does not respond\n");
            close(sockfd);
            return EXIT_FAILURE;
        }
    }

    // 第二阶段：错误模拟
    printf("\nStarting error simulation phase...\n");
    for (uint8_t sim = 1; sim <= 5; sim++) {
        data_packet_t pkt;
        pkt.start_id = htons(SOP);
        pkt.client_id = client_id;
        pkt.type = htons(TYPE_DATA);
        char msg[255];
        int msg_len;
        switch (sim) {
            case 1: // 正确包
                pkt.segment_no = 1;
                msg_len = snprintf(msg, sizeof(msg), "Good segment 1");
                pkt.length = (uint8_t)msg_len;
                memcpy(pkt.payload, msg, msg_len);
                pkt.end_id = htons(EOP);
                break;
            case 2: // 序列错误：发送 seg_no 4
                pkt.segment_no = 4;
                msg_len = snprintf(msg, sizeof(msg), "Out-of-sequence segment 4");
                pkt.length = (uint8_t)msg_len;
                memcpy(pkt.payload, msg, msg_len);
                pkt.end_id = htons(EOP);
                break;
            case 3: // 长度不匹配
                pkt.segment_no = 2;
                msg_len = snprintf(msg, sizeof(msg), "Length mismatch seg 2");
                pkt.length = (uint8_t)(msg_len + 5); // 故意错乱
                memcpy(pkt.payload, msg, msg_len);
                pkt.end_id = htons(EOP);
                break;
            case 4: // 缺少 EOP
                pkt.segment_no = 3;
                msg_len = snprintf(msg, sizeof(msg), "Missing EOP seg 3");
                pkt.length = (uint8_t)msg_len;
                memcpy(pkt.payload, msg, msg_len);
                pkt.end_id = htons(0x0000); // 故意错误
                break;
            case 5: // 重复包：重复发送 seg 1
                pkt.segment_no = 1;
                msg_len = snprintf(msg, sizeof(msg), "Duplicate segment 1");
                pkt.length = (uint8_t)msg_len;
                memcpy(pkt.payload, msg, msg_len);
                pkt.end_id = htons(EOP);
                break;
        }
        // 发送并等待响应
        // 构建发送缓冲区，确保 EOP 紧跟实际 payload 之后，length 字段可模拟错误
        uint8_t send_buf[512];
        size_t buf_len = 0;
        *(uint16_t *)(send_buf + buf_len) = htons(SOP); buf_len += 2;
        send_buf[buf_len++] = client_id;
        *(uint16_t *)(send_buf + buf_len) = htons(TYPE_DATA); buf_len += 2;
        send_buf[buf_len++] = pkt.segment_no;
        // 写入 length 字段（可能为错误值）
        send_buf[buf_len++] = pkt.length;
        // 根据场景决定实际发送的 payload 字节数
        int payload_bytes = pkt.length;
        if (sim == 3) {
            // 长度不匹配场景：实际只发送原始 msg_len 字节
            payload_bytes = msg_len;
        }
        memcpy(send_buf + buf_len, pkt.payload, payload_bytes);
        buf_len += payload_bytes;
        // 写入 End of Packet
        uint16_t eop = (pkt.end_id == 0 ? 0 : EOP);
        *(uint16_t *)(send_buf + buf_len) = htons(eop); buf_len += 2;
        sendto(sockfd, send_buf, buf_len, 0, (struct sockaddr *)&serv_addr, sizeof(serv_addr));
        printf("Sent simulated packet %d (segment_no=%d)\n", sim, pkt.segment_no);

        uint8_t buf[512];
        struct sockaddr_in from;
        socklen_t from_len = sizeof(from);
        ssize_t n = recvfrom(sockfd, buf, sizeof(buf), 0,
                             (struct sockaddr *)&from, &from_len);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                printf("Timeout on simulated packet %d\n", sim);
                continue;
            }
        } else {
            uint16_t rstart = ntohs(*(uint16_t *)buf);
            uint16_t rtype = ntohs(*(uint16_t *)(buf+3));
            if (rstart == SOP) {
                if (rtype == TYPE_ACK) {
                    ack_packet_t *ack = (ack_packet_t *)buf;
                    printf("[Sim %d] Received ACK for segment %d\n", sim, ack->received_segment_no);
                } else if (rtype == TYPE_REJECT) {
                    reject_packet_t *rej = (reject_packet_t *)buf;
                    uint16_t code = ntohs(rej->reject_code);
                    printf("[Sim %d] Received REJECT for segment %d, code=0x%X\n", sim, rej->received_segment_no, code);
                }
            }
        }
    }

    close(sockfd);
    return EXIT_SUCCESS;
}
