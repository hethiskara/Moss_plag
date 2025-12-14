// client2.c
// Nirja Basawa
// SCU ID: 07700009598
// compile --> gcc -o client2 client2.c

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "packet.h"

#define SERVER_IP "127.0.0.1"
#define PORT 9090

// taken from client.c
int wait_for_response(int sock, uint8_t *buffer, int buflen, int timeout_sec) {
    fd_set fds;
    struct timeval tv;

    FD_ZERO(&fds);
    FD_SET(sock, &fds);

    tv.tv_sec  = timeout_sec;
    tv.tv_usec = 0;

    int rv = select(sock + 1, &fds, NULL, NULL, &tv);
    if (rv == -1) return -1;   // error
    if (rv == 0)  return 0;    // timeout

    int n = recv(sock, buffer, buflen, 0);
    return (n > 0) ? n : -1;
}

int main() {
    // create UDP socket
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    struct sockaddr_in serv;
    socklen_t slen = sizeof(serv);

    // server address
    memset(&serv, 0, sizeof(serv));
    serv.sin_family = AF_INET;
    serv.sin_port = htons(PORT);
    inet_aton(SERVER_IP, &serv.sin_addr);

    // --------- build access-request -------------
    uint8_t buf[64];
    int idx = 0;

    uint16_t sid = htons(START_ID);     // start id
    memcpy(buf+idx, &sid, 2); idx += 2; 

    buf[idx++] = 2; // client id

    uint16_t t = htons(ACC_PER);        // type
    memcpy(buf+idx, &t, 2); idx += 2;

    buf[idx++] = 0; // seg no

    // edit payload from Verification_Database.txt
    char payload[] = "408-680-8821 05";   // define payload - sub num and tech
    uint8_t len = strlen(payload);

    buf[idx++] = len;               // payload length
    memcpy(buf+idx, payload, len);
    idx += len;

    uint16_t eid = htons(END_ID);   // end id
    memcpy(buf+idx, &eid, 2);
    idx += 2;

    // debug print and send to server
    printf("Client sending %d bytes:\n", idx);
    for (int i = 0; i < idx; i++) printf("%02X ", buf[i]);
    printf("\n");

    // ack_timer ------- wait for response -------
    int attempts = 0;
    uint8_t resp[64];
    int n;

    while (attempts < 3) {

        sendto(sock, buf, idx, 0, (struct sockaddr*)&serv, slen);
        printf("Sent request (attempt %d)\n", attempts + 1);

        n = wait_for_response(sock, resp, sizeof(resp), 3);  // 3-second timeout

        if (n > 0) break;   // response received

        if (n == 0)
            printf("Timeout waiting for server... retrying...\n");
        else
            printf("recv() error\n");

        attempts++;
    }

    if (attempts == 3) {
        printf("Server not responding. Giving up.\n");
        close(sock);
        return 1;
    }


    // ------ process response from server --------
    uint16_t type;
    memcpy(&type, resp + 3, 2); // type begins at offset 3
    type = ntohs(type);

    printf("Server response type: 0x%04X\n", type);

    // print server response
    if (type == NOT_EXIST) printf("Subscriber does NOT EXIST\n");
    else if (type == NOT_PAID) printf("Subscriber exists but NOT PAID\n");
    else if (type == ACCESS_OK) printf("ACCESS OK\n");
    else printf("Unknown response\n");

    // close socket
    close(sock);
    return 0;
}
