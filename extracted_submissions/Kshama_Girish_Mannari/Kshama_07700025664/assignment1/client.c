/* client.c
 *Program Assignment 1.
 * Kshama Girish Mannari
 * SCU ID: 07700025664
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <sys/select.h>
#include <time.h>

#define SERVER_PORT 8080
#define SERVER_IP "127.0.0.1"
#define BUF_SIZE 1024

#define START_ID 0xFFFF
#define END_ID   0xFFFF

#define TYPE_DATA   0xFFF1
#define TYPE_ACK    0xFFF2
#define TYPE_REJECT 0xFFF3

#define REJ_OUT_OF_SEQUENCE 0xFFF4
#define REJ_LENGTH_MISMATCH 0xFFF5
#define REJ_END_MISSING     0xFFF6
#define REJ_DUPLICATE       0xFFF7


static void put_u16(unsigned char *buf, int offset, uint16_t v) {
    uint16_t hv = htons(v);
    memcpy(buf + offset, &hv, 2);
}
static uint16_t get_u16(unsigned char *buf, int offset) {
    uint16_t hv;
    memcpy(&hv, buf + offset, 2);
    return ntohs(hv);
}

// Build a normal data packet into outbuf, return total length
int build_data_packet(unsigned char *outbuf, uint8_t client_id, uint16_t seg_no, const unsigned char *payload, uint8_t payload_len) {
    int idx = 0;
    put_u16(outbuf, idx, START_ID); idx += 2;
    outbuf[idx++] = client_id;
    put_u16(outbuf, idx, TYPE_DATA); idx += 2;
    put_u16(outbuf, idx, seg_no); idx += 2;
    outbuf[idx++] = payload_len;
    if (payload_len > 0) {
        memcpy(outbuf + idx, payload, payload_len);
        idx += payload_len;
    }
    put_u16(outbuf, idx, END_ID); idx += 2;
    return idx;
}


// 0 = correct
// 1 = out-of-sequence (use seg_no_out)
// 2 = length mismatch (header length != real payload)
// 3 = missing end (put end id = 0xFFF0)
// 4 = duplicate (send an already sent segment number)
int build_error_packet(unsigned char *outbuf, uint8_t client_id, uint16_t seg_no, const unsigned char *payload, uint8_t payload_len, int err_type, uint16_t alt_seg_no) {
    int idx = 0;
    put_u16(outbuf, idx, START_ID); idx += 2;
    outbuf[idx++] = client_id;
    put_u16(outbuf, idx, TYPE_DATA); idx += 2;

    uint16_t use_seg = seg_no;
    if (err_type == 1) use_seg = alt_seg_no;     // out-of-seq: use a different seg
    if (err_type == 4) use_seg = alt_seg_no;     // duplicate: set to previously accepted seg
    put_u16(outbuf, idx, use_seg); idx += 2;

    uint8_t header_len = payload_len;
    if (err_type == 2) header_len = payload_len + 5; // length mismatch
    outbuf[idx++] = header_len;

    if (payload_len > 0) {
        memcpy(outbuf + idx, payload, payload_len);
        idx += payload_len;
    }

    if (err_type == 3) {
        put_u16(outbuf, idx, 0xFFF0); idx += 2; // missing/corrupt end ID
    } else {
        put_u16(outbuf, idx, END_ID); idx += 2;
    }

    return idx;
}

// Wait for response with timeout_seconds. Return 0 on recv ok, -1 on timeout
int wait_for_response(int sock, unsigned char *rbuf, int *rlen, int timeout_seconds) {
    fd_set readfds;
    FD_ZERO(&readfds);
    FD_SET(sock, &readfds);
    struct timeval tv;
    tv.tv_sec = timeout_seconds;
    tv.tv_usec = 0;
    int rv = select(sock + 1, &readfds, NULL, NULL, &tv);
    if (rv == -1) {
        perror("select");
        return -1;
    } else if (rv == 0) 
    {
        fprintf(stderr, "ACK_TIMER EXPIRED: No response from server within %d seconds.\n", timeout_seconds);
        return -1; // timeout
    } else {
        *rlen = recv(sock, rbuf, BUF_SIZE, 0);
        return 0;
    }
}

void print_bytes(unsigned char *b, int len) {
    for (int i = 0; i < len; ++i) printf("%02X ", b[i]);
    printf("\n");
}

int main() 
{
    int sock;
    struct sockaddr_in servaddr;
    unsigned char sendbuf[BUF_SIZE], recvbuf[BUF_SIZE];

    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) < 0) { perror("socket"); exit(1); }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, SERVER_IP, &servaddr.sin_addr);

    uint8_t client_id = 0x01; // example client id
    printf("Client starting. Client ID = %u\n", client_id);

    // Prepare payloads for packets
    unsigned char payloads[5][64];
    int payload_lens[5];
    for (int i = 0; i < 5; ++i) {
        snprintf((char*)payloads[i], sizeof(payloads[i]), "This is packet %d payload", i+1);
        payload_lens[i] = (int)strlen((char*)payloads[i]);
    }

    // --------- Phase 1: send 5 correct packets 1..5 and expect ACKs ----------
    printf("\n=== PHASE 1: Sending 5 correct packets ===\n");
    for (int i = 0; i < 5; ++i) {
        uint16_t seg = i + 1;
        int pktlen = build_data_packet(sendbuf, client_id, seg, payloads[i], (uint8_t)payload_lens[i]);
        int attempt;
        int acknowledged = 0;
        for (attempt = 1; attempt <= 3; ++attempt) {
            ssize_t sent = sendto(sock, sendbuf, pktlen, 0, (struct sockaddr*)&servaddr, sizeof(servaddr));
            if (sent < 0) { perror("sendto"); close(sock); exit(1); }
            printf("Client -> Sent DATA seg=%u length=%d (attempt %d)\n", seg, pktlen, attempt);

            int rlen = 0;
            if (wait_for_response(sock, recvbuf, &rlen, 3) == 0) {
                // parse response
                uint16_t start = get_u16(recvbuf, 0);
                uint8_t r_client_id = recvbuf[2];
                uint16_t r_type = get_u16(recvbuf, 3);
                if (r_type == TYPE_ACK) {
                    uint16_t rseg = get_u16(recvbuf, 5);
                    printf("Client <- Received ACK for segment %u\n", rseg);
                    acknowledged = 1;
                    break;
                } else if (r_type == TYPE_REJECT) {
                    uint16_t rej_code = get_u16(recvbuf, 5);
                    uint16_t rseg = get_u16(recvbuf, 7);
                    printf("Client <- Received REJECT (0x%X) for segment %u\n", rej_code, rseg);
                    // do not retransmit on reject per assignment—just continue to next packet
                    acknowledged = 1; // treat as handled
                    break;
                } else {
                    printf("Client <- Received unknown type 0x%X\n", r_type);
                }
            } else {
                // timeout
                if (attempt < 3) {
                    printf("Client -> ACK timeout for seg %u; resending packet (attempt %d)\n", seg, attempt+1);
                } else {
                    printf("Client -> ACK timeout for seg %u after 3 attempts. Server does not respond\n", seg);
                    close(sock);
                    return 0;
                }
            }
        }
        // move to next packet in phase 1
    }

    // --------- Phase 2: send 5 packets with one correct and 4 with errors ----------
    printf("\n=== PHASE 2: Sending 5 packets (1 correct, 4 with errors) ===\n");
    // Design: packet 1 -> correct
    // packet 2 -> out-of-sequence (send seg 10)
    // packet 3 -> length mismatch
    // packet 4 -> missing end
    // packet 5 -> duplicate (send seg 1 again)
    for (int i = 0; i < 5; ++i) {
        uint16_t seg = i + 1;
        int pktlen = 0;
        int err_type = 0;
        uint16_t alt_seg = 0;

        if (i == 0) {
            // correct
            err_type = 0;
            pktlen = build_data_packet(sendbuf, client_id, seg, payloads[i], (uint8_t)payload_lens[i]);
            printf("Client -> (phase2) Sending correct DATA seg=%u\n", seg);
        } else if (i == 1) {
            // out-of-sequence
            err_type = 1;
            alt_seg = 10;
            pktlen = build_error_packet(sendbuf, client_id, seg, payloads[i], (uint8_t)payload_lens[i], err_type, alt_seg);
            printf("Client -> (phase2) Sending OUT-OF-SEQUENCE packet: header seg=%u actual seg field=%u\n", seg, alt_seg);
        } else if (i == 2) {
            // length mismatch
            err_type = 2;
            pktlen = build_error_packet(sendbuf, client_id, seg, payloads[i], (uint8_t)payload_lens[i], err_type, 0);
            printf("Client -> (phase2) Sending LENGTH MISMATCH packet: seg=%u (header length != actual)\n", seg);
        } else if (i == 3) {
            // missing end
            err_type = 3;
            pktlen = build_error_packet(sendbuf, client_id, seg, payloads[i], (uint8_t)payload_lens[i], err_type, 0);
            printf("Client -> (phase2) Sending MISSING END packet: seg=%u\n", seg);
        } else if (i == 4) {
            // duplicate: send seg=1 again (assumes server accepted seg 1 earlier)
            err_type = 4;
            alt_seg = 1;
            pktlen = build_error_packet(sendbuf, client_id, seg, payloads[i], (uint8_t)payload_lens[i], err_type, alt_seg);
            printf("Client -> (phase2) Sending DUPLICATE packet - using seg field=%u (duplicate)\n", alt_seg);
        }

        // send once; on REJECT, continue. On timeout apply retransmit behavior (still specified)
        int attempt;
        int handled = 0;
        for (attempt = 1; attempt <= 3; ++attempt) {
            ssize_t sent = sendto(sock, sendbuf, pktlen, 0, (struct sockaddr*)&servaddr, sizeof(servaddr));
            if (sent < 0) { perror("sendto"); close(sock); exit(1); }
            printf("Client -> Sent (phase2) packet (attempt %d)\n", attempt);
            int rlen = 0;
            if (wait_for_response(sock, recvbuf, &rlen, 3) == 0) {
                uint16_t r_type = get_u16(recvbuf, 3);
                if (r_type == TYPE_ACK) {
                    uint16_t rseg = get_u16(recvbuf, 5);
                    printf("Client <- Received ACK for segment %u\n", rseg);
                    handled = 1;
                    break;
                } else if (r_type == TYPE_REJECT) {
                    uint16_t rej_code = get_u16(recvbuf, 5);
                    uint16_t rseg = get_u16(recvbuf, 7);
                    printf("Client <- Received REJECT (0x%X) for segment %u\n", rej_code, rseg);
                    handled = 1;
                    break;
                } else {
                    printf("Client <- Received unknown response type 0x%X\n", r_type);
                    handled = 1; // don't keep retrying on unknown response
                    break;
                }
            } else {
                if (attempt < 3) {
                    printf("Client -> ACK timeout for phase2 packet; resending (attempt %d)\n", attempt+1);
                } else {
                    printf("Client -> ACK timeout after 3 attempts. Server does not respond\n");
                    close(sock);
                    return 0;
                }
            }
        }
    }

    printf("\nClient finished sending packets.\n");
    close(sock);
    return 0;
}