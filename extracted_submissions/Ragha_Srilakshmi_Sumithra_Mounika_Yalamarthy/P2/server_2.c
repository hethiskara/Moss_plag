#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "packets_2.h"

#define SRV_PORT 12345
#define DB_FILE "Verification_Database.txt"

// ======================================================================
//                       IN-MEMORY DATABASE STRUCTURE
// ======================================================================
typedef struct
{
    uint32_t subNo;  // Subscriber number
    uint8_t techTyp; // Technology type
    int isPaid;      // Payment status (1 = paid, 0 = unpaid)
} DbRecord;

DbRecord dbRecords[100];
int recordCount = 0;

// ======================================================================
//                   LOAD DATABASE FROM TEXT FILE
// ======================================================================
void loadDbInfo()
{
    FILE *fp = fopen(DB_FILE, "r");
    if (!fp)
    {
        printf("Error: Failed to open database file: %s\n", DB_FILE);
        exit(1);
    }

    printf("Loading subscriber verification records...\n");

    while (fscanf(fp, "%u %hhu %d",
                  &dbRecords[recordCount].subNo,
                  &dbRecords[recordCount].techTyp,
                  &dbRecords[recordCount].isPaid) == 3)
    {
        printf("Record %d → Subscriber: %u   Tech: 0x%02X   Status: %s\n",
               recordCount + 1,
               dbRecords[recordCount].subNo,
               dbRecords[recordCount].techTyp,
               dbRecords[recordCount].isPaid ? "Paid" : "Unpaid");

        recordCount++;
    }

    fclose(fp);

    printf("Database successfully loaded. Total entries: %d\n\n", recordCount);
}

// ======================================================================
//                  LOOK UP SUBSCRIBER RECORD IN DATABASE
// ======================================================================
// Returns:
//    1  → Found, paid
//    0  → Found, unpaid
//   -1  → Subscriber does not exist
//   -2  → Subscriber exists but tech mismatch
int searchSubRecord(uint32_t subNo, uint8_t techTyp)
{
    for (int i = 0; i < recordCount; i++)
    {
        if (dbRecords[i].subNo == subNo)
        {
            if (dbRecords[i].techTyp == techTyp)
                return dbRecords[i].isPaid ? 1 : 0; // Paid or unpaid
            else
                return -2; // Technology mismatch
        }
    }
    return -1; // Subscriber not found
}

// ======================================================================
//                     SEND RESPONSE BACK TO CLIENT
// ======================================================================
void transmitResp(int sockFd,
                  struct sockaddr_in *clientAddr,
                  socklen_t clientLen,
                  uint8_t cliId,
                  uint8_t techTyp,
                  uint32_t subNo,
                  int queryResult)
{
    if (queryResult == 1)
    {
        // Access allowed
        AccessOkRespPkt resp;
        mkAccOkPkt(&resp, cliId, techTyp, subNo);

        sendto(sockFd, &resp, sizeof(resp), 0,
               (struct sockaddr *)clientAddr, clientLen);

        printf("Reply sent → ACCESS_GRANTED for subscriber %u\n", subNo);
    }
    else if (queryResult == 0)
    {
        // Payment pending
        NotPaidRespPkt resp;
        mkNotPaidPkt(&resp, cliId, techTyp, subNo);

        sendto(sockFd, &resp, sizeof(resp), 0,
               (struct sockaddr *)clientAddr, clientLen);

        printf("Reply sent → NOT_PAID for subscriber %u\n", subNo);
    }
    else
    {
        // Subscriber not found or technology invalid
        NotExistRespPkt resp;
        mkNotExistPkt(&resp, cliId, techTyp, subNo);

        sendto(sockFd, &resp, sizeof(resp), 0,
               (struct sockaddr *)clientAddr, clientLen);

        printf("Reply sent → DOES_NOT_EXIST for subscriber %u (Reason: %s)\n",
               subNo,
               queryResult == -1 ? "Subscriber not found" : "Technology mismatch");
    }
}

// ======================================================================
//                     PROCESS AN INCOMING REQUEST
// ======================================================================
void handleRequest(AccessReqPkt *reqPkt,
                   struct sockaddr_in *clientAddr,
                   socklen_t clientLen,
                   int sockFd)
{
    printf("\n=== Incoming Request ===\n");
    printf("Subscriber: %u | Technology: 0x%02X\n",
           reqPkt->subNo, reqPkt->techTyp);

    // Quick packet validation
    if (reqPkt->startHdr != startPktId)
    {
        printf("Error: Invalid start header\n");
        return;
    }

    if (reqPkt->endHdr != endPktId)
    {
        printf("Error: Invalid end header\n");
        return;
    }

    // Look up subscriber information
    int lookupResult = searchSubRecord(reqPkt->subNo, reqPkt->techTyp);

    // Respond appropriately
    transmitResp(sockFd, clientAddr, clientLen,
                 reqPkt->cliId, reqPkt->techTyp, reqPkt->subNo,
                 lookupResult);
}

// ======================================================================
//                         MAIN SERVER ROUTINE
// ======================================================================
int main()
{
    int serverSock;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t clientLen = sizeof(clientAddr);
    AccessReqPkt reqPkt;

    printf("========== ACCESS VERIFICATION SERVER ==========\n");
    printf("Listening on Port: %d\n\n", SRV_PORT);

    // Create UDP socket
    serverSock = socket(AF_INET, SOCK_DGRAM, 0);
    if (serverSock < 0)
    {
        perror("Socket creation failed");
        exit(1);
    }

    // Server address setup
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(SRV_PORT);

    // Bind socket
    if (bind(serverSock, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0)
    {
        perror("Bind failed");
        close(serverSock);
        exit(1);
    }

    // Load subscriber database
    loadDbInfo();

    printf("Server is active and waiting for incoming requests...\n");

    // Main receive loop
    while (1)
    {
        ssize_t bytesReceived = recvfrom(serverSock,
                                         &reqPkt,
                                         sizeof(reqPkt),
                                         0,
                                         (struct sockaddr *)&clientAddr,
                                         &clientLen);

        if (bytesReceived == sizeof(AccessReqPkt))
        {
            handleRequest(&reqPkt, &clientAddr, clientLen, serverSock);
        }
        else
        {
            printf("Warning: Unexpected packet size received (%zd bytes)\n",
                   bytesReceived);
        }
    }

    close(serverSock);
    return 0;
}
