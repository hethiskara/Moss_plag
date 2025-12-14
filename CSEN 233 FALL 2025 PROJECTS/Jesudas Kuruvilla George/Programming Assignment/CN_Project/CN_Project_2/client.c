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

int main() {
    int sockfd;
    struct sockaddr_in servaddr;
    Packet pkt;

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    servaddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    pkt.start_id[0] = 0xFF;
    pkt.start_id[1] = 0xFF;
    pkt.client_id = 1;
    pkt.acc = htons(0xFFF8);
    pkt.seg_no = 1;
    pkt.length = sizeof(Packet);
    pkt.tech = 4; // 4G
    pkt.sub_no = htonll(4085546805);
    pkt.end_id[0] = 0xFF;
    pkt.end_id[1] = 0xFF;

    sendto(sockfd, &pkt, sizeof(pkt), 0, (struct sockaddr *)&servaddr, sizeof(servaddr));
    printf("Request sent\n");

    recvfrom(sockfd, &pkt, sizeof(pkt), 0, NULL, NULL);
    printf("Response received. Status code: 0x%X\n", ntohs(pkt.acc));

    close(sockfd);
    return 0;
}
