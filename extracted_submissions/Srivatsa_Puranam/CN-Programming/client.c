#include <stdio.h>          
#include <stdlib.h>         
#include <unistd.h>         
#include <string.h>         
#include <sys/types.h>      
#include <sys/socket.h>     
#include <netinet/in.h>     
#include <netdb.h>          
#include <sys/time.h>       

void error(const char *msg)
{
    perror(msg);
    exit(0);
}

#define START_OF_PACKET_ID 0xFFFF
#define END_OF_PACKET_ID   0xFFFF
#define CLIENT_ID          0x01

#define TYPE_DATA   0xFFF1
#define TYPE_ACK    0xFFF2
#define TYPE_REJECT 0xFFF3

#define REJECT_OUT_OF_SEQUENCE  0xFFF4
#define REJECT_LENGTH_MISMATCH  0xFFF5
#define REJECT_END_MISSING      0xFFF6
#define REJECT_DUPLICATE        0xFFF7

#pragma pack(push,1)

typedef struct {
    unsigned short start_id;
    unsigned char  client_id;
    unsigned short type;
    unsigned char  segment_no;
    unsigned char  length;
    unsigned char  payload[255];
} DataPacket;

typedef struct {
    unsigned short start_id;
    unsigned char  client_id;
    unsigned short type;
    unsigned char  received_segment_no;
    unsigned short end_id;
} AckPacket;

typedef struct {
    unsigned short start_id;
    unsigned char  client_id;
    unsigned short type;
    unsigned short reject_sub_code;
    unsigned char  received_segment_no;
    unsigned short end_id;
} RejectPacket;

#pragma pack(pop)

int main(int argc, char *argv[])
{
    int sockfd, portno, n, i;
    struct sockaddr_in serv_addr;
    struct hostent *server;
    struct timeval tv;

    if (argc < 3) {
       fprintf(stderr,"usage %s hostname port\n", argv[0]);
       exit(0);
    }

    portno = atoi(argv[2]);

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
        error("ERROR opening socket");

    server = gethostbyname(argv[1]);
    if (server == NULL) {
        fprintf(stderr,"ERROR, no such host\n");
        exit(0);
    }

    bzero((char *) &serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;

    bcopy((char *)server->h_addr,
          (char *)&serv_addr.sin_addr.s_addr,
          server->h_length);

    serv_addr.sin_port = htons(portno);

    if (connect(sockfd,(struct sockaddr *) &serv_addr,sizeof(serv_addr)) < 0)
        error("ERROR connecting");

    tv.tv_sec  = 3;
    tv.tv_usec = 0;
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO,
                   &tv, sizeof(tv)) < 0)
        error("ERROR setting socket timeout");

    printf("Client: connected to %s:%d\n", argv[1], portno);


    for (int seg = 1; seg <= 5; seg++) {
        DataPacket pkt;
        char msg[64];
        int retries = 0;
        size_t bytes_to_send;
        int r;
        RejectPacket resp;
        unsigned short end_marker;

        pkt.start_id   = htons(START_OF_PACKET_ID);
        pkt.client_id  = CLIENT_ID;
        pkt.type       = htons(TYPE_DATA);
        pkt.segment_no = (unsigned char)seg;

        snprintf(msg, sizeof(msg), "First batch segment %d", seg);
        pkt.length = (unsigned char)strlen(msg);

        for (i = 0; i < pkt.length; i++)
            pkt.payload[i] = (unsigned char)msg[i];

        end_marker = htons(END_OF_PACKET_ID);
        memcpy(&pkt.payload[pkt.length], &end_marker, sizeof(unsigned short));

        bytes_to_send = 7 + pkt.length + 2;

        while (retries < 3) {
            n = write(sockfd, &pkt, bytes_to_send);
            if (n < 0)
                error("ERROR writing to socket");

            printf("Client: sent segment %d (try %d)\n", seg, retries+1);

            r = read(sockfd, &resp, sizeof(resp));
            if (r < 0) {
                printf("Client: ACK timer expired for segment %d, resending\n", seg);
                retries++;
                continue;
            }

            if (r >= (int)sizeof(AckPacket)) {
                AckPacket *ack = (AckPacket *)&resp;
                if (ntohs(ack->type) == TYPE_ACK) {
                    printf("Client: received ACK for segment %d\n",
                           ack->received_segment_no);
                    break;
                }
            }

            if (r >= (int)sizeof(RejectPacket)) {
                RejectPacket *rej = (RejectPacket *)&resp;
                if (ntohs(rej->type) == TYPE_REJECT) {
                    printf("Client: received REJECT 0x%X for segment %d\n",
                           ntohs(rej->reject_sub_code), rej->received_segment_no);
                    break;
                }
            }

            printf("Client: unknown response, not retrying this packet\n");
            break;
        }

        if (retries == 3)
            printf("Server does not respond\n");
    }


    {
        DataPacket pkt;
        char msg[64];
        int retries = 0;
        size_t bytes_to_send;
        int r;
        RejectPacket resp;
        int seg_no = 8;
        unsigned short end_marker;

        pkt.start_id   = htons(START_OF_PACKET_ID);
        pkt.client_id  = CLIENT_ID;
        pkt.type       = htons(TYPE_DATA);
        pkt.segment_no = (unsigned char)seg_no;

        snprintf(msg, sizeof(msg), "Second batch: out-of-sequence");
        pkt.length = (unsigned char)strlen(msg);
        for (i = 0; i < pkt.length; i++)
            pkt.payload[i] = (unsigned char)msg[i];

        end_marker = htons(END_OF_PACKET_ID);
        memcpy(&pkt.payload[pkt.length], &end_marker, sizeof(unsigned short));

        bytes_to_send = 7 + pkt.length + 2;

        while (retries < 3) {
            n = write(sockfd, &pkt, bytes_to_send);
            if (n < 0)
                error("ERROR writing to socket");

            printf("Client: sent OUT-OF-SEQUENCE (seg=%d, try %d)\n",
                   seg_no, retries+1);

            r = read(sockfd, &resp, sizeof(resp));
            if (r < 0) {
                printf("Client: ACK timer expired (out-of-sequence), resending\n");
                retries++;
                continue;
            }

            if (r >= (int)sizeof(RejectPacket)) {
                RejectPacket *rej = (RejectPacket *)&resp;
                if (ntohs(rej->type) == TYPE_REJECT) {
                    printf("Client: REJECT 0x%X for segment %d (out-of-sequence)\n",
                           ntohs(rej->reject_sub_code), rej->received_segment_no);
                    break;
                }
            }

            if (r >= (int)sizeof(AckPacket)) {
                AckPacket *ack = (AckPacket *)&resp;
                if (ntohs(ack->type) == TYPE_ACK) {
                    printf("Client: ACK for segment %d (unexpected)\n",
                           ack->received_segment_no);
                    break;
                }
            }

            printf("Client: unknown response for out-of-sequence packet\n");
            break;
        }

        if (retries == 3)
            printf("Server does not respond\n");
    }

    {
        DataPacket pkt;
        char msg[64];
        int retries = 0;
        size_t bytes_to_send;
        int r;
        RejectPacket resp;
        int seg_no = 6;
        int real_len;
        unsigned short end_marker;

        pkt.start_id   = htons(START_OF_PACKET_ID);
        pkt.client_id  = CLIENT_ID;
        pkt.type       = htons(TYPE_DATA);
        pkt.segment_no = (unsigned char)seg_no;

        snprintf(msg, sizeof(msg), "Second batch: length mismatch");
        real_len = (int)strlen(msg);          

        pkt.length = (unsigned char)(real_len + 5);   

        for (i = 0; i < real_len; i++)
            pkt.payload[i] = (unsigned char)msg[i];
        
        end_marker = htons(END_OF_PACKET_ID);
        memcpy(&pkt.payload[real_len], &end_marker, sizeof(unsigned short));

        bytes_to_send = 7 + real_len + 2;     

        while (retries < 3) {
            n = write(sockfd, &pkt, bytes_to_send);
            if (n < 0)
                error("ERROR writing to socket");

            printf("Client: sent LENGTH MISMATCH (seg=%d, try %d)\n",
                   seg_no, retries+1);

            r = read(sockfd, &resp, sizeof(resp));
            if (r < 0) {
                printf("Client: ACK timer expired (length mismatch), resending\n");
                retries++;
                continue;
            }

            if (r >= (int)sizeof(RejectPacket)) {
                RejectPacket *rej = (RejectPacket *)&resp;
                if (ntohs(rej->type) == TYPE_REJECT) {
                    printf("Client: REJECT 0x%X for segment %d (length mismatch)\n",
                           ntohs(rej->reject_sub_code), rej->received_segment_no);
                    break;
                }
            }

            printf("Client: unexpected/unknown response for length mismatch\n");
            break;
        }

        if (retries == 3)
            printf("Server does not respond\n");
    }

    {
        DataPacket pkt;
        char msg[64];
        int retries = 0;
        size_t bytes_to_send;
        int r;
        RejectPacket resp;
        int seg_no = 6;

        pkt.start_id   = htons(START_OF_PACKET_ID);
        pkt.client_id  = CLIENT_ID;
        pkt.type       = htons(TYPE_DATA);
        pkt.segment_no = (unsigned char)seg_no;

        snprintf(msg, sizeof(msg), "Second batch: missing end ID");
        pkt.length = (unsigned char)strlen(msg);
        for (i = 0; i < pkt.length; i++)
            pkt.payload[i] = (unsigned char)msg[i];

        pkt.payload[pkt.length]   = 0x00;
        pkt.payload[pkt.length+1] = 0x00;

        bytes_to_send = 7 + pkt.length + 2;

        while (retries < 3) {
            n = write(sockfd, &pkt, bytes_to_send);
            if (n < 0)
                error("ERROR writing to socket");

            printf("Client: sent MISSING END ID (seg=%d, try %d)\n",
                   seg_no, retries+1);

            r = read(sockfd, &resp, sizeof(resp));
            if (r < 0) {
                printf("Client: ACK timer expired (missing end ID), resending\n");
                retries++;
                continue;
            }

            if (r >= (int)sizeof(RejectPacket)) {
                RejectPacket *rej = (RejectPacket *)&resp;
                if (ntohs(rej->type) == TYPE_REJECT) {
                    printf("Client: REJECT 0x%X for segment %d (missing end ID)\n",
                           ntohs(rej->reject_sub_code), rej->received_segment_no);
                    break;
                }
            }

            printf("Client: unexpected/unknown response for missing end ID\n");
            break;
        }

        if (retries == 3)
            printf("Server does not respond\n");
    }

    {
        DataPacket pkt;
        char msg[64];
        int retries = 0;
        size_t bytes_to_send;
        int r;
        RejectPacket resp;
        int seg_no = 6;
        unsigned short end_marker;

        pkt.start_id   = htons(START_OF_PACKET_ID);
        pkt.client_id  = CLIENT_ID;
        pkt.type       = htons(TYPE_DATA);
        pkt.segment_no = (unsigned char)seg_no;

        snprintf(msg, sizeof(msg), "Second batch: correct segment 6");
        pkt.length = (unsigned char)strlen(msg);
        for (i = 0; i < pkt.length; i++)
            pkt.payload[i] = (unsigned char)msg[i];

        end_marker = htons(END_OF_PACKET_ID);
        memcpy(&pkt.payload[pkt.length], &end_marker, sizeof(unsigned short));

        bytes_to_send = 7 + pkt.length + 2;

        while (retries < 3) {
            n = write(sockfd, &pkt, bytes_to_send);
            if (n < 0)
                error("ERROR writing to socket");

            printf("Client: sent CORRECT seg=6 (try %d)\n", retries+1);

            r = read(sockfd, &resp, sizeof(resp));
            if (r < 0) {
                printf("Client: ACK timer expired (correct seg 6), resending\n");
                retries++;
                continue;
            }

            if (r >= (int)sizeof(AckPacket)) {
                AckPacket *ack = (AckPacket *)&resp;
                if (ntohs(ack->type) == TYPE_ACK) {
                    printf("Client: received ACK for segment %d (correct seg 6)\n",
                           ack->received_segment_no);
                    break;
                }
            }

            printf("Client: unexpected/unknown response for correct seg 6\n");
            break;
        }

        if (retries == 3)
            printf("Server does not respond\n");
    }

    {
        DataPacket pkt;
        char msg[64];
        int retries = 0;
        size_t bytes_to_send;
        int r;
        RejectPacket resp;
        int seg_no = 1;
        unsigned short end_marker;

        pkt.start_id   = htons(START_OF_PACKET_ID);
        pkt.client_id  = CLIENT_ID;
        pkt.type       = htons(TYPE_DATA);
        pkt.segment_no = (unsigned char)seg_no;

        snprintf(msg, sizeof(msg), "Second batch: duplicate segment 1");
        pkt.length = (unsigned char)strlen(msg);
        for (i = 0; i < pkt.length; i++)
            pkt.payload[i] = (unsigned char)msg[i];

        end_marker = htons(END_OF_PACKET_ID);
        memcpy(&pkt.payload[pkt.length], &end_marker, sizeof(unsigned short));

        bytes_to_send = 7 + pkt.length + 2;

        while (retries < 3) {
            n = write(sockfd, &pkt, bytes_to_send);
            if (n < 0)
                error("ERROR writing to socket");

            printf("Client: sent DUPLICATE (seg=%d, try %d)\n",
                   seg_no, retries+1);

            r = read(sockfd, &resp, sizeof(resp));
            if (r < 0) {
                printf("Client: ACK timer expired (duplicate), resending\n");
                retries++;
                continue;
            }

            if (r >= (int)sizeof(RejectPacket)) {
                RejectPacket *rej = (RejectPacket *)&resp;
                if (ntohs(rej->type) == TYPE_REJECT) {
                    printf("Client: REJECT 0x%X for segment %d (duplicate)\n",
                           ntohs(rej->reject_sub_code), rej->received_segment_no);
                    break;
                }
            }

            printf("Client: unexpected/unknown response for duplicate packet\n");
            break;
        }

        if (retries == 3)
            printf("Server does not respond\n");
    }

    close(sockfd);
    return 0;
}