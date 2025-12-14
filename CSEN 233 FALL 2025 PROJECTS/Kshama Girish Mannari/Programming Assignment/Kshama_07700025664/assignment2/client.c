/* client.c
 *Program Assignment 2.
 * Kshama Girish Mannari
 * SCU ID: 07700025664
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/select.h>
#include "packet.h"

#define TIMEOUT_SEC 2
#define MAX_RETRIES 3

/* helper to parse subscriber decimal string to uint64 (like server) */
static uint64_t parse_subscriber_str(const char *s) 
{
    char digits[32]; size_t di = 0;
    for (size_t i = 0; s[i] && di < sizeof(digits)-1; ++i) {
        if (isdigit((unsigned char)s[i])) digits[di++] = s[i];
    }
    digits[di] = '\0';
    uint64_t v = 0;
    for (size_t i = 0; i < di; ++i) v = v * 10 + (digits[i] - '0');
    return v;
}

int main(int argc, char **argv) 
{
    if (argc != 6) 
    {
        fprintf(stderr, "Usage: %s <server_ip> <server_port> <client_id> <subscriber_no> <technology>\n", argv[0]);
        return 1;
    }

    const char *server_ip = argv[1];
    int server_port = atoi(argv[2]);
    int client_id_i = atoi(argv[3]);
    const char *subscriber_str = argv[4];
    const char *tech_str = argv[5];

    uint8_t client_id = (uint8_t)client_id_i;
    uint64_t subscriber_no = parse_subscriber_str(subscriber_str);

    /* parse tech token */
    int tech_val = 0;
    sscanf(tech_str, "%i", &tech_val);
    uint8_t technology = (uint8_t)tech_val;

    int sockfd;
    struct sockaddr_in servaddr;
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("socket");
        return 1;
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons((uint16_t)server_port);
    if (inet_pton(AF_INET, server_ip, &servaddr.sin_addr) != 1) {
        fprintf(stderr, "Invalid server IP\n");
        close(sockfd);
        return 1;
    }

    uint8_t outbuf[1024];
    uint8_t inbuf[1024];
    uint8_t segment_no = 1;

    int packet_len = build_access_request_packet(outbuf, client_id, segment_no, technology, subscriber_no);
    if (packet_len < 0) {
        fprintf(stderr, "Failed to build request packet\n");
        close(sockfd);
        return 1;
    }

    int tries = 0;
    ssize_t sent = 0;
    while (tries < MAX_RETRIES) {
        ssize_t s = sendto(sockfd, outbuf, packet_len, 0,
                           (struct sockaddr*)&servaddr, sizeof(servaddr));
        if (s < 0) {
            perror("sendto");
            close(sockfd);
            return 1;
        }
        sent = s;
        printf("Sent request (%d bytes). Waiting for reply (try %d/%d)...\n", (int)s, tries+1, MAX_RETRIES);

        /* wait for reply with select timeout */
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);
        struct timeval tv;
        tv.tv_sec = TIMEOUT_SEC;
        tv.tv_usec = 0;

        int rv = select(sockfd + 1, &readfds, NULL, NULL, &tv);
        if (rv > 0 && FD_ISSET(sockfd, &readfds)) {
            socklen_t slen = sizeof(servaddr);
            ssize_t n = recvfrom(sockfd, inbuf, sizeof(inbuf), 0,
                                 (struct sockaddr*)&servaddr, &slen);
            if (n < 0) {
                perror("recvfrom");
                close(sockfd);
                return 1;
            }
            /* parse response */
            uint8_t resp_client_id, resp_seg, resp_length, resp_tech;
            uint16_t resp_type;
            uint64_t resp_sub;
            if (parse_packet(inbuf, (size_t)n, &resp_client_id, &resp_type, &resp_seg, &resp_length, &resp_tech, &resp_sub) < 0) {
                fprintf(stderr, "Invalid response packet\n");
                close(sockfd);
                return 1;
            }
            if (resp_client_id != client_id) {
                fprintf(stderr, "Response client id mismatch (got %u, expected %u)\n", resp_client_id, client_id);
                /* Continue waiting or treat as invalid */
                close(sockfd);
                return 1;
            }
            printf("Received response: type=0x%04X seg=%u tech=0x%02X subscriber=%llu\n", resp_type, resp_seg, resp_tech, (unsigned long long)resp_sub);

            if (resp_type == NOT_PAID_CODE) {
                printf("Server response: Subscriber has NOT PAID.\n");
            } else if (resp_type == NOT_EXIST_CODE) {
                printf("Server response: Subscriber DOES NOT EXIST or technology mismatch.\n");
            } else if (resp_type == ACCESS_OK_CODE) {
                printf("Server response: ACCESS GRANTED. Subscriber permitted to access network.\n");
            } else {
                printf("Server response: Unknown code 0x%04X\n", resp_type);
            }

            close(sockfd);
            return 0;
        } 
        else if (rv == 0) {
          /* timeout - retransmit */
          tries++;
    fprintf(stderr, "ACK_TIMER EXPIRED: No response from server (attempt %d/%d).\n", tries+1, MAX_RETRIES);
    
    if (tries >= MAX_RETRIES)
    {
        fprintf(stderr, "ACK_TIMER EXPIRED: No response after %d attempts. Closing socket.\n", MAX_RETRIES);
        close(sockfd);
        return 1; // Exit client
        }
    }

    printf("No reply after %d retries. Giving up.\n", MAX_RETRIES);
    close(sockfd);
    return 1;
}
}
