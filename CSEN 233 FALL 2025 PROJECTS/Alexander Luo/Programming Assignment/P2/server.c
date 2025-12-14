#include "helper.h"

uint8_t load_verification_db(verification_database_t db[], char *db_path)
{
    FILE   *fptr = NULL;
    char   *line_buf = NULL;
    size_t buf_cap = 0;
    uint8_t num_entries = 0;

    /* open database file */
    fptr = fopen(db_path, "r");
    if (fptr == NULL)
    {
        error("Error opening file");
    }

    /* first line: number of records */
    getline(&line_buf, &buf_cap, fptr);
    num_entries = (uint8_t)atoi(line_buf);
    memset(line_buf, 0, buf_cap);

    /* sanity check on size */
    if (num_entries > VERIFICATION_DATABASE_SIZE)
        error("ERROR: Database size exceeds maximum size\n");

    /* read each record */
    for (int idx = 0; idx < num_entries; idx++)
    {
        /* subscriber number */
        getline(&line_buf, &buf_cap, fptr);
        db[idx].src_sub_no = (uint32_t)atoi(line_buf);
        memset(line_buf, 0, buf_cap);

        /* technology (2G–5G) */
        getline(&line_buf, &buf_cap, fptr);
        db[idx].technology = (SUBSCRIBER_TECHNOLOGY)atoi(line_buf);
        memset(line_buf, 0, buf_cap);

        /* payment status (paid/unpaid) */
        getline(&line_buf, &buf_cap, fptr);
        db[idx].paid = (bool)atoi(line_buf);
        memset(line_buf, 0, buf_cap);
    }

    /* cleanup */
    fclose(fptr);
    if (line_buf != NULL)
        free(line_buf);

    return num_entries;
}

int main(int argc, char *argv[])
{
    /* networking variables */
    int sockfd;
    int addr_len;
    int nbytes;
    int port_num;
    socklen_t cli_len;

    struct sockaddr_in srv_addr;
    struct sockaddr_in cli_addr;

    char *db_filename;

    /* argument parsing:
     *  - no args: default port + default db file
     *  - 1 arg : port only, db file unchanged from original behavior
     *  - 2 args: port + db file
     */
    if (argc == 1)
    {
        port_num   = PORT;
        db_filename = "./database.txt";
    }
    else if (argc == 2)
    {
        port_num = atoi(argv[1]);
        /* db_filename intentionally not set here to preserve original behavior */
    }
    else if (argc == 3)
    {
        port_num   = atoi(argv[1]);
        db_filename = argv[2];
    }
    else
    {
        fprintf(stderr, "ERROR: no port & verification_database-filename provided\n");
        exit(EXIT_FAILURE);
    }

    /* create UDP socket */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
        error("ERROR: Opening socket");

    /* prepare server address struct */
    addr_len = sizeof(srv_addr);
    bzero(&srv_addr, addr_len);
    srv_addr.sin_family      = AF_INET;
    srv_addr.sin_addr.s_addr = INADDR_ANY;
    srv_addr.sin_port        = htons(port_num);

    /* bind socket */
    if (bind(sockfd, (struct sockaddr *)&srv_addr, addr_len) < 0)
        error("ERROR: binding");

    /* initialize client address struct */
    cli_len = sizeof(cli_addr);
    bzero(&cli_addr, cli_len);

    /* verification database initialization */
    verification_database_t db[VERIFICATION_DATABASE_SIZE] = {};
    uint8_t db_count = load_verification_db(db, db_filename);

#ifdef PRINT_DATABASE
    /* optional: dump database contents */
    print_verification_database(db, db_count);
#endif

    /* custom protocol packet state */
    subscriber_packet_t sub_pkt = {};
    uint8_t sub_pkt_size        = sizeof(sub_pkt);
    SUBSCRIBER_PACKET_TYPE sub_result = DEFAULT_VALUE;

    /* main server loop */
    while (1)
    {
        /* receive subscriber access request */
        memset(&sub_pkt, DEFAULT_VALUE, sub_pkt_size);
        nbytes = recvfrom(sockfd,
                          &sub_pkt,
                          sub_pkt_size,
                          0,
                          (struct sockaddr *)&cli_addr,
                          &cli_len);
        if (nbytes < 0)
            error("ERROR: recvfrom");

        printf("\nReceived subscriber packet!\n");

        /* look up subscriber in database */
        sub_result = verify_subscriber(db, db_count, &sub_pkt);

        printf("Responding with Subscriber status: 0x%04X\t", sub_result);
        if (sub_result == SUB_NOT_PAID)
            printf("%s\n", SUB_NOT_PAID_MSG);
        else if (sub_result == SUB_NOT_EXIST)
            printf("%s\n", SUB_NOT_EXIST_MSG);
        else if (sub_result == SUB_ACC_OK)
            printf("%s\n", SUB_ACC_OK_MSG);

        /* set packet_type to response code */
        sub_pkt.packet_type = sub_result;

        /* send response back to client */
        nbytes = sendto(sockfd,
                        &sub_pkt,
                        sub_pkt_size,
                        0,
                        (const struct sockaddr *)&cli_addr,
                        cli_len);
        if (nbytes < 0)
            error("ERROR: sendto");
    }

    close(sockfd);
    return EXIT_SUCCESS;
}
