/*
server2.c - COEN 233 Programming Assignment 2 (Server)

- UDP server
- Receives Access Permission (ACC_PER) request packets from client
- Opens "Verification_Database.txt" and loads subscriber records
- For each ACC_PER request:
    - If subscriber does not exist OR technology mismatches → NOT_EXIST (0xFFFA)
    - If subscriber exists but has not paid               → NOT_PAID (0xFFF9)
    - If subscriber exists, tech matches, and paid        → ACCESS_OK (0xFFFB)
- Sends the response as a Packet back to the client
- Uses same packet layout for all message types

 Usage:
      ./server2 <port>
 Example:
      ./server2 12346
*/

#include <stdio.h>    // printf, fprintf, perror, fgets, sscanf
#include <stdlib.h>     // exit, atoi
#include <string.h>   // memset, strncpy, strcmp, strlen
#include <unistd.h>     // close
#include <sys/types.h>  // socket, bind, recvfrom, sendto (type defs)
#include <sys/socket.h>  // socket, bind, recvfrom, sendto
#include <netinet/in.h>  // sockaddr_in, INADDR_ANY, htons
#include <arpa/inet.h> // htonl, inet_ntop (if needed)

#include "protocol2.h" // Packet struct and protocol constants

/* 
 A simple in-memory representation of one database row:
    Subscriber Number (string)
    Technology       (byte)
    Paid flag        (int: 1=paid, 0=not paid)
 */
typedef struct {
    char    subscriber_no[MAX_SUBSCRIBER_LEN];  // e.g., "408-554-6805"
    uint8_t technology;                         // numeric tech code (02/03/04/05)
    int     paid;                               // 1 = paid, 0 = not paid
} DbEntry;

#define MAX_DB_ENTRIES 64  // maximum number of rows we expect in the DB

/* 
  load_database()
  
  - Reads Verification_Database.txt
  - Each line has: subscriberNumber technology paid
    Example: 408-554-6805 04 1
  - Fills an array of DbEntry and returns the number of entries loaded.
  - Returns -1 on error.
 */
static int load_database(DbEntry *entries, int max_entries) {
    FILE *fp = fopen(VERIFICATION_DB_FILE, "r");
    if (!fp) {
        perror("Failed to open Verification_Database.txt");
        return -1;
    }

    char line[256];   // buffer for reading each line
    int count = 0;    // number of entries loaded so far

    while (fgets(line, sizeof(line), fp) && count < max_entries) {
        // Temporary storage variables for parsing
        char sub[64];       // subscriber number string from file
        char tech_str[8];   // technology string from file, e.g., "04"
        int paid;           // paid status from file (1 or 0)

        // Parse a line like: 408-554-6805 04 1
        if (sscanf(line, "%63s %7s %d", sub, tech_str, &paid) == 3) {
            // Copy subscriber number into entries[count].subscriber_no
            strncpy(entries[count].subscriber_no, sub, MAX_SUBSCRIBER_LEN - 1);
            // Ensure null-termination
            entries[count].subscriber_no[MAX_SUBSCRIBER_LEN - 1] = '\0';

            // Convert tech string (e.g., "04") to a numeric byte (4 decimal == 0x04)
            entries[count].technology = (uint8_t)strtoul(tech_str, NULL, 10);

            // Store paid flag (1 or 0)
            entries[count].paid = paid;

            // Increment count of loaded entries
            count++;
        }
        // If parsing fails, the line is ignored
    }

    fclose(fp);

    printf("Loaded %d entries from %s\n", count, VERIFICATION_DB_FILE);
    return count;
}

/* 
 * find_subscriber() */
static int find_subscriber(const DbEntry *entries, int count,
                           const char *subscriber_no) {
    for (int i = 0; i < count; ++i) {
        if (strcmp(entries[i].subscriber_no, subscriber_no) == 0) {
            return i;  // found at index i
        }
    }
    return -1;         // not found
}

/* 
  main()
 */
int main(int argc, char *argv[]) {
    int sockfd;                    // socket file descriptor
    int portno;                    // port number from command line
    socklen_t fromlen;             // length of client address struct
    struct sockaddr_in server_addr; // server address struct
    struct sockaddr_in from_addr;   // client address struct
    Packet recv_pkt;              // buffer for receiving packets
    DbEntry db[MAX_DB_ENTRIES];   // in-memory DB
    int db_count;                 // number of entries loaded from DB

    // Check for correct number of command-line arguments
    if (argc != 2) {
        fprintf(stderr,
                "Usage: %s <port>\n"
                "Example: %s 12346\n",
                argv[0], argv[0]);
        exit(EXIT_FAILURE);
    }

    // Convert port argument to integer
    portno = atoi(argv[1]);

    // Load the verification database from file
    db_count = load_database(db, MAX_DB_ENTRIES);
    if (db_count < 0) {
        fprintf(stderr, "Error loading verification database. Exiting.\n");
        exit(EXIT_FAILURE);
    }

    // Create a UDP socket (IPv4, datagram)
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Error opening socket");
        exit(EXIT_FAILURE);
    }

    // Clear the server_addr structure
    memset(&server_addr, 0, sizeof(server_addr));
    // IPv4
    server_addr.sin_family = AF_INET;
    // Listen on all network interfaces
    server_addr.sin_addr.s_addr = INADDR_ANY;
    // Set server port (in network byte order)
    server_addr.sin_port = htons(portno);

    // Bind the socket to the specified port and all interfaces
    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Error on binding");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Server2 running on port %d\n", portno);

    // Set initial fromlen to size of from_addr structure
    fromlen = sizeof(from_addr);

    // Main server loop: receive requests and respond
    while (1) {
        // Clear the receive packet buffer
        memset(&recv_pkt, 0, sizeof(recv_pkt));

        // Receive a packet from a client
        ssize_t n = recvfrom(sockfd,
                             &recv_pkt,        // buffer to store packet
                             sizeof(recv_pkt),  // max size we can receive
                             0,         // flags (0 = no special options)
                             (struct sockaddr *)&from_addr,
                             &fromlen);
        if (n < 0) {
            perror("recvfrom failed");
            continue;  // try again on next loop iteration
        }

        // Extract and convert fields from network byte order to host order
        uint16_t start_id    = ntohs(recv_pkt.start_id);
        uint16_t packet_type = ntohs(recv_pkt.packet_type);
        uint16_t end_id      = ntohs(recv_pkt.end_id);
        uint8_t  client_id   = recv_pkt.client_id;
        uint8_t  segment_no  = recv_pkt.segment_no;
        uint8_t  length      = recv_pkt.length;
        uint8_t  technology  = recv_pkt.technology;

        // Copy subscriber number field into a local string buffer
        char subscriber_no[MAX_SUBSCRIBER_LEN];
        strncpy(subscriber_no, recv_pkt.subscriber_no, MAX_SUBSCRIBER_LEN - 1);
        subscriber_no[MAX_SUBSCRIBER_LEN - 1] = '\0'; // ensure null termination

        // Print basic info about the received packet
        printf("\nReceived packet: segment=%d, bytes=%ld, type=0x%X\n",
               segment_no, (long)n, packet_type);
        printf("  Client ID: %u, Subscriber: %s, Tech: %u, Length field: %u\n",
               (unsigned)client_id, subscriber_no,
               (unsigned)technology, (unsigned)length);

        // Validate packet framing: start_id and end_id must be 0xFFFF
        if (start_id != START_OF_PACKET_ID || end_id != END_OF_PACKET_ID) {
            printf("Invalid packet framing (start or end ID wrong), ignoring.\n");
            continue; // do not respond, just ignore this packet
        }

        // Only handle ACC_PER requests
        if (packet_type != PACKET_TYPE_ACC_PER) {
            printf("Unexpected packet type 0x%X (expected ACC_PER). Ignoring.\n",
                   packet_type);
            continue; // ignore
        }

        // Decide which response type to send based on the database
        uint16_t response_type;  // one of NOT_PAID, NOT_EXIST, or ACCESS_OK
        int idx = find_subscriber(db, db_count, subscriber_no);

        if (idx < 0) {
            // Subscriber number not found at all
            printf("Subscriber %s not found -> NOT_EXIST\n", subscriber_no);
            response_type = PACKET_TYPE_NOT_EXIST;
        } else {
            // Subscriber number found, check technology
            if (db[idx].technology != technology) {
                // Technology mismatch
                printf("Subscriber %s tech mismatch (db=%u, req=%u) -> NOT_EXIST\n",
                       subscriber_no,
                       (unsigned)db[idx].technology,
                       (unsigned)technology);
                response_type = PACKET_TYPE_NOT_EXIST;
            } else if (db[idx].paid == 0) {
                // Subscriber found but has not paid
                printf("Subscriber %s found but not paid -> NOT_PAID\n",
                       subscriber_no);
                response_type = PACKET_TYPE_NOT_PAID;
            } else {
                // Subscriber found, technology matches, and paid
                printf("Subscriber %s found, tech ok, paid -> ACCESS_OK\n",
                       subscriber_no);
                response_type = PACKET_TYPE_ACCESS_OK;
            }
        }

        // Build response packet (same struct, different packet_type)
        Packet resp;
        memset(&resp, 0, sizeof(resp));   // clear all fields

        // Set start-of-packet ID
        resp.start_id = htons(START_OF_PACKET_ID);
        // Use same client ID from request
        resp.client_id = client_id;
        // Set packet type to chosen response type (NOT_PAID / NOT_EXIST / ACCESS_OK)
        resp.packet_type = htons(response_type);
        // Echo the same segment number back to the client
        resp.segment_no = segment_no;

        // Fill technology and subscriber_no for the payload
        resp.technology = technology;

        // Copy subscriber number into response with a fixed bound
        strncpy(resp.subscriber_no, subscriber_no, MAX_SUBSCRIBER_LEN - 1);
        // Ensure null-termination
        resp.subscriber_no[MAX_SUBSCRIBER_LEN - 1] = '\0';

        // Compute actual stored subscriber length
        size_t sub_len = strlen(resp.subscriber_no);

        // Length = 1 byte for technology + subscriber_no string length
        resp.length = (uint8_t)(1 + sub_len);


        // Set end-of-packet ID
        resp.end_id = htons(END_OF_PACKET_ID);

        // Send the response packet back to the client
        ssize_t sent = sendto(sockfd,
                              &resp,               // pointer to our Packet struct
                              sizeof(resp),        // send full struct (unused bytes are 0)
                              0,
                              (struct sockaddr *)&from_addr,
                              fromlen);
        if (sent < 0) {
            perror("sendto failed");
        } else {
            printf("Sent response type=0x%X to client (segment=%d)\n",
                   response_type, segment_no);
        }
    }

    // Close the socket before exiting (unreachable in this infinite loop)
    close(sockfd);
    return 0;
}
