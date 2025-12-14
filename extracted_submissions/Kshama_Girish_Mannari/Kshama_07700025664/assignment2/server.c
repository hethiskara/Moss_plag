/* server.c
 *Program Assignment 2.
 * Kshama Girish Mannari
 * SCU ID: 07700025664
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include "packet.h"

#define MAX_DB_ENTRIES 1024
#define MAX_LINE 256

typedef struct {
    uint64_t subscriber_no; /* 40-bit value */
    uint8_t technology;     
    uint8_t paid;           /* 1 = paid, 0 = not paid */
} db_entry_t;

static db_entry_t db[MAX_DB_ENTRIES];
static int db_count = 0;

/* strip non-digit characters and convert to uint64_t */
static uint64_t parse_subscriber_str(const char *s) {
    char digits[32]; size_t di = 0;
    for (size_t i = 0; s[i] && di < sizeof(digits)-1; ++i) {
        if (isdigit((unsigned char)s[i])) digits[di++] = s[i];
    }
    digits[di] = '\0';
    if (di == 0) return 0;
    /* convert decimal string to uint64_t */
    uint64_t v = 0;
    for (size_t i = 0; i < di; ++i) {
        v = v * 10 + (digits[i] - '0');
    }
    return v;
}

/* parse technology token like "04" or "4" into 0x04 */
static uint8_t parse_tech_token(const char *s) {
    /* accept both decimal or hex like "04" */
    int val = 0;
    if (sscanf(s, "%i", &val) >= 1) {
        /* if value > 0xFF, clamp */
        if (val < 0) val = 0;
        if (val > 0xFF) val = 0xFF;
        return (uint8_t)val;
    }
    return 0;
}

static int load_database(const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        perror("fopen Verification_Database.txt");
        return -1;
    }
    char line[MAX_LINE];
    db_count = 0;
    while (fgets(line, sizeof(line), f)) {
        /* skip empty or comment lines */
        char *trim = line;
        while (*trim && isspace((unsigned char)*trim)) trim++;
        if (*trim == '#' || *trim == '\0' || *trim == '\n') continue;

        char subs[64], tech[16], paidstr[8];
        if (sscanf(line, "%63s %15s %7s", subs, tech, paidstr) >= 2) {
            uint64_t subno = parse_subscriber_str(subs);
            uint8_t t = parse_tech_token(tech);
            uint8_t paid = (paidstr[0] == '1') ? 1 : 0;
            if (db_count < MAX_DB_ENTRIES) {
                db[db_count].subscriber_no = subno;
                db[db_count].technology = t;
                db[db_count].paid = paid;
                db_count++;
            }
        }
    }
    fclose(f);
    printf("Loaded %d database entries from %s\n", db_count, filename);
    return 0;
}

/* find subscriber: returns index or -1 if not found at all.
 * If found, returns index; caller still must check technology match and paid.
 */
static int find_subscriber(uint64_t subscriber_no) {
    for (int i = 0; i < db_count; ++i) {
        if (db[i].subscriber_no == subscriber_no) return i;
    }
    return -1;
}

int main(int argc, char **argv) 
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <listen_port>\n", argv[0]);
        return 1;
    }
    const char *dbfile = "Verification_Database.txt";
    if (load_database(dbfile) < 0) {
        fprintf(stderr, "Error loading database file '%s'\n", dbfile);
        /* proceed with empty database */
    }

    int sockfd;
    struct sockaddr_in servaddr, cliaddr;
    socklen_t cliaddrlen = sizeof(cliaddr);
    uint16_t port = (uint16_t)atoi(argv[1]);

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("socket");
        return 1;
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(port);

    if (bind(sockfd, (struct sockaddr*)&servaddr, sizeof(servaddr)) < 0) {
        perror("bind");
        close(sockfd);
        return 1;
    }

    printf("Server listening on UDP port %u\n", port);

    while (1) {
        uint8_t buf[1024];
        ssize_t n = recvfrom(sockfd, buf, sizeof(buf), 0,
                             (struct sockaddr*)&cliaddr, &cliaddrlen);
        if (n < 0) {
            perror("recvfrom");
            continue;
        }

        /* Parse incoming packet */
        uint8_t client_id, seg_no, length, technology;
        uint16_t pkt_type;
        uint64_t subscriber_no;
        int ok = parse_packet(buf, (size_t)n,
                              &client_id, &pkt_type, &seg_no, &length,
                              &technology, &subscriber_no);
        if (ok < 0) {
            fprintf(stderr, "Received invalid packet from client\n");
            continue;
        }

        if (pkt_type != ACC_PER_CODE) {
            fprintf(stderr, "Received non-request packet type 0x%04X - ignoring\n", pkt_type);
            continue;
        }

        printf("Request from client %u: subscriber=%llu tech=0x%02X (seg=%u)\n",
               client_id, (unsigned long long)subscriber_no, technology, seg_no);

        /* verify in database */
        int idx = find_subscriber(subscriber_no);
        uint8_t resp_buf[1024];
        int resp_len = 0;
        if (idx < 0) {
            /* subscriber not found */
            resp_len = build_response_packet(resp_buf, client_id, NOT_EXIST_CODE, seg_no, technology, subscriber_no);
            printf(" -> Subscriber not found -> sending NOT_EXIST\n");
        } else {
            /* found: check technology */
            if (db[idx].technology != technology) {
                /* technology mismatch counts as not exist per spec */
                resp_len = build_response_packet(resp_buf, client_id, NOT_EXIST_CODE, seg_no, technology, subscriber_no);
                printf(" -> Technology mismatch (db=0x%02X) -> sending NOT_EXIST\n", db[idx].technology);
            } else {
                /* technology matches: check paid */
                if (db[idx].paid == 0) {
                    resp_len = build_response_packet(resp_buf, client_id, NOT_PAID_CODE, seg_no, technology, subscriber_no);
                    printf(" -> Subscriber not paid -> sending NOT_PAID\n");
                } else {
                    resp_len = build_response_packet(resp_buf, client_id, ACCESS_OK_CODE, seg_no, technology, subscriber_no);
                    printf(" -> Subscriber allowed -> sending ACCESS_OK\n");
                }
            }
        }

        if (resp_len > 0) {
            ssize_t s = sendto(sockfd, resp_buf, resp_len, 0,
                               (struct sockaddr*)&cliaddr, cliaddrlen);
            if (s < 0) perror("sendto");
        }
    }

    close(sockfd);
    return 0;
}
