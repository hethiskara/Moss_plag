// server2.c
// Nirja Basawa
// SCU ID: 07700009598
// compile --> gcc -o server2 server2.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "packet.h"

#define SERVER2_PORT 9090
#define DB_FILE "Verification_Database.txt"

// DB entry struct - subscriber num, tech, paid
typedef struct {
    char subscriber[32];
    char tech[8];
    int paid;   // 1 - paid, 0 - unpaid
} DBEntry;

// load entry data from DB_FILE
DBEntry* load_db(size_t *count) {
    FILE *f = fopen(DB_FILE, "r");
    if (!f) { *count = 0; return NULL; }

    DBEntry *arr = NULL;
    size_t cap = 8;     // initial capacity
    *count = 0;

    arr = malloc(cap * sizeof(DBEntry));

    char s[32], t[8];
    int paid;

    // read file until end in format
    while (fscanf(f, "%31s %7s %d", s, t, &paid) == 3) {
        // resize
        if (*count == cap) {
            cap *= 2;
            arr = realloc(arr, cap * sizeof(DBEntry));
        }
        strcpy(arr[*count].subscriber, s);
        strcpy(arr[*count].tech, t);
        arr[*count].paid = paid;
        (*count)++;
    }

    fclose(f);
    return arr;
}

int main() {
    int sockfd;
    struct sockaddr_in serv, cli;
    socklen_t clen = sizeof(cli);

    // create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("socket"); exit(1); }

    // prep server address structure
    memset(&serv, 0, sizeof(serv));
    serv.sin_family = AF_INET;
    serv.sin_addr.s_addr = INADDR_ANY;
    serv.sin_port = htons(SERVER2_PORT);

    // bind socket to port 
    if (bind(sockfd, (struct sockaddr*)&serv, sizeof(serv)) < 0) {
        perror("bind");
        exit(1);
    }

    printf("Server2 listening on UDP port %d\n", SERVER2_PORT);

    // start receiving ack-permission request from client
    while (1) {

        uint8_t buffer[512];
        int n = recvfrom(sockfd, buffer, sizeof(buffer), 0,
                         (struct sockaddr*)&cli, &clen);
        if (n <= 0) continue;

        // manual parsing, read from buffer
        DataPacket req;
        memset(&req, 0, sizeof(req));

        memcpy(&req.start_id, buffer+0, 2);
        req.start_id = ntohs(req.start_id);

        memcpy(&req.client_id, buffer+2, 1);

        memcpy(&req.type, buffer+3, 2);
        req.type = ntohs(req.type);

        memcpy(&req.seg_no, buffer+5, 1);
        memcpy(&req.length, buffer+6, 1);

        if (req.length > 0) {
            memcpy(req.payload, buffer+7, req.length);
            req.payload[req.length] = 0;
        }

        memcpy(&req.end_id, buffer + 7 + req.length, 2);
        req.end_id = ntohs(req.end_id);

        // debug print
        printf("Received %d bytes:\n", n);
        for (int i = 0; i < n; i++) printf("%02X ", buffer[i]);
        printf("\n");

        // --------- validate request ------------
        if (req.start_id != START_ID || req.end_id != END_ID) {
            printf("Bad frame\n");
            continue;
        }

        if (req.type != ACC_PER) {
            printf("Ignoring non-access-permission request\n");
            continue;
        }

        // extract subscriber + tech, parse payload
        char sub[32] = {0};
        char tech[8] = {0};

        sscanf(req.payload, "%31s %7s", sub, tech);
        printf("Access request for %s (%s)\n", sub, tech);

        // load DB
        size_t db_count = 0;
        DBEntry *db = load_db(&db_count);

        // search for entry
        uint16_t response_type = NOT_EXIST;
        for (size_t i = 0; i < db_count; i++) {
            if (strcmp(sub, db[i].subscriber) == 0 &&
                strcmp(tech, db[i].tech) == 0) {
                // entry found --> ACCESS_OK or NOT_PAID
                response_type = (db[i].paid ? ACCESS_OK : NOT_PAID);
                break;
            }
        }
        free(db);

        // build response
        uint8_t outbuf[64];
        int idx = 0;

        uint16_t sid = htons(START_ID);
        memcpy(outbuf+idx, &sid, 2); idx += 2;

        outbuf[idx++] = req.client_id;

        uint16_t t = htons(response_type);
        memcpy(outbuf+idx, &t, 2); idx += 2;

        outbuf[idx++] = 0; // seg_no not used
        outbuf[idx++] = 0; // length = 0, no payload

        uint16_t eid = htons(END_ID);
        memcpy(outbuf+idx, &eid, 2); idx += 2;

        // ack_timer functionality *?
        // sleep(5);
        // send response to client
        sendto(sockfd, outbuf, idx, 0, (struct sockaddr*)&cli, clen);

        printf("Response sent: 0x%04X\n", response_type);
    }

    // close socket
    close(sockfd);
    return 0;
}
