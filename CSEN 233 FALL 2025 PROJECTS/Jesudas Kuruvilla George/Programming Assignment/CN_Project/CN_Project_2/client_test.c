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

void send_request(uint64_t sub_no, unsigned char tech, unsigned char client_id) {
    int sockfd;
    struct sockaddr_in servaddr;
    Packet pkt;

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    servaddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    pkt.start_id[0] = 0xFF;
    pkt.start_id[1] = 0xFF;
    pkt.client_id = client_id;
    pkt.acc = htons(0xFFF8);
    pkt.seg_no = 1;
    pkt.length = sizeof(Packet);
    pkt.tech = tech;
    pkt.sub_no = htonll(sub_no);
    pkt.end_id[0] = 0xFF;
    pkt.end_id[1] = 0xFF;

    sendto(sockfd, &pkt, sizeof(pkt), 0, (struct sockaddr *)&servaddr, sizeof(servaddr));
    printf("Client %d: Request sent (Subscriber: %llu, Tech: %d)\n", client_id, sub_no, tech);

    recvfrom(sockfd, &pkt, sizeof(pkt), 0, NULL, NULL);
    printf("Client %d: Response received. Status code: 0x%X\n\n", client_id, ntohs(pkt.acc));

    close(sockfd);
}

int main() {
    // Case 1: Subscriber exists & paid
    send_request(4085546805, 4, 1); 

    // Case 2: Subscriber exists but not paid
    send_request(4086668821, 3, 2);

    // Case 3: Subscriber does not exist
    send_request(9999999999, 4, 3);

    return 0;
}