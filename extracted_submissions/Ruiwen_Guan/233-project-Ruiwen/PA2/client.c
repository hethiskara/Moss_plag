/* This is the client file that sends packets to the server.
 * Author: Ruiwen Guan
 */
#include "packet.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

#define SERVER_PORT 8000
#define SERVER_IP "127.0.0.1"
#define CLIENT_ID 0x01
#define TIMEOUT_SEC 3
#define MAX_RETRIES 3

/* This function waits for ACK or resend the packet */
int send_and_wait(int sockfd, Packet *pkt, struct sockaddr_in *serverAddr)
{
    socklen_t addrLen = sizeof(*serverAddr);
    fd_set readfds;
    struct timeval timeout;

    int retries = 0;
    while (retries < MAX_RETRIES)
    {
        // send again the packet
        ssize_t sent = sendto(
            sockfd,
            pkt,
            sizeof(Packet),
            0,
            (struct sockaddr *)serverAddr,
            addrLen);

        if (sent < 0)
        {
            perror("sendto failed");
            exit(1);
        }

        printf("Sent packet #%d (attempt %d)\n", pkt->segNum, retries + 1);
        // Setup timer
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);

        timeout.tv_sec = TIMEOUT_SEC;
        timeout.tv_usec = 0;

        int rv = select(sockfd + 1, &readfds, NULL, NULL, &timeout);

        if (rv == 0)
        {
            printf("ACK timer expired. No response from server.\n");
            retries++;
            continue; // retry
        }
        else if (rv < 0)
        {
            perror("select failed");
            exit(1);
        }
        unsigned char buffer[512];
        ssize_t received = recvfrom(
            sockfd,
            buffer,
            sizeof(buffer),
            0,
            NULL,
            NULL);
        AckPacket *ack = (AckPacket *)buffer;
        RejectPacket *rej = (RejectPacket *)buffer;
        if (ack->type == ACK)
        {
            printf("Received ACK for packet %d\n", ack->segNum);
            return 1;
        }
        else if (ack->type == REJECT)
        {
            printf("Received REJECT (subcode=0x%X) for packet %d\n", rej->subcode, rej->segNum);
            retries++;
        }
    }
    printf("Server does not respond\n");
    return 0;
}

void send_request(int sockfd,
                  struct sockaddr_in *servaddr,
                  socklen_t addrlen,
                  unsigned char clientID,
                  unsigned char segNum,
                  unsigned char tech,
                  const char *subNum)
{
    Packet pkt;
    memset(&pkt, 0, sizeof(pkt));

    pkt.startID = START_ID;
    pkt.endID = END_ID;

    pkt.clientID = clientID;
    pkt.segNum = segNum;
    pkt.type = ACC_PER; // access permission request
    pkt.tech = tech;

    // copy subscriber number as string
    strncpy(pkt.subNum, subNum, sizeof(pkt.subNum) - 1);
    pkt.subNum[sizeof(pkt.subNum) - 1] = '\0';

    // length: bytes in payload
    pkt.length = (unsigned char)(1 + strlen(pkt.subNum));

    printf("\n=== Sending request (segNum=%u) ===\n", pkt.segNum);
    printf("  clientID=%u, type=0x%X, tech=%u, subNum=%s\n",
           pkt.clientID, pkt.type, pkt.tech, pkt.subNum);

    // 1) send and wait for ACK / REJECT with retries
    if (!send_and_wait(sockfd, &pkt, servaddr))
    {
        printf("Giving up on segNum=%u due to no ACK/REJECT\n", pkt.segNum);
        return;
    }
    // 2) after ACK, receive the final response Packet
    Packet resp;
    memset(&resp, 0, sizeof(resp));

    ssize_t recvd = recvfrom(sockfd, &resp, sizeof(resp), 0, NULL, NULL);
    if (recvd < 0)
    {
        perror("recvfrom failed");
        return;
    }

    printf(">>> Received response:\n");
    printf("  startID=0x%04X, clientID=%u, type=0x%04X\n",
           resp.startID, resp.clientID, resp.type);
    printf("  segNum=%u, length=%u, tech=%u, subNum=%s, endID=0x%04X\n",
           resp.segNum, resp.length, resp.tech, resp.subNum, resp.endID);
}

int main(void)
{
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(SERVER_PORT);

    if (inet_pton(AF_INET, SERVER_IP, &servaddr.sin_addr) <= 0)
    {
        perror("inet_pton failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    socklen_t addrlen = sizeof(servaddr);

    unsigned char clientID = 1;

    // Case 1: subscriber exists & paid -> should get ACC_OK
    // 4085546805 04 1
    send_request(sockfd, &servaddr, addrlen,
                 clientID, 1, TECH_4G, "4085546805");

    // Case 2: subscriber exists but NOT paid -> NOT_PAID
    // 4086668821 03 0
    send_request(sockfd, &servaddr, addrlen,
                 clientID, 2, TECH_3G, "4086668821");

    // Case 3: subscriber does NOT exist -> NOT_EXIST
    send_request(sockfd, &servaddr, addrlen,
                 clientID, 3, TECH_5G, "9999999999");

    close(sockfd);
    return 0;
}