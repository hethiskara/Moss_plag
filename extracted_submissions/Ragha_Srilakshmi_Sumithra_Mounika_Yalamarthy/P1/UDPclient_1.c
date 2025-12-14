// Ragha Yalamarty
// SCU ID: 07700012596

#include "packet.h"
#include <unistd.h>
#include <sys/time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <errno.h>

#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 12345
#define MAX_RETRIES 3
// Timeout interval (in seconds)
#define TIMEOUT_SEC 3

// =======================================================================
// Configure socket receive timeout
// =======================================================================
int ConfigureSocketTimeout(int sock_fd, int duration_sec)
{
    struct timeval timeout;
    timeout.tv_sec = TIMEOUT_SEC;
    timeout.tv_usec = 0;

    return setsockopt(sock_fd, SOL_SOCKET, SO_RCVTIMEO,
                      &timeout, sizeof(timeout));
}

// =======================================================================
// Send a data packet → wait for ACK → handle timeout + retries
// =======================================================================
int send_and_wait_for_ack(int client_sock,
                          struct sockaddr_in *server_addr,
                          socklen_t *addr_len,
                          unsigned char client_id,
                          unsigned char segment_no,
                          const char *msg)
{
    int attempts = 0;
    DataPkt pkt;
    Make_DataPkt(client_id, &pkt, segment_no, msg);

    if (ConfigureSocketTimeout(client_sock, TIMEOUT_SEC) < 0)
    {
        perror("Unable to apply socket timeout");
        return 0;
    }

    while (attempts < MAX_RETRIES)
    {
        unsigned char data_buf[sizeof(DataPkt)];
        memcpy(data_buf, &pkt, sizeof(DataPkt));

        // Send packet to server
        ssize_t sent_bytes = sendto(client_sock, data_buf, sizeof(DataPkt), 0,
                                    (struct sockaddr *)server_addr,
                                    sizeof(*server_addr));

        if (sent_bytes < 0)
        {
            perror("Failed to send");
            return 0;
        }

        printf("Sent Packet %d: \"%s\" (Attempt %d)\n",
               segment_no, msg, attempts + 1);
        DataPkt_Printing(&pkt);

        // Receive ACK or REJECT packet
        unsigned char recv_buf[sizeof(RejectPkt)];
        ssize_t recv_bytes = recvfrom(client_sock, recv_buf, sizeof(RejectPkt), 0,
                                      (struct sockaddr *)server_addr, addr_len);

        // If received something
        if (recv_bytes > 0)
        {
            // Check if ACK
            if (recv_bytes == sizeof(AckPkt))
            {
                AckPkt ack;
                memcpy(&ack, recv_buf, sizeof(AckPkt));

                if (ack.starting_id == STARTING_OF_PKT_ID &&
                    ack.type_of_packet == PACKET_TYPEIS_ACK &&
                    ack.ending_id == ENDING_OF_PKT_ID)
                {
                    printf("ACK received for segment %d\n\n",
                           ack.segment_no_of_received);
                    return 1;
                }
            }

            // Check if REJECT
            if (recv_bytes == sizeof(RejectPkt))
            {
                RejectPkt rej;
                memcpy(&rej, recv_buf, sizeof(RejectPkt));

                if (rej.starting_id == STARTING_OF_PKT_ID &&
                    rej.type_of_packet == PACKET_TYPEIS_REJECT &&
                    rej.ending_id == ENDING_OF_PKT_ID)
                {
                    printf("REJECT received for segment %d (Code: 0x%X)\n\n",
                           rej.segment_no_of_received, rej.rejected_sub_code);
                    return 0; // reject → do not retry further
                }
            }
        }
        else if (recv_bytes < 0)
        {
            // Timeout case
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                printf("Timeout waiting for ACK for segment %d → Retrying...\n",
                       segment_no);
            }
            else
            {
                perror("Receive failed");
            }
        }

        attempts++;
    }

    printf("***** Server did not respond *****\n\n");
    return 0;
}

// =======================================================================
// Used to intentionally send malformed packets for error testing
// =======================================================================
void SendErrorPacket(int client_sock,
                     struct sockaddr_in *server_addr,
                     socklen_t *addr_len,
                     DataPkt *pkt)
{
    unsigned char buffer[sizeof(DataPkt)];
    memcpy(buffer, pkt, sizeof(DataPkt));

    sendto(client_sock, buffer, sizeof(DataPkt), 0,
           (struct sockaddr *)server_addr, sizeof(*server_addr));

    printf("Error packet %d sent\n", pkt->no_of_segment);

    if (ConfigureSocketTimeout(client_sock, TIMEOUT_SEC) < 0)
    {
        perror("Timeout configuration failed");
        return;
    }

    unsigned char recv_buf[sizeof(RejectPkt)];
    ssize_t recv_bytes = recvfrom(client_sock, recv_buf, sizeof(RejectPkt), 0,
                                  (struct sockaddr *)server_addr, addr_len);

    if (recv_bytes == sizeof(RejectPkt))
    {
        RejectPkt rej;
        memcpy(&rej, recv_buf, sizeof(RejectPkt));

        if (rej.type_of_packet == PACKET_TYPEIS_REJECT)
        {
            printf("REJECT received for packet %d (Reason: 0x%X)\n\n",
                   rej.segment_no_of_received, rej.rejected_sub_code);
        }
    }
    else if (recv_bytes == sizeof(AckPkt))
    {
        AckPkt ack;
        memcpy(&ack, recv_buf, sizeof(AckPkt));

        if (ack.type_of_packet == PACKET_TYPEIS_ACK)
        {
            printf("ACK received for packet %d\n\n",
                   ack.segment_no_of_received);
        }
    }
    else
    {
        printf("No reply received\n\n");
    }
}

// =======================================================================
// Test Case 0: Normal transmission of sequential packets
// =======================================================================
void NormalPacketFlow_Test(int sock, struct sockaddr_in *addr, socklen_t *len)
{
    printf("\n**** Test Case 0: Normal Transmission ****\n");

    for (int i = 0; i < 5; i++)
    {
        char msg[30];
        snprintf(msg, sizeof(msg), "Message %d", i);

        if (!send_and_wait_for_ack(sock, addr, len, 1, i, msg))
        {
            printf("Failed to send segment %d\n", i);
        }

        sleep(1);
    }
}

// =======================================================================
// Test Case 1: Sending packets out of order
// =======================================================================
void OutOfSequence_Test(int sock, struct sockaddr_in *addr, socklen_t *len)
{
    printf("**** Test Case 1: Out-of-Order Segments ****\n");

    send_and_wait_for_ack(sock, addr, len, 1, 0, "Message 0");
    sleep(1);

    send_and_wait_for_ack(sock, addr, len, 1, 1, "Message 1");
    sleep(1);

    send_and_wait_for_ack(sock, addr, len, 1, 3, "Message 3");
    sleep(1);

    send_and_wait_for_ack(sock, addr, len, 1, 2, "Message 2");
}

// =======================================================================
// Test Case 2: Packet with incorrect payload length
// =======================================================================
void IncorrectPacketLength_Test(int sock,
                                struct sockaddr_in *addr,
                                socklen_t *len)
{
    printf("**** Test Case 2: Invalid Payload Length ****\n");

    char msg[30] = "Message 0";

    DataPkt pkt;
    Make_DataPkt(1, &pkt, 0, msg);

    pkt.length_of_payload = strlen(pkt.payload) + 5; // introduce error

    printf("Sending with mismatched payload length (real=%zu, fake=%d)\n",
           strlen(pkt.payload), pkt.length_of_payload);

    SendErrorPacket(sock, addr, len, &pkt);
}

// =======================================================================
// Test Case 3: Invalid end-of-packet ID
// =======================================================================
void InvalidEndID_Test(int sock, struct sockaddr_in *addr, socklen_t *len)
{
    printf("**** Test Case 3: Wrong End ID ****\n");

    char msg[30] = "Message 0";

    DataPkt pkt;
    Make_DataPkt(1, &pkt, 0, msg);

    pkt.ending_id = 0xFF00; // force incorrect end ID

    printf("Sending with invalid end ID (0x%04X, expected 0x%04X)\n",
           pkt.ending_id, ENDING_OF_PKT_ID);

    SendErrorPacket(sock, addr, len, &pkt);
}

// =======================================================================
// Test Case 4: Re-sending same packets to create duplicates
// =======================================================================
void DuplicatePackets_Test(int sock,
                           struct sockaddr_in *addr,
                           socklen_t *len)
{
    printf("**** Test Case 4: Duplicate Packets ****\n");

    for (int i = 0; i < 3; i++)
    {
        char msg[30];
        snprintf(msg, sizeof(msg), "Message %d", i);

        if (send_and_wait_for_ack(sock, addr, len, 1, i, msg))
        {
            sleep(1);

            printf("Re-sending duplicate segment %d\n", i);

            DataPkt dup;
            Make_DataPkt(1, &dup, i, msg);

            SendErrorPacket(sock, addr, len, &dup);
        }

        sleep(1);
    }
}

// =======================================================================
// Main → allow the user to choose test scenario
// =======================================================================
int main()
{
    int client_sock;
    struct sockaddr_in server_addr;
    socklen_t addr_len = sizeof(server_addr);

    // Create UDP socket
    client_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (client_sock < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Configure server info
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    int test_no;
    printf("Choose a Test Case:\n");
    printf("0. Normal Packet Flow\n");
    printf("1. Out-of-Sequence Packets\n");
    printf("2. Incorrect Payload Length\n");
    printf("3. Invalid End ID\n");
    printf("4. Duplicate Packets\n");
    printf("Enter selection: ");
    scanf("%d", &test_no);

    switch (test_no)
    {
    case 0:
        NormalPacketFlow_Test(client_sock, &server_addr, &addr_len);
        break;
    case 1:
        OutOfSequence_Test(client_sock, &server_addr, &addr_len);
        break;
    case 2:
        IncorrectPacketLength_Test(client_sock, &server_addr, &addr_len);
        break;
    case 3:
        InvalidEndID_Test(client_sock, &server_addr, &addr_len);
        break;
    case 4:
        DuplicatePackets_Test(client_sock, &server_addr, &addr_len);
        break;
    default:
        printf("Invalid test case selected.\n");
        break;
    }

    close(client_sock);
    return 0;
}
