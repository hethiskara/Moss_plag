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
} AccessRequestPacket;

typedef struct {
    unsigned short start_id;
    unsigned char  client_id;
    unsigned short type;           
    unsigned char  segment_no;
    unsigned char  length;
    unsigned char  technology;
    unsigned char  subscriber_no[5];
    unsigned short end_id;
} ResponsePacket;

#pragma pack(pop)

struct DBEntry {
    unsigned long subscriber_no; 
    unsigned char technology;
    int paid;                    
};

#define MAX_DB_ENTRIES 100
struct DBEntry database[MAX_DB_ENTRIES];
int db_count = 0;

unsigned long parse_phone_number(const char *str) {
    char temp[20];
    int j = 0;
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] >= '0' && str[i] <= '9') {
            temp[j++] = str[i];
        }
    }
    temp[j] = '\0';
    return strtoul(temp, NULL, 10);
}

void load_database() {
    FILE *fp = fopen("Verification_Database.txt", "r");
    if (!fp) {
        perror("Error opening Verification_Database.txt");
        exit(1);
    }

    char line[100];
    char sub_str[32];
    int tech_in, paid_in;

    printf("Server: Loading database...\n");
    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%s %d %d", sub_str, &tech_in, &paid_in) == 3) {
            database[db_count].subscriber_no = parse_phone_number(sub_str);
            database[db_count].technology = (unsigned char)tech_in;
            database[db_count].paid = paid_in;
            
            printf("  Entry: %lu, Tech: %02X, Paid: %d\n", 
                   database[db_count].subscriber_no, 
                   database[db_count].technology, 
                   database[db_count].paid);
            
            db_count++;
        }
    }
    fclose(fp);
    printf("Server: Database loaded (%d entries).\n", db_count);
}

int main(int argc, char *argv[])
{
    int sockfd, portno, n;
    socklen_t clilen;
    struct sockaddr_in serv_addr, cli_addr;
    AccessRequestPacket req;
    
    if (argc < 2) {
        fprintf(stderr,"ERROR, no port provided\n");
        exit(1);
    }

    load_database();

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) error("ERROR opening socket");

    bzero((char *) &serv_addr, sizeof(serv_addr));
    portno = atoi(argv[1]);
    serv_addr.sin_family      = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port        = htons(portno);

    if (bind(sockfd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0)
        error("ERROR on binding");

    printf("Server: listening on UDP port %d\n", portno);

    clilen = sizeof(cli_addr);

    while (1) {
        n = recvfrom(sockfd, &req, sizeof(req), 0,
                     (struct sockaddr *) &cli_addr, &clilen);
        if (n < 0) error("ERROR on recvfrom");

        /* Basic validation */
        if (ntohs(req.start_id) != START_OF_PACKET_ID ||
            ntohs(req.type) != TYPE_ACCESS_PERMISSION) {
            continue; 
        }

        unsigned long received_sub_no = 0;
        for(int i=0; i<5; i++) {
            received_sub_no = (received_sub_no << 8) | req.subscriber_no[i];
        }

        printf("\nServer: Received Request -> Sub: %lu, Tech: %02X\n", 
               received_sub_no, req.technology);

        unsigned short response_type = TYPE_NOT_EXIST; 
        
        int found = 0;
        for (int i = 0; i < db_count; i++) {
            if (database[i].subscriber_no == received_sub_no) {
                if (database[i].technology == req.technology) {
                    found = 1;
                    if (database[i].paid == 1) {
                        response_type = TYPE_ACCESS_OK;
                    } else {
                        response_type = TYPE_NOT_PAID;
                    }
                } 
                break; 
            }
        }

        ResponsePacket resp;
        resp.start_id   = htons(START_OF_PACKET_ID);
        resp.client_id  = req.client_id;
        resp.type       = htons(response_type);
        resp.segment_no = req.segment_no;
        resp.length     = req.length;
        resp.technology = req.technology;
        
        for(int i=0; i<5; i++) resp.subscriber_no[i] = req.subscriber_no[i];

        resp.end_id     = htons(END_OF_PACKET_ID);

        sendto(sockfd, &resp, sizeof(resp), 0,
               (struct sockaddr *) &cli_addr, clilen);

        printf("Server: Sent Response 0x%X (%s)\n", 
               response_type,
               response_type == TYPE_ACCESS_OK ? "ACCESS_OK" :
               response_type == TYPE_NOT_PAID ? "NOT_PAID" : "NOT_EXIST");
    }
    close(sockfd);
    return 0;
}