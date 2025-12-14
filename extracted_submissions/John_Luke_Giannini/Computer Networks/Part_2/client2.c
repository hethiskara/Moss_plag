/*
client2.c - COEN 233 Programming Assignment 2 (Client)

- Sends Access Permission (ACC_PER) requests to the server.
- Each request includes:
    Client ID, Segment No, Technology, Subscriber Number.
- Server responds with one of:
    NOT_PAID   (0xFFF9)
    NOT_EXIST  (0xFFFA)
    ACCESS_OK  (0xFFFB)
- Client uses a 3-second timer (select()) and up to 3 retries.
- If no response after 3 retries, prints "Server does not respond".

Usage:
    ./client2 <server_ip> <port>
Example:
    ./client2 127.0.0.1 12346
*/

#include <stdio.h> // printf, fprintf, perror
#include <stdlib.h> // exit, atoi
#include <string.h>  // memset, strncpy, strlen
#include <unistd.h> // close
#include <arpa/inet.h>  // inet_pton, htons
#include <sys/socket.h>  // socket, sendto, recvfrom
#include <sys/select.h> // select
#include <sys/types.h>  // basic system types

#include "protocol2.h"   // Packet and constants

#define CLIENT2_ID   0x01  // Client ID for this program
#define MAX_RETRIES  3  // Maximum number of retransmission attempts
#define TIMEOUT_SEC  3  // Timeout in seconds for waiting for server response



/* 
wait_for_response()
 
- Uses select() to wait up to TIMEOUT_SEC seconds for data to arrive
   on the given socket.
- Returns:
    1 → data available to read
    0 → timeout (no data)
    -1 → error
*/
static int wait_for_response(int sockfd) {
    fd_set readfds;          // set of file descriptors to watch for reading
    struct timeval tv;       // timeout structure

    FD_ZERO(&readfds);       // initialize set to empty
    FD_SET(sockfd, &readfds);// add our socket to the set

    tv.tv_sec  = TIMEOUT_SEC;
    tv.tv_usec = 0;

    // select() waits until data is available, error, or timeout occurs
    int ret = select(sockfd + 1, &readfds, NULL, NULL, &tv);
    if (ret < 0) {
        return -1;  // error
    } else if (ret == 0) {
        return 0;   // timeout
    } else {
        return 1;   // data ready
    }
}

/* 
 build_access_request()
 
- Fills a Packet struct with an Access Permission request (ACC_PER).
- Assumes subscriber_no is a null-terminated string.
- Sets:
      start_id, client_id, packet_type, segment_no, length,
      technology, subscriber_no, end_id
 */
static void build_access_request(Packet *pkt,
                                 uint8_t segment_no,
                                 uint8_t technology,
                                 const char *subscriber_no) {
    // Clear the entire Packet struct
    memset(pkt, 0, sizeof(*pkt));

    // Set start-of-packet ID (network byte order)
    pkt->start_id = htons(START_OF_PACKET_ID);

    // Set client ID for this client program
    pkt->client_id = CLIENT2_ID;

    // Set packet type to ACC_PER (Access Permission Request)
    pkt->packet_type = htons(PACKET_TYPE_ACC_PER);

    // Set segment number (for this assignment, each test has a different segment)
    pkt->segment_no = segment_no;

    // Copy technology and subscriber number into payload fields
    pkt->technology = technology;

    // Copy subscriber number string into struct, limiting length
    // Use a fixed bound (MAX_SUBSCRIBER_LEN - 1) so the compiler
    // knows we will not overflow the destination.
    strncpy(pkt->subscriber_no, subscriber_no, MAX_SUBSCRIBER_LEN - 1);
    // Ensure null termination
    pkt->subscriber_no[MAX_SUBSCRIBER_LEN - 1] = '\0';

    // Now compute the actual length of what we stored
    size_t sub_len = strlen(pkt->subscriber_no);

    // Set payload length = 1 byte for technology + subscriber_no length
    pkt->length = (uint8_t)(1 + sub_len);


    // Set end-of-packet ID (network byte order)
    pkt->end_id = htons(END_OF_PACKET_ID);
}

/* 
 * send_request_with_retry   */
static int send_request_with_retry(int sockfd,
                                   struct sockaddr_in *server,
                                   Packet *pkt) {
    socklen_t slen = sizeof(*server); // length of server address
    int attempt = 0;                  // current retry attempt

    while (attempt < MAX_RETRIES) {
        // Send the full Packet struct to server
        ssize_t sent = sendto(sockfd,
                              pkt,             // pointer to Packet
                              sizeof(*pkt),    // size of Packet
                              0,               // flags (0 = no special behavior)
                              (struct sockaddr *)server,
                              slen);
        if (sent < 0) {
            perror("sendto failed");
            return 0;
        }

        printf("Sent request (segment=%d, attempt=%d) for subscriber %s (tech=%u)\n",
               pkt->segment_no, attempt + 1,
               pkt->subscriber_no, (unsigned)pkt->technology);

        // Wait for response from server using select()
        int wait_res = wait_for_response(sockfd);
        if (wait_res < 0) {
            // select() error occurred
            perror("select failed");
            return 0;
        } else if (wait_res == 0) {
            // Timeout: no response within TIMEOUT_SEC seconds
            printf("Timeout waiting for response (segment=%d), retrying...\n",
                   pkt->segment_no);
            attempt++;
            continue;  // go back and retransmit the packet
        }

        // If we reach here, data is available to read
        Packet resp;
        memset(&resp, 0, sizeof(resp));

        // Receive response from server (should fit in a Packet struct)
        ssize_t r = recvfrom(sockfd,
                             &resp,
                             sizeof(resp),
                             0,
                             NULL,
                             NULL);
        if (r < 0) {
            perror("recvfrom failed");
            return 0;
        }

        // Convert network byte order fields to host order
        uint16_t start_id = ntohs(resp.start_id);
        uint16_t type     = ntohs(resp.packet_type);
        uint16_t end_id   = ntohs(resp.end_id);

        // Basic validation of framing
        if (start_id != START_OF_PACKET_ID || end_id != END_OF_PACKET_ID) {
            printf("Received malformed response (bad start/end ID), ignoring.\n");
            attempt++;
            continue;
        }

        // Check that segment number matches the request
        if (resp.segment_no != pkt->segment_no) {
            printf("Received response with wrong segment_no (got=%d, expected=%d), ignoring.\n",
                   resp.segment_no, pkt->segment_no);
            attempt++;
            continue;
        }

        // Interpret response type
        const char *msg;
        switch (type) {
            case PACKET_TYPE_NOT_PAID:
                msg = "NOT_PAID (subscriber has not paid)";
                break;
            case PACKET_TYPE_NOT_EXIST:
                msg = "NOT_EXIST (subscriber not found or tech mismatch)";
                break;
            case PACKET_TYPE_ACCESS_OK:
                msg = "ACCESS_OK (subscriber allowed to access network)";
                break;
            default:
                msg = "UNKNOWN RESPONSE TYPE";
                break;
        }

        printf("Received response for segment %d: type=0x%X -> %s\n",
               resp.segment_no, type, msg);
        return 1;  // successful exchange
    }

    // After MAX_RETRIES attempts, still no valid response
    printf("Server does not respond\n");
    return 0;
}

// main()
int main(int argc, char *argv[]) {
    // We expect exactly 3 arguments: program name, server IP, server port
    if (argc != 3) {
        fprintf(stderr,
                "Usage: %s <server_ip> <port>\n"
                "Example: %s 127.0.0.1 12346\n",
                argv[0], argv[0]);
        exit(EXIT_FAILURE);
    }

    // Create UDP socket for the client
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    // Configure server address (IP + port)
    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;              // IPv4
    server.sin_port   = htons(atoi(argv[2])); // server port, in network byte order

    // Convert server IP string (e.g., "127.0.0.1") to binary form
    if (inet_pton(AF_INET, argv[1], &server.sin_addr) <= 0) {
        perror("inet_pton failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Client2 started. Sending to %s:%s\n", argv[1], argv[2]);

    /* 
    Define some test cases to exercise all server behaviors:
     
    1) Existing subscriber, correct tech, paid      -> ACCESS_OK
    2) Existing subscriber, correct tech, not paid  -> NOT_PAID
    3) Nonexistent subscriber                       -> NOT_EXIST
    4) Existing subscriber, wrong technology        -> NOT_EXIST
     */
    struct {
        const char *subscriber_no;
        uint8_t     technology;
        const char *description;
    } tests[] = {
        { "408-554-6805", TECH_4G, "Existing, 4G, paid (ACCESS_OK)" },
        { "408-666-8821", TECH_3G, "Existing, 3G, NOT paid (NOT_PAID)" },
        { "999-999-9999", TECH_4G, "Nonexistent subscriber (NOT_EXIST)" },
        { "408-680-8821", TECH_4G, "Existing subscriber, wrong tech (NOT_EXIST)" }
    };

    const int num_tests = (int)(sizeof(tests) / sizeof(tests[0]));

    Packet pkt;  // Packet we'll reuse for each test case

    // Loop over all test cases
    for (int i = 0; i < num_tests; ++i) {
        // Use (i+1) as the segment number for each test
        uint8_t seg = (uint8_t)(i + 1);

        printf("\n=== Test %d: %s ===\n", i + 1, tests[i].description);

        // Build Access Permission Request
        build_access_request(&pkt,
                             seg,
                             tests[i].technology,
                             tests[i].subscriber_no);

        // Send packet with retry logic and wait for response
        send_request_with_retry(sockfd, &server, &pkt);
    }

    printf("\nClient2 finished sending all access permission requests.\n");

    // Close socket before exiting
    close(sockfd);
    return 0;
}
