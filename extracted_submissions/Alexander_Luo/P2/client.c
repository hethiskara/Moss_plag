#include "helper.h"

int main(int argc, char *argv[])
{
    /* networking variables */
    int sockfd;
    int bytes;
    int srv_port;
    int retry_idx;
    int num_segments;

    struct sockaddr_in srv_addr;
    struct sockaddr_in from_addr;
    unsigned int addr_len = sizeof(struct sockaddr_in);
    struct hostent *host_info = NULL;
    struct timeval timeout;

    /* subscriber fields */
    bool got_reply = false;
    uint8_t client_id = 0;
    uint8_t seg_idx   = 0;
    uint8_t seg_id    = 0;
    uint8_t tech_type = 0;
    uint32_t src_subscriber = 0;

    /* default host/port */
    char *hostname = HOSTNAME;
    srv_port = PORT;

    /* argument check */
    if (argc != 2)
    {
        printf("Usage: input_file\n");
        exit(EXIT_FAILURE);
    }

    /* file I/O */
    char *input_file = argv[1];
    FILE *fp = NULL;
    char *line_buf = NULL;
    size_t line_cap = 0;

    fp = fopen(input_file, "r");
    if (fp == NULL)
    {
        error("Error opening file");
    }

    /* first line: number of subscriber packets to send */
    getline(&line_buf, &line_cap, fp);
    num_segments = atoi(line_buf);
    memset(line_buf, 0, line_cap);

    /* create UDP socket and set timeout for ACK */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
        error("Error: socket");

    timeout.tv_sec  = ACK_TIMER_WAIT_TIME_MS / 1000;
    timeout.tv_usec = (ACK_TIMER_WAIT_TIME_MS % 1000) * 1000;
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof(timeout));

    /* server address setup */
    memset(&srv_addr, 0, sizeof(srv_addr));
    srv_addr.sin_family = AF_INET;

    host_info = gethostbyname((const char *)hostname);
    if (host_info == NULL)
        error("Error: Unknown host");

    bcopy((char *)host_info->h_addr,
          (char *)&srv_addr.sin_addr,
          host_info->h_length);

    srv_addr.sin_port = htons(srv_port);

    /* custom subscriber protocol packet */
    subscriber_packet_t sub_pkt = {};
    size_t sub_pkt_size = sizeof(sub_pkt);
    SUBSCRIBER_PACKET_TYPE sub_status = DEFAULT_VALUE;

    /* send all subscriber requests from file */
    for (seg_idx = 0; seg_idx < num_segments; seg_idx++)
    {
        /* client id */
        getline(&line_buf, &line_cap, fp);
        client_id = (uint8_t)atoi(line_buf);
        memset(line_buf, 0, line_cap);

        /* segment number (modulo group size) */
        getline(&line_buf, &line_cap, fp);
        seg_id = (uint8_t)(atoi(line_buf) % PACKET_GROUP_SIZE);
        memset(line_buf, 0, line_cap);

        /* technology type */
        getline(&line_buf, &line_cap, fp);
        tech_type = (uint8_t)atoi(line_buf);
        memset(line_buf, 0, line_cap);

        /* subscriber number */
        getline(&line_buf, &line_cap, fp);
        src_subscriber = (uint32_t)atoi(line_buf);
        memset(line_buf, 0, line_cap);

        got_reply = false;

        /* initial send + retries on timeout */
        for (retry_idx = 0;
             retry_idx <= ACK_TIMER_RETRY_COUNT && !got_reply;
             retry_idx++)
        {
            if (retry_idx == 0)
            {
                printf("Sending packet: %d\n", seg_id);

                reset_subscriber_packet(&sub_pkt);
                update_subscriber_packet(&sub_pkt,
                                         client_id,
                                         SUB_ACC_PER,
                                         seg_id,
                                         tech_type,
                                         src_subscriber);

            }
            else
            {
                printf("Error:\tACK_TIMER timed out!\nRetrying attempt %d\n",
                       retry_idx);
            }

            /* send subscriber request to server */
            bytes = sendto(sockfd,
                           (const subscriber_packet_t *)&sub_pkt,
                           sub_pkt_size,
                           0,
                           (const struct sockaddr *)&srv_addr,
                           addr_len);
            if (bytes < 0)
                error("Error: Sendto");

            /* receive response (may timeout) */
            reset_subscriber_packet(&sub_pkt);
            bytes = recvfrom(sockfd,
                             &sub_pkt,
                             sub_pkt_size,
                             0,
                             (struct sockaddr *)&from_addr,
                             &addr_len);

            if (bytes == -1 && errno == EAGAIN)
            {
                if (retry_idx == ACK_TIMER_RETRY_COUNT)
                    printf("Server does not respond\n");

                got_reply = false;
                continue;
            }
            else if (bytes < 0)
            {
                error("Error: Recvfrom");
            }

            got_reply = true;
            sub_status = sub_pkt.packet_type;

            /* interpret server result */
            printf("Server responded with subscriber status: 0x%04X\t",
                   sub_status);

            if (sub_status == SUB_NOT_PAID)
                printf("%s\n", SUB_NOT_PAID_MSG);
            else if (sub_status == SUB_NOT_EXIST)
                printf("%s\n", SUB_NOT_EXIST_MSG);
            else if (sub_status == SUB_ACC_OK)
                printf("%s\n", SUB_ACC_OK_MSG);
        }

        printf("\n");
    }

    /* cleanup */
    fclose(fp);
    if (line_buf != NULL)
        free(line_buf);
    close(sockfd);

    return EXIT_SUCCESS;
}
