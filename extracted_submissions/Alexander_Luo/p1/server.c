#include "helper.h"

int main(int argc, char *argv[])
{
    int sockfd;
    int srv_struct_len;
    int bytes;
    int port_no;

    socklen_t cli_struct_len;
    struct sockaddr_in srv_addr;
    struct sockaddr_in cli_addr;

    /* port selection: default or from argv[1] */
    if (argc == 1)
    {
        port_no = PORT;
    }
    else if (argc == 2)
    {
        port_no = atoi(argv[1]);
    }
    else
    {
        fprintf(stderr, "ERROR: invalid arguments (expected 0 or 1 argument for port)\n");
        exit(EXIT_FAILURE);
    }

    /* create UDP socket */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
        error("ERROR: Opening socket");

    /* initialize server address structure */
    srv_struct_len = sizeof(srv_addr);
    bzero(&srv_addr, srv_struct_len);
    srv_addr.sin_family      = AF_INET;
    srv_addr.sin_addr.s_addr = INADDR_ANY;
    srv_addr.sin_port        = htons(port_no);

    /* bind socket to address */
    if (bind(sockfd, (struct sockaddr *)&srv_addr, srv_struct_len) < 0)
        error("ERROR: binding");

    /* initialize client address struct */
    cli_struct_len = sizeof(cli_addr);
    bzero(&cli_addr, cli_struct_len);

    /* protocol packet instances */
    data_packet_t   rx_data      = {};
    size_t          rx_data_size = sizeof(rx_data);

    ack_packet_t    tx_ack       = {};
    size_t          tx_ack_size  = sizeof(tx_ack);

    reject_packet_t tx_rej       = {};
    size_t          tx_rej_size  = sizeof(tx_rej);

    data_packet_t   last_good_pkt = {};   /* for duplicate detection */

    /* sequence tracking state */
    bool    seq_started   = false;
    uint8_t seq_counter   = 0;
    uint16_t pkt_state    = PACKET_OK;

    /* main server loop */
    while (1)
    {
        /* wait for a data packet */
        memset(&rx_data, 0, rx_data_size);
        bytes = recvfrom(sockfd,
                         &rx_data,
                         rx_data_size,
                         0,
                         (struct sockaddr *)&cli_addr,
                         &cli_struct_len);
        if (bytes < 0)
            error("ERROR: recvfrom");

        printf("\nReceived packet!\n");

        /* validate packet and decide on ACK vs REJ */
        pkt_state = check_client_segment(&seq_started,
                                         &seq_counter,
                                         &rx_data,
                                         &last_good_pkt);

        if (pkt_state == PACKET_OK)
        {
            /* sequence tracking for valid packets */
            if (!seq_started)
            {
                seq_started = true;
                /* seq_counter stays at its initial value (0) for segment 0 */
            }
            else
            {
                seq_counter = rx_data.segment_no;
            }

            /* remember this packet for duplicate check */
            memset(&last_good_pkt, 0, rx_data_size);
            memcpy(&last_good_pkt, &rx_data, rx_data_size);

            /* construct ACK response */
            reset_ack_packet(&tx_ack);
            update_ack_packet(&tx_ack, rx_data.client_id, seq_counter);
    
            /* send ACK to client */
            bytes = sendto(sockfd,
                           &tx_ack,
                           tx_ack_size,
                           0,
                           (const struct sockaddr *)&cli_addr,
                           cli_struct_len);
        }
        else
        {
            /* construct REJECT response */
            reset_reject_packet(&tx_rej);
            update_reject_packet(&tx_rej, rx_data.client_id, pkt_state, seq_counter);

            /* send REJECT to client */
            bytes = sendto(sockfd,
                           &tx_rej,
                           tx_rej_size,
                           0,
                           (const struct sockaddr *)&cli_addr,
                           cli_struct_len);
        }

        if (bytes < 0)
            error("ERROR: sendto");

        /* reset sequence tracking after a full group of packets */
        if (seq_started && seq_counter >= (PACKET_GROUP_SIZE - 1))
        {
            seq_counter = 0;
            seq_started = false;
        }
    }

    /* not normally reached */
    close(sockfd);
    return EXIT_SUCCESS;
}
