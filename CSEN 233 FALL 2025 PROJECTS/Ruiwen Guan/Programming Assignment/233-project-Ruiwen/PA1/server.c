/* This is the server file that receives the calls from the client.
 * Author: Ruiwen Guan
 */
#include "packet.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define SERVER_PORT 8080

int main()
{
    int socketfd;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t addr_size = sizeof(clientAddr);
    DataPacket recvPacket;
    AckPacket ackPacket;
    RejectPacket rejPacket;

    unsigned char expectedSegNum = 1; // server expects segment 1 first
    int receivedSeg[256] = {0};
    // creating a UDP socket
    socketfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (socketfd < 0)
    {
        perror("the socket failed");
        exit(EXIT_FAILURE);
    }
    // prepare the server address
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(SERVER_PORT);

    if (bind(socketfd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0)
    {
        perror("bind failed");
        close(socketfd);
        exit(EXIT_FAILURE);
    }
    printf("UDP server listening on port %d...\n", SERVER_PORT);
    // int i = 0;
    while (1)
    {
        // i++;
        addr_size = sizeof(clientAddr);
        memset(&recvPacket, 0, sizeof(recvPacket));
        // get information of the receving packet
        ssize_t numBytes = recvfrom(
            socketfd,
            &recvPacket,
            sizeof(recvPacket),
            0,
            (struct sockaddr *)&clientAddr,
            &addr_size);
        if (numBytes < 0)
        {
            perror("receive from the client failed. ");
            continue;
        }
        printf("\n checking: information of the received packet\n");
        printf("startID: 0x%04X, clientID: %u, type: 0x%04X, segNum: %u, length: %u, endID: 0x%04X\n", recvPacket.startID, recvPacket.clientID, recvPacket.type, recvPacket.segNum, recvPacket.length, recvPacket.endID);

        // Decide whether we need to send REJECT or ACK
        int needReject = 0;
        unsigned short rejectCode = 0;

        if (recvPacket.endID != END_ID)
        {
            needReject = 1;
            rejectCode = REJECT_END_MISSING;
            printf("Error: End of packet missing.\n");
        }
        else
        {
            size_t payLength = strnlen(recvPacket.payload, 255);
            if ((unsigned char)payLength != recvPacket.length)
            {
                needReject = 1;
                rejectCode = REJECT_LEN_MISMATCH;
                printf("Error: The length does not match. \n");
            }
            else
            {
                unsigned char seg = recvPacket.segNum;
                if (seg != expectedSegNum && receivedSeg[seg])
                {
                    needReject = 1;
                    rejectCode = REJECT_DUPLICATE;
                    printf("Error: the packet is duplicated.\n");
                }
                else if (seg != expectedSegNum)
                {
                    needReject = 1;
                    rejectCode = REJECT_OUT_OF_SEQ;
                    printf("Error: The sequence of the packet is wrong. Expected: %d \n", expectedSegNum);
                }
            }
        }
        // if we have needReject =1:
        if (needReject)
        {
            rejPacket.startID = START_ID;
            rejPacket.clientID = recvPacket.clientID;
            rejPacket.type = REJECT;
            rejPacket.subcode = rejectCode;
            rejPacket.segNum = recvPacket.segNum;
            rejPacket.endID = END_ID;
            // note: if not in sequence, the expected seg number will not increase.
            ssize_t sent = sendto(
                socketfd,
                &rejPacket,
                sizeof(rejPacket),
                0,
                (struct sockaddr *)&clientAddr,
                addr_size);
            if (sent < 0)
            {
                perror("send to reject failed");
            }
            else
            {
                printf("sent Reject (0x%04X) for SegNum=%u\n", rejectCode, rejPacket.segNum);
            }
        }

        else
        { // This is a valid packet! :)
            unsigned char seg = recvPacket.segNum;
            expectedSegNum++;
            receivedSeg[seg] = 1;

            // prepare to send ACK
            ackPacket.startID = START_ID;
            ackPacket.clientID = recvPacket.clientID;
            ackPacket.type = ACK;
            ackPacket.segNum = seg;
            ackPacket.endID = END_ID;
            ssize_t sent = sendto(
                socketfd,
                &ackPacket,
                sizeof(ackPacket),
                0,
                (struct sockaddr *)&clientAddr,
                addr_size);
            if (sent < 0)
            {
                perror("Failed to send ACK");
            }
            else
            {
                printf("Sent ACK for SegNum=%u\n", ackPacket.segNum);
            }
        }
    }
    close(socketfd);
    return 0;
}