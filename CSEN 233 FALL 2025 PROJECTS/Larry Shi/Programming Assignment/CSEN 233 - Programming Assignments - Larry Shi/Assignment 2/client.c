/*
Larry Shi
07700019497
*/
#include "protocol.h"

int main(int argc, char *argv[])
{

    // Initializing Windows Socket DLL
    WSADATA wsadata;
    if (WSAStartup(MAKEWORD(2, 2), &wsadata) != 0)
    {
        perror("WSA Startup Failed");
        exit(EXIT_FAILURE);
    }
    int port = DEFAULT_PORT;
    char *host = DEFAULT_HOST_NAME;

    int ack_timer_resets = 0;

    // Setting client information
    HOSTENT *host_info;
    UINT8 client_id = 0;
    UINT sequence_number = 0;
    UINT8 technology = 0;
    UINT32 subscriber_number = 0;
    bool response_received = FALSE;
    int send_result = 0;
    int receive_result = 0;
    UINT16 receive_code = 0;
    char peek_buffer[MAX_PAYLOAD_LENGTH];

    // Ensures that exactly one file name is input
    if (argc != 2)
    {
        perror("Usage: Input a file name.\n");
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    // Opening the file
    char *file = argv[1];
    FILE *fp;
    if ((fp = fopen(file, "r")) == NULL)
    {
        perror("Error opening file.");
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    // Creating the socket
    SOCKET sock;
    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) == INVALID_SOCKET)
    {
        printf("Error at socket(): %ld\n", WSAGetLastError());
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    // Setting the ack timer timeout
    DWORD ack_timer_timeout = ACK_TIMER_TIMEOUT_MS;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char *)&ack_timer_timeout, sizeof(ack_timer_timeout));
    // Setting server information
    SOCKADDR_IN server;
    UINT server_length = sizeof(server);
    server.sin_family = AF_INET;
    if ((host_info = gethostbyname((const char *)host)) == 0)
    {
        printf("Error getting host: %ld\n", WSAGetLastError());
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    memmove(&server.sin_addr, host_info->h_addr, host_info->h_length);
    server.sin_port = htons(port);
    // Initializing packets
    ACCESS_PACKET request_packet = {};
    SIZE_T access_packet_size = sizeof(request_packet);
    ACCESS_PACKET response_packet = {};
    REJECT_PACKET reject_packet = {};
    SIZE_T reject_packet_size = sizeof(reject_packet);

    // Reading the file
    int line_number = 0;
    char *line = (char *)malloc(sizeof(char) * MAX_PAYLOAD_LENGTH);
    while (fgets(line, MAX_PAYLOAD_LENGTH, fp) != NULL)
    {
        // Each packet in input.txt is 4 lines.
        // Line 0 is the client id, line 1 is the sequence number,
        // line 2 is the technology, and line 3 is the subscriber number.
        switch (line_number % ACCESS_PACKET_LINE_NUMBER)
        {
        case 0:
            // Getting the client id.
            client_id = atoi(line);
            memset(line, 0, MAX_PAYLOAD_LENGTH);
            break;
        case 1:
            // Getting the sequence number.
            sequence_number = atoi(line) % MAX_SEQUENCE_NUMBER;
            memset(line, 0, MAX_PAYLOAD_LENGTH);
            break;
        case 2:
            // Getting the technology type.
            technology = atoi(line);
            memset(line, 0, MAX_PAYLOAD_LENGTH);
            break;
        case 3:
            // Getting the subscriber number.
            subscriber_number = strtoul(line, NULL, 10);
            memset(line, 0, MAX_PAYLOAD_LENGTH);
        }
        // Sending a packet every 4 lines read.
        if ((line_number % ACCESS_PACKET_LINE_NUMBER) == ACCESS_PACKET_LINE_NUMBER - 1)
        {

            response_received = FALSE;
            for (ack_timer_resets = 0; ack_timer_resets <= ACK_TIMER_RETRIES && !response_received; ack_timer_resets++)
            {
                if (ack_timer_resets == 0)
                {
                    printf("Sending packet %d.\n", sequence_number);
                    reset_access_packet(&request_packet);
                    set_access_packet(&request_packet, client_id, ACCESS_PER_CODE, sequence_number, technology, subscriber_number);
                }
                else
                {
                    printf("Send timed out. Resending attempt %d.\n", ack_timer_resets);
                }

                // Sending to the server
                send_result = sendto(sock, (const char *)&request_packet, access_packet_size, 0,
                                     (const struct sockaddr *)&server, server_length);
                if (send_result == SOCKET_ERROR)
                {
                    printf("Error sending packet: %ld\n", WSAGetLastError());
                    WSACleanup();
                    exit(EXIT_FAILURE);
                }

                // Receiving from the server

                memset(peek_buffer, 0, sizeof(peek_buffer));
                receive_result = recvfrom(sock, (char *)&peek_buffer, sizeof(peek_buffer), MSG_PEEK, NULL, NULL);
                if (receive_result == SOCKET_ERROR && WSAGetLastError() == WSAETIMEDOUT)
                {
                    if (ack_timer_resets == ACK_TIMER_RETRIES)
                    {
                        printf("Server does not respond. Closing socket.\n\n");
                        response_received = FALSE;
                        WSACleanup();
                        exit(EXIT_FAILURE);
                    }
                }
                else if (receive_result == SOCKET_ERROR)
                {
                    printf("Error receiving packet: %ld\n", WSAGetLastError());
                    WSACleanup();
                    exit(EXIT_FAILURE);
                }

                // Receiving a reject packet
                if (receive_result == reject_packet_size)
                {
                    memset(&reject_packet, 0, reject_packet_size);
                    receive_result = recvfrom(sock, (char *)&reject_packet, reject_packet_size, 0, NULL, NULL);
                    if (receive_result == SOCKET_ERROR)
                    {
                        printf("Error receiving packet: %ld\n", WSAGetLastError());
                        WSACleanup();
                        exit(EXIT_FAILURE);
                    }
                    response_received = TRUE;

                    if (reject_packet.sequence_number == sequence_number)
                    {
                        printf("Received reject sub code 0x%04X for packet %d.\n", reject_packet.sub_code, sequence_number);
                        switch (reject_packet.sub_code)
                        {
                        case REJECT_OUT_OF_SEQUENCE:
                            printf("Error %s\n\n", ERROR_OUT_OF_SEQUENCE_MESSAGE);
                            break;

                        case REJECT_LENGTH_MISMATCH:
                            printf("Error %s\n\n", ERROR_LENGTH_MISMATCH_MESSAGE);
                            break;

                        case REJECT_END_OF_PACKET_MISSING:
                            printf("Error %s\n\n", ERROR_MISSING_END_IDENTIFIER_MESSAGE);
                            break;

                        case REJECT_DUPLICATE_PACKET:
                            printf("Error %s\n\n", ERROR_DUPLICATE_PACKET_MESSAGE);
                            break;
                        }
                    }
                    else
                    {
                        printf("Expected reject for packet %d, received reject for packet %d.\n\n",
                               sequence_number, reject_packet.sequence_number);
                    }
                    break;
                }
                else
                {
                    memset(&response_packet, 0, access_packet_size);
                    receive_result = recvfrom(sock, (char *)&response_packet, access_packet_size, 0, NULL, NULL);
                    if (receive_result == SOCKET_ERROR)
                    {
                        printf("Error receiving packet: %ld\n", WSAGetLastError());
                        WSACleanup();
                        exit(EXIT_FAILURE);
                    }
                    response_received = TRUE;
                    receive_code = response_packet.access_code;
                    switch (receive_code)
                    {
                    // Receiving a has not paid packet
                    case NOT_PAID_CODE:
                        if (response_packet.sequence_number == sequence_number)
                        {
                            printf("Received response for packet %d.\n", sequence_number);
                            printf("0x%04X: Subscriber %u, using technology %dG, has not paid. \n\n",
                                   receive_code, subscriber_number, technology);
                        }
                        else
                        {
                            printf("Expected response for packet %d, received response for packet %d.\n\n",
                                   sequence_number, response_packet.sequence_number);
                        }
                        break;
                    // Receiving a does not exist packet
                    case NOT_EXIST_CODE:
                        if (response_packet.sequence_number == sequence_number)
                        {
                            printf("Received response for packet %d.\n", sequence_number);
                            printf("0x%04X: Subscriber %u, using technology %dG, does not exist. \n\n",
                                   receive_code, subscriber_number, technology);
                        }
                        else
                        {
                            printf("Expected response for packet %d, received response for packet %d.\n\n",
                                   sequence_number, response_packet.sequence_number);
                        }
                        break;
                    // Receiving an access permission granted packet
                    case ACCESS_OK_CODE:
                        if (response_packet.sequence_number == sequence_number)
                        {
                            printf("Received response for packet %d.\n", sequence_number);
                            printf("0x%04X: Subscriber %u, using technology %dG, is permitted access. \n\n",
                                   receive_code, subscriber_number, technology);
                        }
                        else
                        {
                            printf("Expected response for packet %d, received response for packet %d.\n\n",
                                   sequence_number, response_packet.sequence_number);
                        }
                        break;
                    }
                }
            }
        }
        line_number++;
    }
    fclose(fp);
    closesocket(sock);
    WSACleanup();
    return EXIT_SUCCESS;
}
