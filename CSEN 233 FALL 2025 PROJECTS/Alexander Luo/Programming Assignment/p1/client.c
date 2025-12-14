#include "helper.h"

int main(int argc, char *argv[])
{
    int sockfd;
    int bytes;
    int server_port;
    int retry;
    int total_segments;

    struct sockaddr_in server_addr, from_addr;
    unsigned int addrlen = sizeof(struct sockaddr_in);
    struct hostent *hostptr = NULL;

    char payload[PACKET_DATA_PAYLOAD_SIZE];
    uint8_t peek_buf[1];
    bool got_reply = false;
    struct timeval timeout;

    uint8_t client_id_val;
    uint8_t seg_idx = 0;
    uint8_t data_len;
    uint8_t seg_id;

    /* default host/port */
    char *host = HOSTNAME;
    server_port = PORT;

    if (argc != 2)
    {
        printf("Usage: input_file\n");
        exit(EXIT_FAILURE);
    }

    /* file input variables */
    char *input_path = argv[1];
    FILE *infile = NULL;
    char *file_line = NULL;
    size_t line_capacity = 0;

    /* open input file */
    infile = fopen(input_path, "r");
    if (infile == NULL)
    {
        error("Error opening file");
    }

    /* first line is number of segments */
    getline(&file_line, &line_capacity, infile);
    total_segments = atoi(file_line);
    memset(file_line, 0, line_capacity);

    /* create UDP socket */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
        error("Error: socket");

    timeout.tv_sec = ACK_TIMER_WAIT_TIME_MS / 1000;
    timeout.tv_usec = (ACK_TIMER_WAIT_TIME_MS % 1000) * 1000;
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof(timeout));

    /* server address setup */
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;

    hostptr = gethostbyname((const char *)host);
    if (hostptr == NULL)
        error("Error: Unknown host");

    bcopy((char *)hostptr->h_addr,
          (char *)&server_addr.sin_addr,
          hostptr->h_length);

    server_addr.sin_port = htons(server_port);

    /* protocol packets */
    data_packet_t   data_pkt   = {};
    size_t          data_pkt_sz   = sizeof(data_pkt);
    ack_packet_t    ack_pkt    = {};
    size_t          ack_pkt_sz    = sizeof(ack_pkt);
    reject_packet_t rej_pkt    = {};
    size_t          rej_pkt_sz    = sizeof(rej_pkt);

    for (seg_idx = 0; seg_idx < total_segments; seg_idx++)
    {
        /* client id */
        getline(&file_line, &line_capacity, infile);
        client_id_val = (uint8_t)atoi(file_line);
        memset(file_line, 0, line_capacity);

        /* segment number (mod group size) */
        getline(&file_line, &line_capacity, infile);
        seg_id = (uint8_t)(atoi(file_line) % PACKET_GROUP_SIZE);
        memset(file_line, 0, line_capacity);

        /* payload */
        getline(&file_line, &line_capacity, infile);
        memset(payload, 0, PACKET_DATA_PAYLOAD_SIZE);
        strcpy(payload, file_line);
        payload[strcspn(payload, "\n")] = '\0';
        data_len = (uint8_t)strlen(payload);
        memset(file_line, 0, line_capacity);

        /* print which error case we are testing, if any */
        if (client_id_val == 100)
        {
            if (strcmp(payload, ERR_OOS_MSG) == 0)
            {
                printf("Error handling: Case 1: Out of Sequence segment number\n");
            }
            else if (strcmp(payload, ERR_LEN_MSG) == 0)
            {
                printf("Error handling: Case 2: Length Mismatch\n");
            }
            else if (strcmp(payload, ERR_END_MSG) == 0)
            {
                printf("Error handling: Case 3: End of Packet Missing\n");
            }
            else if (strcmp(payload, ERR_DUP_MSG) == 0)
            {
                printf("Error handling: Case 4: Duplicate Packet check done by comparing sequence number as specified in instruction\n");
            }
        }

        got_reply = false;

        /* initial send + up to ACK_TIMER_RETRY_COUNT retries */
        for (retry = 0; retry <= ACK_TIMER_RETRY_COUNT && !got_reply; retry++)
        {
            if (retry == 0)
            {
                printf("Sending packet: %d\n", seg_id);

                reset_data_packet(&data_pkt);
                update_data_packet(&data_pkt, client_id_val, seg_id, data_len, payload);

            }
            else
            {
                printf("Error:\tACK_TIMER timed out!\nRetrying attempt %d\n", retry);
            }

            /* apply error variations for the error client id */
            if (client_id_val == 100)
            {
                if (strcmp(payload, ERR_LEN_MSG) == 0)
                {
                    /* Case 2: incorrect length field */
                    data_pkt.length = (data_pkt.length + 1) % PACKET_DATA_PAYLOAD_SIZE;
                }
                if (strcmp(payload, ERR_END_MSG) == 0)
                {
                    /* Case 3: missing/incorrect end-of-packet marker */
                    data_pkt.end_packet = 0xFFF0;
                }
            }

            /* send packet */
            bytes = sendto(sockfd,
                           (const data_packet_t *)&data_pkt,
                           data_pkt_sz,
                           0,
                           (const struct sockaddr *)&server_addr,
                           addrlen);
            if (bytes < 0)
                error("Error: Sendto");

            bzero(peek_buf, sizeof(peek_buf));
            bytes = recvfrom(sockfd,
                             peek_buf,
                             sizeof(peek_buf),
                             MSG_PEEK | MSG_TRUNC,
                             (struct sockaddr *)&from_addr,
                             &addrlen);

            if (bytes == -1 && errno == EAGAIN)
            {
                if (retry == ACK_TIMER_RETRY_COUNT)
                {
                    printf("Server does not respond\n");
                }
                got_reply = false;
                continue;
            }
            else if (bytes < 0)
            {
                error("Error: peek Recvfrom");
            }

            /* classify response by size */
            if ((size_t)bytes == ack_pkt_sz)
            {
                memset(&ack_pkt, 0, ack_pkt_sz);
                bytes = recvfrom(sockfd,
                                 &ack_pkt,
                                 ack_pkt_sz,
                                 0,
                                 (struct sockaddr *)&from_addr,
                                 &addrlen);
                if (bytes < 0)
                    error("Error: recvfrom");

                got_reply = true;

                if (ack_pkt.received_segment_no == seg_id)
                    printf("Received matching ACK segment number %d\n", seg_id);
                else
                    printf("Received MISMATCHING ACK segment number %d\n", ack_pkt.received_segment_no);

                break;
            }
            else if ((size_t)bytes == rej_pkt_sz)
            {
                memset(&rej_pkt, 0, rej_pkt_sz);
                bytes = recvfrom(sockfd,
                                 &rej_pkt,
                                 rej_pkt_sz,
                                 0,
                                 (struct sockaddr *)&from_addr,
                                 &addrlen);
                if (bytes < 0)
                    error("Error: recvfrom");

                got_reply = true;

                printf("Reject sub code: 0x%04X\n", rej_pkt.sub_code);
                /* move to next segment after a reject */
                break;
            }
            else
            {
                /* unknown packet size/type */
                char errString[128];
                snprintf(errString, sizeof(errString),
                         "Error: Invalid packet size/type received: %d\n", bytes);
                error(errString);
            }
        }

        printf("\n");
    }

    /* cleanup */
    fclose(infile);
    if (file_line != NULL)
        free(file_line);
    close(sockfd);

    return EXIT_SUCCESS;
}
