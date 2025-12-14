/* This is the server file that receives the calls from the client for PA2.
 * Author: Ruiwen Guan
 */
#include "packet.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define SERVER_PORT 8000
#define MAX_SUB 3

int subCount = 0;
struct Subscriber
{
    uint32_t subscriber_no;
    uint8_t tech;
    uint8_t paid;
};
struct Subscriber subscribers[MAX_SUB];

int load_database(const char *filename)
{
    FILE *fp = fopen(filename, "r");
    if (!fp)
    {
        perror("Cannot read the file.");
        return -1;
    }
    int i = 1;
    char tech_str[4];
    uint64_t sub_no;
    int paid;
    for (i; i <= MAX_SUB; i++)
    {
        subCount++;
        int read = fscanf(fp, "%lu %2s %d", &sub_no, tech_str, &paid);

        if (read != 3)
        {
            break;
        }
        subscribers[i].subscriber_no = sub_no;
        subscribers[i].paid = paid;
        if (strcmp(tech_str, "02") == 0)
            subscribers[i].tech = TECH_2G;
        else if (strcmp(tech_str, "03") == 0)
            subscribers[i].tech = TECH_3G;
        else if (strcmp(tech_str, "04") == 0)
            subscribers[i].tech = TECH_4G;
        else if (strcmp(tech_str, "05") == 0)
            subscribers[i].tech = TECH_5G;
        else
        {
            fprintf(stderr, "Invalid tech '%s' — skipping\n", tech_str);
            continue;
        }
    };
    fclose(fp);
    printf("Loaded subscribers from %s\n", filename);
    return 0;
}
// helper functions
uint64_t parse_subscriber(const char *s)
{
    return strtoull(s, NULL, 10);
}

int find_sub_index(uint64_t target)
{
    for (int i = 0; i < subCount; i++)
    {
        if (subscribers[i].subscriber_no == target)
            return i;
    }
    return -1;
}

Packet build_response(Packet request, unsigned short typeCode)
{
    Packet p;
    memset(&p, 0, sizeof(Packet));

    p.startID = START_ID;
    p.endID = END_ID;

    p.clientID = request.clientID;
    p.segNum = request.segNum;
    p.type = typeCode;

    p.tech = request.tech;
    strcpy(p.subNum, request.subNum);
    p.length = request.length;

    return p;
}

int main(int argc, char *argv[])
{
    const char *file = NULL;
    Packet accessData;

    if (argc != 3 || strcmp(argv[1], "-file") != 0)
    {
        printf("Usage: %s -file <database.txt>\n", argv[0]);
        exit(1);
    }

    if (load_database(argv[2]) < 0)
        exit(1);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        perror("socket failed");
        exit(1);
    }
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t addrLen = sizeof(clientAddr);

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    serverAddr.sin_port = htons(SERVER_PORT);
    if (bind(sockfd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0)
    {
        perror("bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
    printf("Access Permission server (UDP) listening on port %d...\n", SERVER_PORT);

    while (1)
    {
        Packet req;
        ssize_t numBytes = recvfrom(sockfd, &req, sizeof(req), 0,
                                    (struct sockaddr *)&clientAddr, &addrLen);
        if (numBytes < 0)
        {
            perror("receive from the client failed.");
            continue;
        }
        printf("\n[Received]: clientID=%d type=0x%X tech=%d sub=%s\n", req.clientID, req.type, req.tech, req.subNum);

        if (req.type != ACC_PER)
        {
            printf("Invalid packet type. Ignored.\n");
            continue;
        }
        AckPacket ackPacket;
        // prepare to send ACK
        ackPacket.startID = START_ID;
        ackPacket.clientID = req.clientID;
        ackPacket.type = ACK;
        ackPacket.segNum = req.segNum;
        ackPacket.endID = END_ID;
        ssize_t sent = sendto(
            sockfd,
            &ackPacket,
            sizeof(ackPacket),
            0,
            (struct sockaddr *)&clientAddr,
            addrLen);
        if (sent < 0)
        {
            perror("Failed to send ACK");
        }
        else
        {
            printf("Sent ACK for SegNum=%u\n", ackPacket.segNum);
        }

        uint64_t req_sub = parse_subscriber(req.subNum);
        int index = find_sub_index(req_sub);
        Packet response;
        if (index < 0)
        {
            // subscriber number not found
            printf(" -> Subscriber does NOT exist.\n");
            response = build_response(req, NOT_EXIST);
        }
        else if (subscribers[index].paid == 0)
        {
            // unpaid
            printf(" -> Subscriber found but NOT PAID.\n");
            response = build_response(req, NOT_PAID);
        }
        else
        {
            // success
            printf(" -> Subscriber permitted.\n");
            response = build_response(req, ACC_OK);
            unsigned char seg = req.segNum;
        }

        // Send response
        sendto(sockfd, &response, sizeof(response), 0,
               (struct sockaddr *)&clientAddr, addrLen);
        printf("[Sent response] type=0x%X\n", response.type);
    }
    close(sockfd);
    return 0;
}