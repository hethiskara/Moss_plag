// client.c (Assignment 2)
// Kaicheng Luo 07700025177
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include "protocol.h"

// Build an access permission request packet
void build_request(ACCESS_PACKET *pkt, int seg,
                   const char *tech, const char *subscriber)
{
    memset(pkt, 0, sizeof(*pkt));

    pkt->startID  = START_ID;
    pkt->clientID = CLIENT_ID;
    pkt->type     = TYPE_ACC_PER;
    pkt->segment  = (unsigned char)seg;
    pkt->length   = (unsigned char)(strlen(tech) + strlen(subscriber));

    strncpy(pkt->technology, tech, 2);
    pkt->technology[2] = '\0';

    strncpy(pkt->subscriber, subscriber, 15);
    pkt->subscriber[15] = '\0';

    pkt->endID = END_ID;
}

// Send request with a 3-second timer and up to 3 retries
void send_with_timer(int sockfd, ACCESS_PACKET *req,
                     struct sockaddr_in *serverAddr)
{
    socklen_t addrLen = sizeof(*serverAddr);
    int retries = 0;

    while (retries < 3) {
        printf("\n[Client] Sending request: seg=%d, tech=%s, sub=%s\n",
               req->segment, req->technology, req->subscriber);

        // Send request to server
        sendto(sockfd, req, sizeof(*req), 0,
               (struct sockaddr*)serverAddr, addrLen);

        // Setup 3-second timeout using select()
        fd_set readfds;
        struct timeval tv;
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);
        tv.tv_sec = 3;
        tv.tv_usec = 0;

        int ready = select(sockfd + 1, &readfds, NULL, NULL, &tv);
        if (ready == 0) {          // Timeout
            printf("[Client] Timeout! Retrying... (%d/3)\n", retries + 1);
            retries++;
            continue;
        }

        // Receive response packet
        unsigned char buf[1024];
        memset(buf, 0, sizeof(buf));

        ssize_t n = recvfrom(sockfd, buf, sizeof(buf), 0,
                             (struct sockaddr*)serverAddr, &addrLen);
        if (n <= 0) {
            perror("recvfrom");
            retries++;
            continue;
        }

        // Interpret response based on header type
        HEADER *hdr = (HEADER*)buf;
        ACCESS_PACKET *resp = (ACCESS_PACKET*)buf;

        if (hdr->type == TYPE_ACC_OK) {
            printf("[Client] Access_OK: %s (%s)\n",
                   resp->subscriber, resp->technology);
            return;
        } else if (hdr->type == TYPE_NOT_PAID) {
            printf("[Client] Not_paid: %s (%s)\n",
                   resp->subscriber, resp->technology);
            return;
        } else if (hdr->type == TYPE_NOT_EXIST) {
            printf("[Client] Not_exist: %s (%s)\n",
                   resp->subscriber, resp->technology);
            return;
        } else {
            printf("[Client] Unknown response type: 0x%X\n", hdr->type);
            retries++;
        }
    }

    printf("[Client] Server does not respond\n");
}

int main() {
    int sockfd;
    struct sockaddr_in serverAddr;

    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("socket"); exit(1); }

    // Configure server address (127.0.0.1:8080)
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port   = htons(SERVER_PORT);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    printf("ASSIGNMENT2 CLIENT START\n");

    ACCESS_PACKET req;

    // 1. Paid = 1 → Access_OK
    build_request(&req, 1, "04", "408-554-6805");
    send_with_timer(sockfd, &req, &serverAddr);

    // 2. Paid = 0 → Not_paid
    build_request(&req, 2, "03", "408-666-8821");
    send_with_timer(sockfd, &req, &serverAddr);

    // 3. Number exists but tech mismatch → Not_exist
    build_request(&req, 3, "04", "408-680-8821");
    send_with_timer(sockfd, &req, &serverAddr);

    // 4. Number does not exist → Not_exist
    build_request(&req, 4, "05", "999-999-9999");
    send_with_timer(sockfd, &req, &serverAddr);

    close(sockfd);
    return 0;
}
