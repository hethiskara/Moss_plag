#include <stdio.h>          
#include <stdlib.h>         
#include <string.h>         
#include <unistd.h>         
#include <sys/types.h>      
#include <sys/socket.h>     
#include <netinet/in.h>     

void error(const char *msg)
{
    perror(msg);
    exit(1);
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
    unsigned char  end_space[2]; 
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
    int sockfd;
    int portno;
    socklen_t clilen;
    struct sockaddr_in serv_addr, cli_addr;
    DataPacket pkt;
    int expected_segment = 1;    
    int n;

    if (argc < 2) {
        fprintf(stderr,"ERROR, no port provided\n");
        exit(1);
    }

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
        error("ERROR opening socket");

    bzero((char *) &serv_addr, sizeof(serv_addr));

    portno = atoi(argv[1]);
    serv_addr.sin_family      = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port        = htons(portno);

    if (bind(sockfd, (struct sockaddr *) &serv_addr,
             sizeof(serv_addr)) < 0)
        error("ERROR on binding");

    printf("Server: listening on UDP port %d\n", portno);

    clilen = sizeof(cli_addr);

    while (1) {
        unsigned short reject_code = 0;

        n = recvfrom(sockfd, &pkt, sizeof(pkt), 0,
                     (struct sockaddr *) &cli_addr, &clilen);
        if (n < 0)
            error("ERROR on recvfrom");

        if (ntohs(pkt.start_id) != START_OF_PACKET_ID ||
            pkt.client_id != CLIENT_ID ||
            ntohs(pkt.type) != TYPE_DATA) {
            continue;
        }

        printf("\nServer: received segment %d, declared length = %d, bytes = %d\n",
               pkt.segment_no, pkt.length, n);

        if (pkt.segment_no != expected_segment) {
            if (pkt.segment_no < expected_segment) {
                reject_code = REJECT_DUPLICATE;     
            } else {
                reject_code = REJECT_OUT_OF_SEQUENCE;
            }
        } else {

            int actual_payload = n - 9;

            if (actual_payload != pkt.length || actual_payload < 0) {
                reject_code = REJECT_LENGTH_MISMATCH;
            } else {
                unsigned short end_id;
                unsigned char *raw = (unsigned char *)&pkt;

                if (n < 2) {
                    reject_code = REJECT_END_MISSING;
                } else {
                    memcpy(&end_id, raw + (n - 2), sizeof(unsigned short));
                    if (ntohs(end_id) != END_OF_PACKET_ID)
                        reject_code = REJECT_END_MISSING;
                }
            }
        }

        if (reject_code != 0) {
            RejectPacket rej;

            rej.start_id = htons(START_OF_PACKET_ID);
            rej.client_id = pkt.client_id;
            rej.type = htons(TYPE_REJECT);
            rej.reject_sub_code = htons(reject_code);
            rej.received_segment_no = pkt.segment_no;
            rej.end_id = htons(END_OF_PACKET_ID);

            n = sendto(sockfd, &rej, sizeof(rej), 0,
                       (struct sockaddr *) &cli_addr, clilen);
            if (n < 0)
                error("ERROR on sendto (REJECT)");

            printf("Server: sent REJECT 0x%X for segment %d\n",
                   reject_code, pkt.segment_no);
        } else {
            AckPacket ack;

            ack.start_id            = htons(START_OF_PACKET_ID);
            ack.client_id           = pkt.client_id;
            ack.type                = htons(TYPE_ACK);
            ack.received_segment_no = pkt.segment_no;
            ack.end_id              = htons(END_OF_PACKET_ID);

            n = sendto(sockfd, &ack, sizeof(ack), 0,
                       (struct sockaddr *) &cli_addr, clilen);
            if (n < 0)
                error("ERROR on sendto (ACK)");

            expected_segment++;  

            printf("Server: sent ACK for segment %d\n", pkt.segment_no);
        }
    }

    close(sockfd);
    return 0;
}
