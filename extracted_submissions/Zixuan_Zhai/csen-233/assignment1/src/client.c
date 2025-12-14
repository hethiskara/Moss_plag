/**
 * client.c
 * COEN 233 Programming Assignment 1
 * UDP Client Implementation with Timeout and Retransmission
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include "protocol.h"

/**
 * Client structure
 */
typedef struct {
    int sockfd;
    uint8_t client_id;
    struct sockaddr_in server_addr;
    struct timeval timeout;
} Client;

/**
 * Initialize client
 */
int client_init(Client *client, uint8_t client_id, const char *server_host, int server_port) {
    client->client_id = client_id;
    
    /* Create UDP socket */
    client->sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (client->sockfd < 0) {
        perror("Socket creation failed");
        return -1;
    }
    
    /* Set timeout for receiving */
    client->timeout.tv_sec = ACK_TIMEOUT_SEC;
    client->timeout.tv_usec = 0;
    if (setsockopt(client->sockfd, SOL_SOCKET, SO_RCVTIMEO, 
                   &client->timeout, sizeof(client->timeout)) < 0) {
        perror("setsockopt failed");
        close(client->sockfd);
        return -1;
    }
    
    /* Setup server address */
    memset(&client->server_addr, 0, sizeof(client->server_addr));
    client->server_addr.sin_family = AF_INET;
    client->server_addr.sin_port = htons(server_port);
    if (inet_pton(AF_INET, server_host, &client->server_addr.sin_addr) <= 0) {
        perror("Invalid address");
        close(client->sockfd);
        return -1;
    }
    
    printf("Client initialized (ID: %d)\n", client_id);
    printf("Server address: %s:%d\n\n", server_host, server_port);
    
    return 0;
}

/**
 * Create payload data for packet
 */
void create_payload(uint8_t segment_no, uint8_t client_id, uint8_t *payload, uint8_t *length) {
    char temp[MAX_PAYLOAD_SIZE];
    int len;
    
    len = snprintf(temp, MAX_PAYLOAD_SIZE, 
                   "This is packet %d from client %d. This is packet %d from client %d. "
                   "This is packet %d from client %d. ", 
                   segment_no, client_id, segment_no, client_id, segment_no, client_id);
    
    if (len > MAX_PAYLOAD_SIZE) {
        len = MAX_PAYLOAD_SIZE;
    }
    
    memcpy(payload, temp, len);
    *length = (uint8_t)len;
}

/**
 * Send packet with retry mechanism
 * Returns: 0 on success (ACK received), -1 on failure
 */
int send_packet_with_retry(Client *client, uint8_t *packet_data, int packet_size, uint8_t segment_no) {
    uint8_t recv_buffer[MAX_PACKET_SIZE];
    int recv_len;
    int retry_count = 0;
    AckPacket ack_packet;
    RejectPacket reject_packet;
    uint16_t packet_type;
    
    while (retry_count <= MAX_RETRIES) {
        /* Send packet */
        if (retry_count == 0) {
            printf("Sending packet %d...\n", segment_no);
        } else {
            printf("Retransmitting packet %d (attempt %d)...\n", segment_no, retry_count + 1);
        }
        
        if (sendto(client->sockfd, packet_data, packet_size, 0,
                   (struct sockaddr*)&client->server_addr, 
                   sizeof(client->server_addr)) < 0) {
            perror("sendto failed");
            return -1;
        }
        
        /* Wait for response */
        recv_len = recvfrom(client->sockfd, recv_buffer, MAX_PACKET_SIZE, 0, NULL, NULL);
        
        if (recv_len < 0) {
            /* Timeout occurred */
            printf("  -> Timeout! ACK not received within %d seconds\n", ACK_TIMEOUT_SEC);
            retry_count++;
            
            if (retry_count > MAX_RETRIES) {
                printf("  -> ERROR: Server does not respond after %d retries\n", MAX_RETRIES);
                return -1;
            }
            continue;
        }
        
        /* Determine packet type */
        if (recv_len >= 5) {
            memcpy(&packet_type, recv_buffer + 3, 2);
            packet_type = ntohs(packet_type);
            
            if (packet_type == ACK_PACKET) {
                /* Parse ACK packet */
                if (parse_ack_packet(recv_buffer, recv_len, &ack_packet) == 0) {
                    printf("  -> Received ACK for segment %d\n", ack_packet.segment_no);
                    return 0;  /* Success */
                }
            } else if (packet_type == REJECT_PACKET) {
                /* Parse REJECT packet */
                if (parse_reject_packet(recv_buffer, recv_len, &reject_packet) == 0) {
                    printf("  -> Received REJECT for segment %d\n", reject_packet.segment_no);
                    printf("     Reason: %s\n", get_reject_reason(reject_packet.reject_subcode));
                    return -1;  /* Error, but don't retry */
                }
            }
        }
        
        retry_count++;
    }
    
    return -1;
}

/**
 * Send 5 correct packets (Phase 1)
 */
void send_correct_packets(Client *client) {
    uint8_t buffer[MAX_PACKET_SIZE];
    uint8_t payload[MAX_PAYLOAD_SIZE];
    uint8_t payload_len;
    int packet_size;
    
    printf("============================================================\n");
    printf("PHASE 1: Sending 5 correct packets\n");
    printf("============================================================\n\n");
    
    for (int seg_no = 1; seg_no <= 5; seg_no++) {
        create_payload(seg_no, client->client_id, payload, &payload_len);
        packet_size = create_data_packet(buffer, client->client_id, seg_no, payload, payload_len);
        
        send_packet_with_retry(client, buffer, packet_size, seg_no);
        printf("\n");
        usleep(500000);  /* 0.5 second delay */
    }
}

/**
 * Send packets with errors (Phase 2)
 */
void send_error_packets(Client *client) {
    uint8_t buffer[MAX_PACKET_SIZE];
    uint8_t payload[MAX_PAYLOAD_SIZE];
    uint8_t payload_len;
    int packet_size;
    
    printf("============================================================\n");
    printf("PHASE 2: Sending packets with errors\n");
    printf("============================================================\n\n");
    
    sleep(2);  /* Pause between phases */
    
    /* Packet 1: Correct packet (segment 6) */
    printf("--- Packet 1: Sending correct packet ---\n");
    create_payload(6, client->client_id, payload, &payload_len);
    packet_size = create_data_packet(buffer, client->client_id, 6, payload, payload_len);
    send_packet_with_retry(client, buffer, packet_size, 6);
    printf("\n");
    usleep(500000);
    
    /* Packet 2: Out of sequence (send segment 8 when expecting 7) */
    printf("--- Packet 2: Simulating out of sequence error ---\n");
    printf("(Sending segment 8 when server expects segment 7)\n");
    create_payload(8, client->client_id, payload, &payload_len);
    packet_size = create_data_packet(buffer, client->client_id, 8, payload, payload_len);
    send_packet_with_retry(client, buffer, packet_size, 8);
    printf("\n");
    usleep(500000);
    
    /* Packet 3: Length mismatch */
    printf("--- Packet 3: Simulating length mismatch error ---\n");
    create_payload(7, client->client_id, payload, &payload_len);
    /* Create packet with wrong length field */
    buffer[0] = (START_OF_PACKET >> 8) & 0xFF;
    buffer[1] = START_OF_PACKET & 0xFF;
    buffer[2] = client->client_id;
    buffer[3] = (DATA_PACKET >> 8) & 0xFF;
    buffer[4] = DATA_PACKET & 0xFF;
    buffer[5] = 7;  /* segment number */
    buffer[6] = 10;  /* WRONG LENGTH - claim 10 bytes */
    memcpy(buffer + 7, payload, payload_len);
    buffer[7 + payload_len] = (END_OF_PACKET >> 8) & 0xFF;
    buffer[7 + payload_len + 1] = END_OF_PACKET & 0xFF;
    packet_size = 7 + payload_len + 2;
    printf("(Setting length field to 10 but payload is %d bytes)\n", payload_len);
    send_packet_with_retry(client, buffer, packet_size, 7);
    printf("\n");
    usleep(500000);
    
    /* Packet 4: End of packet missing/corrupted */
    printf("--- Packet 4: Simulating missing end of packet error ---\n");
    printf("(Corrupting end of packet identifier)\n");
    create_payload(7, client->client_id, payload, &payload_len);
    packet_size = create_data_packet(buffer, client->client_id, 7, payload, payload_len);
    /* Corrupt the end marker */
    buffer[packet_size - 2] = 0xFF;
    buffer[packet_size - 1] = 0xF0;  /* Wrong end marker */
    send_packet_with_retry(client, buffer, packet_size, 7);
    printf("\n");
    usleep(500000);
    
    /* Packet 5: Duplicate packet (resend segment 6) */
    printf("--- Packet 5: Simulating duplicate packet error ---\n");
    printf("(Resending segment 6 which was already acknowledged)\n");
    create_payload(6, client->client_id, payload, &payload_len);
    packet_size = create_data_packet(buffer, client->client_id, 6, payload, payload_len);
    send_packet_with_retry(client, buffer, packet_size, 6);
    printf("\n");
    usleep(500000);
}

/**
 * Optional: Demonstrate timeout scenario
 */
void demonstrate_timeout(Client *client) {
    uint8_t buffer[MAX_PACKET_SIZE];
    uint8_t payload[MAX_PAYLOAD_SIZE];
    uint8_t payload_len;
    int packet_size;
    struct sockaddr_in wrong_server;
    
    printf("============================================================\n");
    printf("OPTIONAL: Demonstrating timeout scenario\n");
    printf("============================================================\n\n");
    
    printf("--- Sending packet to non-existent server ---\n");
    
    /* Save original server address */
    wrong_server = client->server_addr;
    /* Change to wrong port */
    client->server_addr.sin_port = htons(9999);
    
    create_payload(99, client->client_id, payload, &payload_len);
    packet_size = create_data_packet(buffer, client->client_id, 99, payload, payload_len);
    
    send_packet_with_retry(client, buffer, packet_size, 99);
    
    /* Restore original address */
    client->server_addr = wrong_server;
    
    printf("\n");
}

/**
 * Run client
 */
void client_run(Client *client) {
    /* Phase 1: Send 5 correct packets */
    send_correct_packets(client);
    
    /* Phase 2: Send packets with errors */
    send_error_packets(client);
    
    /* Optional: Demonstrate timeout (uncomment to enable) */
    /* demonstrate_timeout(client); */
    
    printf("============================================================\n");
    printf("Client execution completed!\n");
    printf("============================================================\n");
}

/**
 * Cleanup
 */
void client_cleanup(Client *client) {
    close(client->sockfd);
}

/**
 * Main function
 */
int main(int argc, char *argv[]) {
    Client client;
    uint8_t client_id = 1;
    char server_host[256] = DEFAULT_HOST;
    int server_port = DEFAULT_PORT;
    
    /* Parse command line arguments */
    if (argc >= 2) {
        client_id = (uint8_t)atoi(argv[1]);
    }
    if (argc >= 3) {
        strncpy(server_host, argv[2], sizeof(server_host) - 1);
    }
    if (argc >= 4) {
        server_port = atoi(argv[3]);
    }
    
    /* Initialize client */
    if (client_init(&client, client_id, server_host, server_port) < 0) {
        return 1;
    }
    
    /* Run client */
    client_run(&client);
    
    /* Cleanup */
    client_cleanup(&client);
    
    return 0;
}

