#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdint.h>

#define PORT 9002

#pragma pack(1)
typedef struct {
    char start_id[2];
    unsigned char client_id;
    unsigned short acc;
    unsigned char seg_no;
    unsigned char length;
    unsigned char tech;
    uint64_t sub_no;
    char end_id[2];
} Packet;
#pragma pack()

typedef struct {
    uint64_t sub_no;
    unsigned char tech;
    int paid;
} Subscriber;

Subscriber db[100];
int db_count = 0;

void load_database() {
    FILE *fp = fopen("Verification_Database.txt", "r");
    if (!fp) {
        perror("File open failed");
        exit(1);
    }
    while (fscanf(fp, "%llu %hhu %d", &db[db_count].sub_no, &db[db_count].tech, &db[db_count].paid) != EOF) {
        db_count++;
    }
    fclose(fp);
}

unsigned short check_access(Packet *p) {
    for (int i = 0; i < db_count; i++) {
        if (db[i].sub_no == p->sub_no) {
            if (db[i].tech != p->tech) return 0xFFFA;
            if (db[i].paid == 0) return 0xFFF9;
            return 0xFFFB;
        }
    }
    return 0xFFFA;
}

int main() {
    int sockfd;
    struct sockaddr_in servaddr, cliaddr;
    socklen_t len;
    Packet pkt;

    load_database();

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(PORT);

    bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr));

    printf("Server listening on port %d...\n", PORT);

    while (1) {
        len = sizeof(cliaddr);
        int n = recvfrom(sockfd, &pkt, sizeof(pkt), 0, (struct sockaddr *)&cliaddr, &len);
        if (n > 0) {
            pkt.sub_no = ntohll(pkt.sub_no);
            printf("Received request from client %d, Subscriber: %llu, Tech: %d\n",
                   pkt.client_id, pkt.sub_no, pkt.tech);

            unsigned short status = check_access(&pkt);
            pkt.acc = htons(status);
            pkt.sub_no = htonll(pkt.sub_no);

            sendto(sockfd, &pkt, sizeof(pkt), 0, (struct sockaddr *)&cliaddr, len);
            printf("Response sent with code 0x%X\n", status);
        }
    }

    close(sockfd);
    return 0;
}
