// Ragha Yalamarty
// SCU ID: 07700012596

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "packet.h"

#define SERVER_PORT 12345
#define BUFFER_SIZE sizeof(DataPkt)

// ======================================================================
// Function: Packet_Processing
// Purpose: Validate an incoming DataPkt and respond with ACK or REJECT
// ======================================================================
void Packet_Processing(DataPkt *pkt,
                       struct sockaddr_in *clientAddr,
                       socklen_t addr_len,
                       int serverSock,
                       int *expected_segment)
{
    // Validate the start-of-packet identifier
    if (pkt->starting_id != STARTING_OF_PKT_ID)
    {
        printf("Corrupted packet received — invalid start ID (0x%X). Ignoring...\n\n",
               pkt->starting_id);
        return;
    }

    printf("Received packet from Client %d, Segment %d: \"%.*s\"\n",
           pkt->id_of_client,
           pkt->no_of_segment,
           pkt->length_of_payload,
           pkt->payload);

    RejectPkt rejPkt;
    int shouldReject = 0;
    const char *reasonMsg = "";

    // ------------------------------------------------------------------
    // Duplicate packet check
    // ------------------------------------------------------------------
    if (pkt->no_of_segment < *expected_segment)
    {
        printf("Error: Duplicate segment detected (got %d, expected %d)\n",
               pkt->no_of_segment, *expected_segment);

        Make_RejectPkt(pkt->id_of_client, &rejPkt,
                       REJECTING_DUPLICATE, pkt->no_of_segment);

        shouldReject = 1;
        reasonMsg = "DUPLICATE";
    }
    // ------------------------------------------------------------------
    // Out-of-sequence check
    // ------------------------------------------------------------------
    else if (pkt->no_of_segment > *expected_segment)
    {
        printf("Error: Segment out of order (got %d, expected %d)\n",
               pkt->no_of_segment, *expected_segment);

        Make_RejectPkt(pkt->id_of_client, &rejPkt,
                       REJECTING_OUT_OF_SEQUENCE, pkt->no_of_segment);

        shouldReject = 1;
        reasonMsg = "OUT_OF_SEQUENCE";
    }
    // ------------------------------------------------------------------
    // Check payload length validity
    // ------------------------------------------------------------------
    else if (pkt->length_of_payload != strlen(pkt->payload))
    {
        printf("Error: Payload length mismatch for segment %d "
               "(claimed=%d, actual=%zu)\n",
               pkt->no_of_segment,
               pkt->length_of_payload,
               strlen(pkt->payload));

        Make_RejectPkt(pkt->id_of_client, &rejPkt,
                       REJECTING_LENGTH_MISMATCHED, pkt->no_of_segment);

        shouldReject = 1;
        reasonMsg = "LENGTH_MISMATCH";
    }
    // ------------------------------------------------------------------
    // Ending ID validation
    // ------------------------------------------------------------------
    else if (pkt->ending_id != ENDING_OF_PKT_ID)
    {
        printf("Error: Incorrect end ID for segment %d "
               "(received=0x%X, expected=0x%X)\n",
               pkt->no_of_segment,
               pkt->ending_id,
               ENDING_OF_PKT_ID);

        Make_RejectPkt(pkt->id_of_client, &rejPkt,
                       REJECTING_END_MISSING, pkt->no_of_segment);

        shouldReject = 1;
        reasonMsg = "END_ID_INVALID";
    }

    // ==================================================================
    // Send REJECT packet if needed
    // ==================================================================
    if (shouldReject)
    {
        unsigned char rejBuffer[sizeof(RejectPkt)];
        memcpy(rejBuffer, &rejPkt, sizeof(RejectPkt));

        ssize_t sent = sendto(serverSock, rejBuffer, sizeof(RejectPkt), 0,
                              (struct sockaddr *)clientAddr, addr_len);

        if (sent < 0)
        {
            perror("Failed to send REJECT");
            return;
        }

        printf("Sent REJECT for segment %d (Reason: %s, Code: 0x%X)\n\n",
               pkt->no_of_segment, reasonMsg, rejPkt.rejected_sub_code);
        return;
    }

    // ==================================================================
    // If valid → send ACK packet
    // ==================================================================
    printf("Segment %d is valid. Sending ACK...\n",
           pkt->no_of_segment);

    AckPkt ack;
    Make_AckPkt(pkt->id_of_client, &ack, pkt->no_of_segment);

    unsigned char ackBuf[sizeof(AckPkt)];
    memcpy(ackBuf, &ack, sizeof(AckPkt));

    ssize_t sent = sendto(serverSock, ackBuf, sizeof(AckPkt), 0,
                          (struct sockaddr *)clientAddr, addr_len);

    if (sent < 0)
    {
        perror("Failed to send ACK");
        return;
    }

    printf("ACK sent for segment %d\n\n", pkt->no_of_segment);

    (*expected_segment)++; // Only update on success
}

// ======================================================================
// Server Main Function
// ======================================================================
int main()
{
    int serverSock;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t clientLen = sizeof(clientAddr);
    DataPkt incomingPkt;
    int expected_segment = 0;

    // Create UDP socket
    serverSock = socket(AF_INET, SOCK_DGRAM, 0);
    if (serverSock < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Server address setup
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(SERVER_PORT);

    // Bind socket to address
    if (bind(serverSock, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0)
    {
        perror("Bind failed");
        close(serverSock);
        exit(EXIT_FAILURE);
    }

    printf("***** Server running on port %d *****\n", SERVER_PORT);
    printf("***** Waiting for packets from clients... *****\n\n");

    // Main server loop
    while (1)
    {
        ssize_t received = recvfrom(serverSock, &incomingPkt, sizeof(DataPkt), 0,
                                    (struct sockaddr *)&clientAddr, &clientLen);
        if (received < 0)
        {
            perror("Receive failed");
            continue;
        }

        printf("===== Packet Received (Size: %zd bytes) =====\n", received);

        Packet_Processing(&incomingPkt, &clientAddr, clientLen,
                          serverSock, &expected_segment);
    }

    close(serverSock);
    return 0;
}
