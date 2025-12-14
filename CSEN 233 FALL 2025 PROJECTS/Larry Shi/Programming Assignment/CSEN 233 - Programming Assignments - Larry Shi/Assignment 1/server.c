/*
Larry Shi
07700019497
*/
#include "protocol.h"

// Checks if the received data packet is correct or if it falls under one of the error handling cases.
// Returns CORRECT_PACKET if correct or one of the reject sub codes if not.
REJECT_SUB_CODE correct_data_packet(DATA_PACKET *current_data_packet, UINT8 expected_sequence_number)
{
    if (current_data_packet->sequence_number > expected_sequence_number)
    {
        printf("Error %s\n\n", ERROR_OUT_OF_SEQUENCE_MESSAGE);
        return REJECT_OUT_OF_SEQUENCE;
    }
    if (current_data_packet->length != strlen(current_data_packet->payload))
    {
        printf("Error %s\n\n", ERROR_LENGTH_MISMATCH_MESSAGE);
        return REJECT_LENGTH_MISMATCH;
    }
    if (current_data_packet->end_of_packet != END_OF_PACKET)
    {
        printf("Error %s\n\n", ERROR_MISSING_END_IDENTIFIER_MESSAGE);
        return REJECT_END_OF_PACKET_MISSING;
    }
    if (expected_sequence_number > 0 && current_data_packet->sequence_number < expected_sequence_number)
    {
        printf("Error %s\n\n", ERROR_DUPLICATE_PACKET_MESSAGE);
        return REJECT_DUPLICATE_PACKET;
    }
    return CORRECT_PACKET;
}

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
    int send_result = 0;
    int receive_result = 0;
    REJECT_SUB_CODE correct_packet;

    // Initializing client
    SOCKADDR_IN client;
    UINT sockaddr_size = sizeof(client);
    memset(&client, 0, sockaddr_size);

    // Initializing server
    SOCKADDR_IN server;
    memset(&server, 0, sockaddr_size);
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(port);

    // Timeout testing
    bool timeout_test = TRUE;

    // Creating and binding the socket
    SOCKET sock;
    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) == INVALID_SOCKET)
    {
        printf("Error at socket(): %ld\n", WSAGetLastError());
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    if (bind(sock, (const struct sockaddr *)&server, sockaddr_size) == SOCKET_ERROR)
    {
        printf("Error binding socket: %ld\n", WSAGetLastError());
        WSACleanup();
        exit(EXIT_FAILURE);
    }

    // Initializing packets
    DATA_PACKET data_packet = {};
    SIZE_T data_packet_size = sizeof(data_packet);
    ACK_PACKET ack_packet = {};
    SIZE_T ack_packet_size = sizeof(ack_packet);
    REJECT_PACKET reject_packet = {};
    SIZE_T reject_packet_size = sizeof(reject_packet);
    UINT8 expected_sequence_number = 0;

    // Runs until keyboard interrupt
    while (TRUE)
    {
        // Receiving from the client
        memset(&data_packet, 0, data_packet_size);
        receive_result = recvfrom(sock, (char *)&data_packet, data_packet_size, 0, (struct sockaddr *)&client, &sockaddr_size);
        if (receive_result == SOCKET_ERROR)
        {
            printf("Error receiving packet: %ld\n", WSAGetLastError());
            WSACleanup();
            exit(EXIT_FAILURE);
        }

        // Checks to see if the received packet is a correct data packet
        correct_packet = correct_data_packet(&data_packet, expected_sequence_number);
        if (correct_packet == CORRECT_PACKET)
        {
            // Creates and sends ack packet to client
            reset_ack_packet(&ack_packet);
            set_ack_packet(&ack_packet, data_packet.client_id, expected_sequence_number);

            send_result = sendto(sock, (const char *)&ack_packet, ack_packet_size, 0,
                                 (const struct sockaddr *)&client, sockaddr_size);
            if (send_result == SOCKET_ERROR)
            {
                printf("Error sending packet: %ld\n", WSAGetLastError());
                WSACleanup();
                exit(EXIT_FAILURE);
            }
            expected_sequence_number = (expected_sequence_number + 1) % MAX_SEQUENCE_NUMBER;
        }
        else
        {
            // Creates and sends reject packet to client
            reset_reject_packet(&reject_packet);
            set_reject_packet(&reject_packet, data_packet.client_id, correct_packet, data_packet.sequence_number);
            // Testing timeout
            if (data_packet.client_id == TIMEOUT_CLIENT && timeout_test == TRUE)
            {
                printf("Simulating timeout. Sleeping for 9 seconds.\n");
                timeout_test = FALSE;
                Sleep(ACK_TIMER_TIMEOUT_MS*3);
                recvfrom(sock, (char *)&data_packet, data_packet_size, 0,
                         (struct sockaddr *)&client, &sockaddr_size);                
                recvfrom(sock, (char *)&data_packet, data_packet_size, 0,
                         (struct sockaddr *)&client, &sockaddr_size);
                recvfrom(sock, (char *)&data_packet, data_packet_size, 0,
                         (struct sockaddr *)&client, &sockaddr_size);
                printf("Done sleeping, skipping packet.\n\n");
                timeout_test = TRUE;
                continue;
            }
            send_result = sendto(sock, (const char *)&reject_packet, reject_packet_size, 0,
                                 (const struct sockaddr *)&client, sockaddr_size);
            if (send_result == SOCKET_ERROR)
            {
                printf("Error sending packet: %ld\n", WSAGetLastError());
                WSACleanup();
                exit(EXIT_FAILURE);
            }
        }
    }
    closesocket(sock);
    WSACleanup();
    return EXIT_SUCCESS;
}