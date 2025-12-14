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
#define CLIENT_ID          0xFF

#define TYPE_ACCESS_PERMISSION 0xFFF8
#define TYPE_NOT_PAID          0xFFF9
#define TYPE_NOT_EXIST         0xFFFA
#define TYPE_ACCESS_OK         0xFFFB

#define TECH_2G 0x02
#define TECH_3G 0x03
#define TECH_4G 0x04
#define TECH_5G 0x05

#pragma pack(push,1)

typedef struct {
    unsigned short start_id;
    unsigned char  client_id;
    unsigned short type;
    unsigned char  segment_no;
    unsigned char  length;
    unsigned char  technology;
    unsigned char  subscriber_no[5];
    unsigned short end_id;
} AccessPacket;

#pragma pack(pop)

void pack_subscriber_no(unsigned char *buf, unsigned long num) {
    buf[0] = (num >> 32) & 0xFF; 
    buf[1] = (num >> 24) & 0xFF;
    buf[2] = (num >> 16) & 0xFF;
    buf[3] = (num >> 8)  & 0xFF;
    buf[4] = num & 0xFF;
}

int main(int argc, char *argv[])
{
    int sockfd, portno, n;
    struct sockaddr_in serv_addr;
    struct hostent *server;
    struct timeval tv;

    if (argc < 3) {
       fprintf(stderr,"usage %s hostname port\n", argv[0]);
       exit(0);
    }

    portno = atoi(argv[2]);
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) error("ERROR opening socket");

    server = gethostbyname(argv[1]);
    if (server == NULL) {
        fprintf(stderr,"ERROR, no such host\n");
        exit(0);
    }

    bzero((char *) &serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    bcopy((char *)server->h_addr, (char *)&serv_addr.sin_addr.s_addr, server->h_length);
    serv_addr.sin_port = htons(portno);

    if (connect(sockfd,(struct sockaddr *) &serv_addr,sizeof(serv_addr)) < 0)
        error("ERROR connecting");

    tv.tv_sec  = 3;
    tv.tv_usec = 0;
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0)
        error("ERROR setting socket timeout");

    printf("Client: connected to %s:%d\n", argv[1], portno);

    struct {
        unsigned long sub_no;
        int tech;
        const char *desc;
    } tests[] = {
        {4085546805, TECH_4G, "Valid Paid User"},         
        {4086668821, TECH_3G, "Valid Unpaid User"},       
        {4086808821, TECH_2G, "Valid Paid User"},         
        {4085546805, TECH_2G, "Tech Mismatch (Expect Not Exist)"}, 
        {1112223333, TECH_5G, "Unknown User (Expect Not Exist)"}   
    };

    int num_tests = sizeof(tests) / sizeof(tests[0]);

    for (int i = 0; i < num_tests; i++) {
        AccessPacket req, resp;
        int retries = 0;
        int received = 0;

        req.start_id = htons(START_OF_PACKET_ID);
        req.client_id = CLIENT_ID;
        req.type = htons(TYPE_ACCESS_PERMISSION);
        req.segment_no = (unsigned char)(i + 1);
        req.length = 0xFF; 
        req.technology = (unsigned char)tests[i].tech;
        pack_subscriber_no(req.subscriber_no, tests[i].sub_no);
        req.end_id = htons(END_OF_PACKET_ID);

        printf("\nTest %d: %s (Sub: %lu, Tech: %02X)\n", 
               i+1, tests[i].desc, tests[i].sub_no, tests[i].tech);

        while (retries < 3) {
            n = write(sockfd, &req, sizeof(req));
            if (n < 0) error("ERROR writing to socket");

            printf("  Client: sent request (try %d)\n", retries+1);

            n = read(sockfd, &resp, sizeof(resp));
            if (n < 0) {
                printf("  Client: Timer expired, retrying...\n");
                retries++;
                continue;
            }

            unsigned short resp_type = ntohs(resp.type);
            
            printf("  Client: Received Response 0x%X -> ", resp_type);
            if (resp_type == TYPE_ACCESS_OK) printf("ACCESS PERMITTED\n");
            else if (resp_type == TYPE_NOT_PAID) printf("NOT PAID\n");
            else if (resp_type == TYPE_NOT_EXIST) printf("NOT EXIST\n");
            else printf("UNKNOWN\n");

            received = 1;
            break;
        }

        if (!received) {
            printf("  Client: Server did not respond after 3 tries.\n");
        }
    }

    close(sockfd);
    return 0;
}