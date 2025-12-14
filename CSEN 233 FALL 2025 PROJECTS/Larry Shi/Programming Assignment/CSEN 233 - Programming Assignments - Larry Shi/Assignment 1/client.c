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
    char buffer[MAX_PAYLOAD_LENGTH];
    UINT8 buffer_length;
    char peek_buffer[MAX_PAYLOAD_LENGTH];
    bool response_received = FALSE;
    int send_result = 0;
    int receive_result = 0;
    REJECT_SUB_CODE sub_code = 0;
    // Testing a sequence number larger than MAX_SEQUENCE_NUMBER
    int too_big_sequence_number;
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
    DATA_PACKET data_packet = {};
    SIZE_T data_packet_size = sizeof(data_packet);
    ACK_PACKET ack_packet = {};
    SIZE_T ack_packet_size = sizeof(ack_packet);
    REJECT_PACKET reject_packet = {};
    SIZE_T reject_packet_size = sizeof(reject_packet);
    // Reading the file
    int line_number = 0;
    char *line = (char *)malloc(sizeof(char) * MAX_PAYLOAD_LENGTH);
    while (fgets(line, MAX_PAYLOAD_LENGTH, fp) != NULL)
    {
        // Each packet in input.txt is 3 lines.
        // Line 0 is the client id, line 1 is the sequence number, and line 2 is the payload.
        switch (line_number % PACKET_LINE_NUMBER)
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
            // Getting the payload and payload length.
            memset(buffer, 0, MAX_PAYLOAD_LENGTH);
            strcpy(buffer, line);
            buffer[strcspn(buffer, "\n")] = 0;
            buffer_length = strlen(buffer);
            memset(line, 0, MAX_PAYLOAD_LENGTH);
            break;
        }
        // Sending a packet every 3 lines read.
        if ((line_number % PACKET_LINE_NUMBER) == PACKET_LINE_NUMBER - 1)
        {
            // Error handling cases.
            if (client_id == ERROR_CLIENT)
            {
                if (strcmp(buffer, ERROR_OUT_OF_SEQUENCE_MESSAGE) == 0)
                {
                    printf("Error handling case 1.\n");
                }
                else if (strcmp(buffer, ERROR_LENGTH_MISMATCH_MESSAGE) == 0)
                {
                    printf("Error handling case 2.\n");
                }
                else if (strcmp(buffer, ERROR_MISSING_END_IDENTIFIER_MESSAGE) == 0)
                {
                    printf("Error handling case 3.\n");
                }
                else if (strcmp(buffer, ERROR_DUPLICATE_PACKET_MESSAGE) == 0)
                {
                    printf("Error handling case 4.\n");
                }
            }

            // Testing for timeout
            if (client_id == TIMEOUT_CLIENT)
            {
                printf("Testing timeout.\n");
            }

            // Trying a sequence number larger than MAX_SEQUENCE_NUMBER
            if (client_id == MAX_SEQUENCE_CLIENT)
            {
                too_big_sequence_number = sequence_number + MAX_SEQUENCE_NUMBER;
                printf("Input sequence number: %d.\nExpecting to send and receive sequence number: %d.\n",
                       too_big_sequence_number, sequence_number);
            }
            response_received = FALSE;
            for (ack_timer_resets = 0; ack_timer_resets <= ACK_TIMER_RETRIES && !response_received; ack_timer_resets++)
            {
                if (ack_timer_resets == 0)
                {
                    printf("Sending packet %d.\n", sequence_number);
                    reset_data_packet(&data_packet);
                    set_data_packet(&data_packet, client_id, sequence_number, buffer_length, buffer);
                }
                else
                {
                    printf("Send timed out. Resending attempt %d.\n", ack_timer_resets);
                }

                // Modifying packets to create case 2 and case 3 errors
                if (client_id == ERROR_CLIENT)
                {
                    if (strcmp(buffer, ERROR_LENGTH_MISMATCH_MESSAGE) == 0)
                    {
                        data_packet.length = (data_packet.length + 1) % MAX_PAYLOAD_LENGTH;
                    }
                    else if (strcmp(buffer, ERROR_MISSING_END_IDENTIFIER_MESSAGE) == 0)
                    {
                        data_packet.end_of_packet = 0xFFF0;
                    }
                }

                // Sending to the server
                send_result = sendto(sock, (const char *)&data_packet, data_packet_size, 0,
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

                // Receiving an ack packet
                if (receive_result == ack_packet_size)
                {
                    memset(&ack_packet, 0, ack_packet_size);
                    receive_result = recvfrom(sock, (char *)&ack_packet, ack_packet_size, 0, NULL, NULL);
                    if (receive_result == SOCKET_ERROR)
                    {
                        printf("Error receiving packet: %ld\n", WSAGetLastError());
                        WSACleanup();
                        exit(EXIT_FAILURE);
                    }
                    response_received = TRUE;

                    if (ack_packet.sequence_number == sequence_number)
                    {
                        printf("Received ACK for packet %d.\n\n", sequence_number);
                    }
                    else
                    {
                        printf("Expected ACK for packet %d, received ACK for packet %d.\n\n",
                               sequence_number, ack_packet.sequence_number);
                    }
                    break;
                }

                // Receiving a reject packet
                else if (receive_result == reject_packet_size)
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
                        sub_code = reject_packet.sub_code;
                        printf("Received reject sub code 0x%04X for packet %d.\n", sub_code, sequence_number);
                        switch (sub_code)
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
            }
        }
        line_number++;
    }
    fclose(fp);
    closesocket(sock);
    WSACleanup();
    return EXIT_SUCCESS;
}