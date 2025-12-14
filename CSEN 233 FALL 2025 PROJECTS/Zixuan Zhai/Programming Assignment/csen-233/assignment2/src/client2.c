/**
 * client2.c
 * COEN 233 Programming Assignment 2
 * Access Permission Request Client
 * 访问权限请求客户端
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include "protocol2.h"

/**
 * Client structure
 * 客户端结构
 */
typedef struct {
    int sockfd;                      // UDP socket
    uint8_t client_id;               // 客户端ID
    struct sockaddr_in server_addr;  // 服务器地址
    struct timeval timeout;          // 超时设置
} Client;

/**
 * Initialize client
 * 初始化客户端
 */
int client_init(Client *client, uint8_t client_id, const char *server_host, int server_port) {
    client->client_id = client_id;
    
    /* Create UDP socket - 创建UDP socket */
    client->sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (client->sockfd < 0) {
        perror("Socket creation failed");
        return -1;
    }
    
    /* Set timeout for receiving - 设置接收超时 */
    client->timeout.tv_sec = ACK_TIMEOUT_SEC;
    client->timeout.tv_usec = 0;
    if (setsockopt(client->sockfd, SOL_SOCKET, SO_RCVTIMEO,
                   &client->timeout, sizeof(client->timeout)) < 0) {
        perror("setsockopt failed");
        close(client->sockfd);
        return -1;
    }
    
    /* Setup server address - 设置服务器地址 */
    memset(&client->server_addr, 0, sizeof(client->server_addr));
    client->server_addr.sin_family = AF_INET;
    client->server_addr.sin_port = htons(server_port);
    if (inet_pton(AF_INET, server_host, &client->server_addr.sin_addr) <= 0) {
        perror("Invalid address");
        close(client->sockfd);
        return -1;
    }
    
    printf("════════════════════════════════════════════════════\n");
    printf("  Access Permission Request Client\n");
    printf("════════════════════════════════════════════════════\n");
    printf("Client ID:       %d\n", client_id);
    printf("Server Address:  %s:%d\n\n", server_host, server_port);
    fflush(stdout);
    
    return 0;
}

/**
 * Send access permission request with retry
 * 发送访问权限请求（带重试机制）
 * 
 * @return 0=成功, -1=失败
 */
int send_access_request_with_retry(Client *client, const char *phone_number,
                                   uint8_t technology, uint8_t segment_no) {
    uint8_t request_buffer[ACC_PER_PACKET_SIZE];
    uint8_t response_buffer[ACC_PER_PACKET_SIZE];
    AccessPermissionPacket response;
    uint64_t subscriber_no;
    int request_len, recv_len;
    int retry_count = 0;
    char phone_str[32];
    
    /* Parse phone number - 解析电话号码 */
    subscriber_no = parse_subscriber_number(phone_number);
    format_subscriber_number(subscriber_no, phone_str, sizeof(phone_str));
    
    /* Create request packet - 创建请求包 */
    request_len = create_access_permission_packet(
        request_buffer,
        client->client_id,
        ACC_PER_PACKET,
        segment_no,
        technology,
        subscriber_no
    );
    
    printf("────────────────────────────────────────────────────\n");
    printf("Sending Access Permission Request:\n");
    printf("  Subscriber:      %s\n", phone_str);
    printf("  Technology:      %s (%02X)\n", 
           get_technology_string(technology), technology);
    printf("  Segment No:      %d\n", segment_no);
    fflush(stdout);
    
    /* Send with retry mechanism - 发送并重试 */
    while (retry_count <= MAX_RETRIES) {
        /* Send request - 发送请求 */
        if (retry_count == 0) {
            printf("  Action:          Sending request...\n");
        } else {
            printf("  Action:          Retrying (attempt %d)...\n", retry_count + 1);
        }
        fflush(stdout);
        
        if (sendto(client->sockfd, request_buffer, request_len, 0,
                   (struct sockaddr*)&client->server_addr,
                   sizeof(client->server_addr)) < 0) {
            perror("sendto failed");
            return -1;
        }
        
        /* Wait for response - 等待响应 */
        recv_len = recvfrom(client->sockfd, response_buffer, sizeof(response_buffer),
                           0, NULL, NULL);
        
        if (recv_len < 0) {
            /* Timeout occurred - 超时 */
            printf("  Status:          Timeout! No response within %d seconds\n", 
                   ACK_TIMEOUT_SEC);
            fflush(stdout);
            retry_count++;
            
            if (retry_count > MAX_RETRIES) {
                printf("  Result:          Server does not respond after %d retries ✗\n",
                       MAX_RETRIES);
                printf("────────────────────────────────────────────────────\n\n");
                fflush(stdout);
                return -1;
            }
            continue;
        }
        
        /* Parse response - 解析响应 */
        if (parse_access_permission_packet(response_buffer, recv_len, &response) == 0) {
            printf("  Response Type:   %s (0x%04X)\n",
                   get_packet_type_string(response.packet_type),
                   response.packet_type);
            
            /* Interpret response - 解释响应 */
            switch (response.packet_type) {
                case ACC_OK_PACKET:
                    printf("  Result:          ✓ ACCESS GRANTED - Network access permitted\n");
                    break;
                    
                case NOT_PAID_PACKET:
                    printf("  Result:          ✗ ACCESS DENIED - Subscriber has not paid\n");
                    break;
                    
                case NOT_EXIST_PACKET:
                    printf("  Result:          ✗ ACCESS DENIED - Subscriber not found or technology mismatch\n");
                    break;
                    
                default:
                    printf("  Result:          Unknown response type\n");
                    break;
            }
            
            printf("────────────────────────────────────────────────────\n\n");
            fflush(stdout);
            return 0;  // Success
        }
        
        retry_count++;
    }
    
    return -1;
}

/**
 * Run test scenarios
 * 运行测试场景
 */
void run_test_scenarios(Client *client) {
    uint8_t segment_no = 1;
    
    printf("════════════════════════════════════════════════════\n");
    printf("  TEST SCENARIO 1: Valid Subscriber (Paid)\n");
    printf("════════════════════════════════════════════════════\n\n");
    send_access_request_with_retry(client, "408-554-6805", TECHNOLOGY_4G, segment_no++);
    sleep(1);
    
    printf("════════════════════════════════════════════════════\n");
    printf("  TEST SCENARIO 2: Valid Subscriber (Not Paid)\n");
    printf("════════════════════════════════════════════════════\n\n");
    send_access_request_with_retry(client, "408-666-8821", TECHNOLOGY_3G, segment_no++);
    sleep(1);
    
    printf("════════════════════════════════════════════════════\n");
    printf("  TEST SCENARIO 3: Subscriber Not in Database\n");
    printf("════════════════════════════════════════════════════\n\n");
    send_access_request_with_retry(client, "408-000-0000", TECHNOLOGY_4G, segment_no++);
    sleep(1);
    
    printf("════════════════════════════════════════════════════\n");
    printf("  TEST SCENARIO 4: Technology Mismatch\n");
    printf("════════════════════════════════════════════════════\n\n");
    send_access_request_with_retry(client, "408-554-6805", TECHNOLOGY_5G, segment_no++);
    sleep(1);
    
    printf("════════════════════════════════════════════════════\n");
    printf("  TEST SCENARIO 5: Another Valid Request (2G Paid)\n");
    printf("════════════════════════════════════════════════════\n\n");
    send_access_request_with_retry(client, "408-680-8821", TECHNOLOGY_2G, segment_no++);
    sleep(1);
    
    printf("════════════════════════════════════════════════════\n");
    printf("  TEST SCENARIO 6: 5G Subscriber (Paid)\n");
    printf("════════════════════════════════════════════════════\n\n");
    send_access_request_with_retry(client, "408-123-4567", TECHNOLOGY_5G, segment_no++);
    sleep(1);
    
    printf("════════════════════════════════════════════════════\n");
    printf("  All Test Scenarios Completed\n");
    printf("════════════════════════════════════════════════════\n\n");
}

/**
 * Cleanup
 * 清理
 */
void client_cleanup(Client *client) {
    close(client->sockfd);
}

/**
 * Main function
 * 主函数
 */
int main(int argc, char *argv[]) {
    Client client;
    uint8_t client_id = 1;
    char server_host[256] = DEFAULT_HOST;
    int server_port = DEFAULT_PORT;
    
    /* Parse command line arguments - 解析命令行参数 */
    if (argc >= 2) {
        client_id = (uint8_t)atoi(argv[1]);
    }
    if (argc >= 3) {
        strncpy(server_host, argv[2], sizeof(server_host) - 1);
    }
    if (argc >= 4) {
        server_port = atoi(argv[3]);
    }
    
    /* Initialize client - 初始化客户端 */
    if (client_init(&client, client_id, server_host, server_port) < 0) {
        return 1;
    }
    
    /* Run test scenarios - 运行测试场景 */
    run_test_scenarios(&client);
    
    /* Cleanup - 清理 */
    client_cleanup(&client);
    
    return 0;
}

