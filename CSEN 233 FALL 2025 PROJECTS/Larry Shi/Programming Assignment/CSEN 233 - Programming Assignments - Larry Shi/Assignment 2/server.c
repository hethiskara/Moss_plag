/*
Larry Shi
07700019497
*/
#include "protocol.h"

// Checks the received access request packet and verifies if the subscriber is in the database
UINT16 verify_subscriber(VERIFICATION_DATABASE verification_database[], UINT8 database_size, ACCESS_PACKET *request_packet)
{
    for (int i = 0; i < database_size; i++)
    {

        if (verification_database[i].subscriber_number == request_packet->subscriber_number && verification_database[i].technology == request_packet->technology)
        {
            if (verification_database[i].paid)
            {
                return ACCESS_OK_CODE;
            }
            else
            {
                return NOT_PAID_CODE;
            }
        }
    }
    return NOT_EXIST_CODE;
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
    UINT16 response_code;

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

    // Creating the database
    VERIFICATION_DATABASE verification_database[DATABASE_MAX_ENTRIES] = {};
    int database_entries = 0;
    int line_number = 0;
    char *line = (char *)malloc(sizeof(char) * sizeof(MAX_SUBSCRIBER_NUMBER));
    while (fgets(line, MAX_PAYLOAD_LENGTH, fp) != NULL)
    {
        // Each database entry is 3 lines.
        // Line 0 is the subscriber number, line 1 is the technology, and line 2 is the paid status.
        switch (line_number % DATABASE_LINE_NUMBER)
        {
        // Getting the subscriber number
        case 0:
            verification_database[database_entries].subscriber_number = strtoul(line, NULL, 10);
            memset(line, 0, sizeof(MAX_SUBSCRIBER_NUMBER));
            break;
        // Getting the technology type
        case 1:
            verification_database[database_entries].technology = atoi(line);
            memset(line, 0, sizeof(MAX_SUBSCRIBER_NUMBER));
            break;
        // Getting the paid status and incrementing the number of database entries
        case 2:
            verification_database[database_entries].paid = atoi(line);
            memset(line, 0, sizeof(MAX_SUBSCRIBER_NUMBER));
            database_entries++;
            break;
        }
        line_number++;
    }
    fclose(fp);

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
    ACCESS_PACKET response_packet = {};
    SIZE_T access_packet_size = sizeof(response_packet);
    ACCESS_PACKET request_packet = {};
    REJECT_PACKET reject_packet = {};
    SIZE_T reject_packet_size = sizeof(reject_packet);
    UINT8 expected_sequence_number = 0;
    REJECT_SUB_CODE reject_reason = 0;

    // Runs until keyboard interrupt
    while (TRUE)
    {
        // Receiving from the client
        memset(&request_packet, 0, access_packet_size);
        receive_result = recvfrom(sock, (char *)&request_packet, access_packet_size, 0, (struct sockaddr *)&client, &sockaddr_size);
        if (receive_result == SOCKET_ERROR)
        {
            printf("Error receiving packet: %ld\n", WSAGetLastError());
            WSACleanup();
            exit(EXIT_FAILURE);
        }
        if (expected_sequence_number == request_packet.sequence_number &&
            request_packet.length == ACCESS_PAYLOAD_LENGTH && request_packet.end_of_packet == END_OF_PACKET)
        {
            // Checks if the subscriber is in the database
            response_code = verify_subscriber(verification_database, database_entries, &request_packet);
            switch (response_code)
            {
            // Prints has not paid message
            case NOT_PAID_CODE:
                printf("Subscriber %u has not paid.\n\n", request_packet.subscriber_number);
                break;
            // Prints does not exist message
            case NOT_EXIST_CODE:
                printf("Subscriber %u does not exist.\n\n", request_packet.subscriber_number);
                break;
            // Prints access permission granted message
            case ACCESS_OK_CODE:
                printf("Subscriber %u is permitted access.\n\n", request_packet.subscriber_number);
                break;
            }
            // Sends the response packet
            reset_access_packet(&response_packet);
            set_access_packet(&response_packet, request_packet.client_id, response_code, expected_sequence_number,
                              request_packet.technology, request_packet.subscriber_number);

            send_result = sendto(sock, (const char *)&response_packet, access_packet_size, 0,
                                 (const struct sockaddr *)&client, sockaddr_size);
            if (send_result == SOCKET_ERROR)
            {
                printf("Error sending packet: %ld\n", WSAGetLastError());
                WSACleanup();
                exit(EXIT_FAILURE);
            }
            expected_sequence_number = (expected_sequence_number + 1) % MAX_SEQUENCE_NUMBER;
        }
        // Some error exists in the packet
        else
        {
            // Packet is out of sequence
            if (request_packet.sequence_number > expected_sequence_number)
            {
                printf("Error %s\n", ERROR_OUT_OF_SEQUENCE_MESSAGE);
                reject_reason = REJECT_OUT_OF_SEQUENCE;
            }
            // Packet has a length mismatch
            else if (request_packet.length != ACCESS_PAYLOAD_LENGTH)
            {
                printf("Error %s\n", ERROR_LENGTH_MISMATCH_MESSAGE);
                reject_reason = REJECT_LENGTH_MISMATCH;
            }
            // Packet has a missing end of packet identifier
            else if (request_packet.end_of_packet != END_OF_PACKET)
            {
                printf("Error %s\n", ERROR_MISSING_END_IDENTIFIER_MESSAGE);
                reject_reason = REJECT_END_OF_PACKET_MISSING;
            }
            // Packet is a duplicate
            else if (request_packet.sequence_number < expected_sequence_number)
            {
                printf("Error %s\n", ERROR_DUPLICATE_PACKET_MESSAGE);
                reject_reason = REJECT_DUPLICATE_PACKET;
            }

            // Creating and sending the reject packet
            reset_reject_packet(&reject_packet);
            set_reject_packet(&reject_packet, request_packet.client_id, reject_reason, request_packet.sequence_number);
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