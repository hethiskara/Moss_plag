#include "include/protocol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <errno.h>
#include <ctype.h>
#include <sys/time.h>

int main(int argc, char *argv[]) {
    if (argc < 6) {
        fprintf(stderr, "Usage: %s <server_ip> <port> <client_id> <technology> <subscriber_no>\n", argv[0]);
        return EXIT_FAILURE;
    }
    const char *server_ip = argv[1];
    int port = atoi(argv[2]);
    uint8_t client_id = (uint8_t)atoi(argv[3]);
    uint8_t technology = (uint8_t)strtol(argv[4], NULL, 10);
    
    // 解析 subscriber_no，去除非数字字符
    char *sub_str = argv[5];
    char digits[32];
    int di = 0;
    for (int i = 0; sub_str[i] && di < (int)sizeof(digits)-1; i++) {
        if (isdigit((unsigned char)sub_str[i])) {
            digits[di++] = sub_str[i];
        }
    }
    digits[di] = '\0';
    unsigned long long sub_num = strtoull(digits, NULL, 10);
    uint8_t sub_bytes[5] = {0};
    for (int i = 4; i >= 0; i--) {
        sub_bytes[i] = sub_num & 0xFF;
        sub_num >>= 8;
    }

    // 创建 UDP 套接字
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
    struct timeval tv = {3, 0};
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    // 构造访问权限请求包
    access_request_packet_t req;
    req.start_id = htons(SOP);
    req.client_id = client_id;
    req.type = htons(TYPE_ACCESS_PERMISSION);
    req.segment_no = 1;
    req.length = 6; // technology(1) + subscriber_no(5)
    req.technology = technology;
    memcpy(req.source_subscriber_no, sub_bytes, 5);
    req.end_id = htons(EOP);

    // 发送并重传机制
    int retries = 0;
    uint8_t buf[512];
    struct sockaddr_in from;
    socklen_t from_len = sizeof(from);
    while (retries < 3) {
        sendto(sockfd, &req, sizeof(req), 0, (struct sockaddr *)&serv_addr, sizeof(serv_addr));
        printf("Sent access request, attempt %d\n", retries+1);
        ssize_t n = recvfrom(sockfd, buf, sizeof(buf), 0, (struct sockaddr *)&from, &from_len);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                printf("Timeout, retrying...\n");
                retries++;
                continue;
            } else {
                perror("recvfrom");
                close(sockfd);
                return EXIT_FAILURE;
            }
        }
        break;
    }
    if (retries == 3) {
        fprintf(stderr, "No response from server, exiting.\n");
        close(sockfd);
        return EXIT_FAILURE;
    }

    // 解析服务器响应
    uint16_t resp_type = ntohs(*(uint16_t *)(buf + 3));
    switch (resp_type) {
        case TYPE_NOT_PAID:
            printf("Subscriber has not paid.\n");
            break;
        case TYPE_NOT_EXIST:
            printf("Subscriber does not exist.\n");
            break;
        case TYPE_ACCESS_OK:
            printf("Subscriber permitted to access the network.\n");
            break;
        default:
            printf("Received unknown response type: 0x%X\n", resp_type);
            break;
    }

    close(sockfd);
    return EXIT_SUCCESS;
}
