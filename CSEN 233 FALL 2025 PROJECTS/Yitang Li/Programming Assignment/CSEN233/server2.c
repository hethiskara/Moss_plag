#include "include/protocol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <ctype.h>

#define DB_FILE "Verification_Database.txt"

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

    printf("Server2 listening on port %d...\n", port);

    while (1) {
        uint8_t buf[512];
        struct sockaddr_in cli_addr;
        socklen_t cli_len = sizeof(cli_addr);
        ssize_t n = recvfrom(sockfd, buf, sizeof(buf), 0,
                             (struct sockaddr *)&cli_addr, &cli_len);
        if (n < 0) {
            perror("recvfrom");
            continue;
        }
        // 验证最小包长
        if (n < (2+1+2+1+1+1+5+2)) {
            printf("Packet too small, ignoring.\n");
            continue;
        }
        uint16_t start_id = ntohs(*(uint16_t *)buf);
        if (start_id != SOP) continue;
        uint8_t client_id = buf[2];
        uint16_t type = ntohs(*(uint16_t *)(buf + 3));
        if (type != TYPE_ACCESS_PERMISSION) continue;
        uint8_t segment_no = buf[5];
        uint8_t length = buf[6];
        if (length != 6) {
            printf("Invalid length field: %d\n", length);
            continue;
        }
        uint8_t technology = buf[7];
        uint8_t source_sub_no[5];
        memcpy(source_sub_no, buf + 8, 5);
        uint16_t end_id = ntohs(*(uint16_t *)(buf + 8 + 5));
        if (end_id != EOP) continue;

        // 转换 subscriber number
        unsigned long long sub_num = 0;
        for (int i = 0; i < 5; i++) {
            sub_num = (sub_num << 8) | source_sub_no[i];
        }

        // 读取数据库
        FILE *db = fopen(DB_FILE, "r");
        if (!db) {
            perror("fopen");
            break;
        }
        char line[256];
        int found = 0, paid = 0, db_tech = 0;
        while (fgets(line, sizeof(line), db)) {
            char *token = strtok(line, " \t\n");
            if (!token) continue;
            // 处理 subscriber number 文本
            char digits[32]; int di = 0;
            for (int i = 0; token[i] && di < (int)sizeof(digits)-1; i++) {
                if (isdigit((unsigned char)token[i])) digits[di++] = token[i];
            }
            digits[di] = '\0';
            unsigned long long db_sub = strtoull(digits, NULL, 10);
            token = strtok(NULL, " \t\n"); if (!token) continue;
            int db_tech_code = (int)strtol(token, NULL, 10);
            token = strtok(NULL, " \t\n"); if (!token) continue;
            int db_paid = atoi(token);
            if (db_sub == sub_num) {
                found = 1; db_tech = db_tech_code; paid = db_paid;
                break;
            }
        }
        fclose(db);

        // 决定响应类型
        uint16_t resp_type;
        if (!found || db_tech != technology) {
            resp_type = TYPE_NOT_EXIST;
        } else if (paid == 0) {
            resp_type = TYPE_NOT_PAID;
        } else {
            resp_type = TYPE_ACCESS_OK;
        }

        // 构造并发送响应
        uint8_t resp_buf[512]; size_t resp_len = 0;
        *(uint16_t *)(resp_buf + resp_len) = htons(SOP); resp_len += 2;
        resp_buf[resp_len++] = client_id;
        *(uint16_t *)(resp_buf + resp_len) = htons(resp_type); resp_len += 2;
        resp_buf[resp_len++] = segment_no;
        resp_buf[resp_len++] = 6; // length
        resp_buf[resp_len++] = technology;
        memcpy(resp_buf + resp_len, source_sub_no, 5); resp_len += 5;
        *(uint16_t *)(resp_buf + resp_len) = htons(EOP); resp_len += 2;

        sendto(sockfd, resp_buf, resp_len, 0,
               (struct sockaddr *)&cli_addr, cli_len);
        printf("Processed subscriber %llu, tech %d, paid %d, resp=0x%X\n",
               sub_num, technology, paid, resp_type);
    }
    close(sockfd);
    return EXIT_SUCCESS;
}
