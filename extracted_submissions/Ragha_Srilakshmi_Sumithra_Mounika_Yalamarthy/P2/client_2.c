// Ragha Yalamarty
// SCU id: 07700012596

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <errno.h>
#include "packets_2.h"

// ======================================================================
//                       CLIENT CONFIGURATION CONSTANTS
// ======================================================================
#define SRV_PORT 12345
#define SRV_IP "127.0.0.1"
#define CLI_ID 1
#define MAX_RETRIES 3
#define ACK_TIMEOUT 3
#define MAX_PKT_SIZE sizeof(AccessOkRespPkt)

// ======================================================================
// Apply a timeout for receiving packets on the socket
// ======================================================================
int setSockTimeout(int sockFd, int timeoutVal)
{
    struct timeval timeout;
    timeout.tv_sec = timeoutVal;
    timeout.tv_usec = 0;

    if (setsockopt(sockFd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0)
    {
        perror("Timeout configuration failed");
        return -1;
    }
    return 0;
}

// ======================================================================
// Possible server response categories
// ======================================================================
typedef enum
{
    respAccessOk,
    respNotPaid,
    respNotExist,
    respUnknown
} RespType;

// ======================================================================
// Interpret and classify the response packet
// ======================================================================
RespType parseRespPkt(unsigned char *dataBuf, size_t dataLen)
{
    if (dataLen != 14)
    {
        return respUnknown;
    }

    // Extract 16-bit response type at byte offset 2
    uint16_t respCode = *(uint16_t *)(dataBuf + 2);

    printf("Raw server response value: 0x%04X\n", respCode);

    // Valid representations of ACCESS_OK
    if (respCode == 0xFFFB || respCode == 0xFBFF ||
        respCode == 0xFB01 || respCode == 0x01FB)
    {
        printf("ACCESS_OK detected\n");
        return respAccessOk;
    }

    // Valid encodings of NOT_PAID
    if (respCode == 0xFFF9 || respCode == 0xF9FF ||
        respCode == 0xF901 || respCode == 0x01F9)
    {
        printf("PAYMENT_REQUIRED detected\n");
        return respNotPaid;
    }

    // Valid encodings of NOT_EXIST
    if (respCode == 0xFFFA || respCode == 0xFAFF ||
        respCode == 0xFA01 || respCode == 0x01FA)
    {
        printf("SUBSCRIBER_NOT_FOUND detected\n");
        return respNotExist;
    }

    printf("Unrecognized server response: 0x%04X\n", respCode);
    return respUnknown;
}

// ======================================================================
// Attempt sending a request; retry if no response received
// ======================================================================
ssize_t sendReqWithRetry(int clientSock, struct sockaddr_in *serverAddr, socklen_t addrLen,
                         uint32_t subNo, uint8_t techTyp, unsigned char *respBuf)
{
    AccessReqPkt reqPkt;
    mkAccReqPkt(&reqPkt, CLI_ID, techTyp, subNo);

    printf("Generated Access Request Packet:\n");
    dispAccReqPkt(&reqPkt);

    // Enable timeout settings
    if (setSockTimeout(clientSock, ACK_TIMEOUT) < 0)
    {
        return -1;
    }

    int attempt = 0;

    while (attempt < MAX_RETRIES)
    {
        printf("\nAttempt %d/%d → Sending request...\n", attempt + 1, MAX_RETRIES);

        ssize_t sentBytes = sendto(clientSock, &reqPkt, sizeof(reqPkt), 0,
                                   (struct sockaddr *)serverAddr, addrLen);

        if (sentBytes < 0)
        {
            perror("Send failed");
            return -1;
        }

        if (sentBytes != sizeof(reqPkt))
        {
            printf("Warning: Only %zd of %zu bytes transmitted\n", sentBytes, sizeof(reqPkt));
        }
        else
        {
            printf("Request sent successfully (%zu bytes)\n", sizeof(reqPkt));
        }

        printf("Awaiting response (timeout: %d seconds)...\n", ACK_TIMEOUT);

        ssize_t rcvBytes = recvfrom(clientSock, respBuf, MAX_PKT_SIZE, 0, NULL, NULL);

        if (rcvBytes > 0)
        {
            printf("Response received (%zd bytes)\n", rcvBytes);
            return rcvBytes;
        }
        else if (rcvBytes < 0)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                printf("Timeout — no reply from server.\n");
                if (attempt < MAX_RETRIES - 1)
                {
                    printf("Retrying...\n");
                }
            }
            else
            {
                perror("Receive failed");
                return -1;
            }
        }

        attempt++;
    }

    printf("Server did not respond after %d attempts.\n", MAX_RETRIES);
    return -1;
}

// ======================================================================
// Interpret server's response and print descriptive result
// ======================================================================
void processResponse(unsigned char *dataBuf, size_t dataLen, uint32_t subNo)
{
    RespType r = parseRespPkt(dataBuf, dataLen);

    printf("\n********** SERVER RESPONSE SUMMARY **********\n");

    switch (r)
    {
    case respAccessOk:
    {
        AccessOkRespPkt *p = (AccessOkRespPkt *)dataBuf;
        printf("ACCESS GRANTED!\n");
        printf("Subscriber %u is successfully authenticated.\n", subNo);
        printf("Technology: 0x%02X, Client ID: %u\n", p->techTyp, p->cliId);
        break;
    }
    case respNotPaid:
    {
        NotPaidRespPkt *p = (NotPaidRespPkt *)dataBuf;
        printf("ACCESS DENIED — PAYMENT REQUIRED!\n");
        printf("Subscriber %u has pending dues.\n", subNo);
        printf("Technology: 0x%02X, Client ID: %u\n", p->techTyp, p->cliId);
        break;
    }
    case respNotExist:
    {
        NotExistRespPkt *p = (NotExistRespPkt *)dataBuf;
        printf("ACCESS DENIED — SUBSCRIBER NOT FOUND!\n");
        printf("Subscriber %u does not exist or technology mismatch occurred.\n", subNo);
        printf("Requested Technology: 0x%02X, Client ID: %u\n", p->techTyp, p->cliId);
        break;
    }
    default:
        printf("INVALID OR UNKNOWN RESPONSE FROM SERVER\n");
        printf("Subscriber: %u | Bytes Received: %zu\n", subNo, dataLen);
        break;
    }

    printf("*********************************************\n");
}

// ======================================================================
// Execute selected test case and send request accordingly
// ======================================================================
void runTestCase(int testNum)
{
    int clientSock;
    struct sockaddr_in serverAddr;
    socklen_t addrLen = sizeof(serverAddr);
    unsigned char respBuffer[MAX_PKT_SIZE];

    uint32_t subNo;
    uint8_t techTyp;
    const char *testDesc;

    printf("\n********** TEST CASE EXECUTION **********\n");

    // Assign subscriber number and technology based on test case
    switch (testNum)
    {
    case 1:
        subNo = 4086808821;
        techTyp = tech2G;
        testDesc = "Valid subscriber — Access should be granted";
        break;
    case 2:
        subNo = 4086668821;
        techTyp = tech3G;
        testDesc = "Valid subscriber — Payment is overdue";
        break;
    case 3:
        subNo = 1234567890;
        techTyp = tech4G;
        testDesc = "Invalid subscriber — Not found in database";
        break;
    case 4:
        subNo = 4086808821;
        techTyp = tech5G;
        testDesc = "Valid subscriber — Technology mismatch";
        break;
    default:
        printf("Invalid test case: %d\n", testNum);
        printf("Valid options: 1–4\n");
        return;
    }

    printf(" Test Case: %s\n", testDesc);
    printf(" Subscriber Number: %u\n", subNo);
    printf(" Technology: 0x%02X (%s)\n",
           techTyp,
           techTyp == tech2G   ? "2G"
           : techTyp == tech3G ? "3G"
           : techTyp == tech4G ? "4G"
           : techTyp == tech5G ? "5G"
                               : "Unknown");

    // Create UDP socket
    clientSock = socket(AF_INET, SOCK_DGRAM, 0);
    if (clientSock < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Configure server address values
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(SRV_PORT);

    if (inet_pton(AF_INET, SRV_IP, &serverAddr.sin_addr) <= 0)
    {
        perror("Invalid server IP");
        close(clientSock);
        exit(EXIT_FAILURE);
    }

    printf("Connecting to server %s:%d\n", SRV_IP, SRV_PORT);

    // Send request and process server reply
    ssize_t rcvBytes = sendReqWithRetry(clientSock, &serverAddr, addrLen,
                                        subNo, techTyp, respBuffer);

    if (rcvBytes > 0)
    {
        processResponse(respBuffer, rcvBytes, subNo);
        printf("Total received: %zu bytes\n", rcvBytes);
    }
    else
    {
        printf("Transaction failed — no valid server response.\n");
        printf("Verify server status and network connection.\n");
    }

    close(clientSock);
    printf("Connection closed.\n");
}

// ======================================================================
// Program Entry Point
// ======================================================================
int main()
{
    int choice;

    printf("COEN 233 — Programming Assignment (Summer 2025)\n");
    printf("Response Timeout: %d sec | Max Retries: %d\n\n", ACK_TIMEOUT, MAX_RETRIES);

    printf("Available Test Cases:\n");
    printf("1: Valid Subscriber — Access Granted (2G)\n");
    printf("2: Valid Subscriber — Payment Pending (3G)\n");
    printf("3: Invalid Subscriber — Not Found (4G)\n");
    printf("4: Valid Subscriber — Tech Mismatch (5G)\n");
    printf("Enter your choice (1–4): ");

    if (scanf("%d", &choice) != 1)
    {
        printf("Invalid input\n");
        return EXIT_FAILURE;
    }

    runTestCase(choice);
    return 0;
}
