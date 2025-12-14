/**
 * server2.c
 * COEN 233 Programming Assignment 2
 * Access Permission Verification Server
 * 访问权限验证服务器
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "protocol2.h"

/**
 * Server structure
 * 服务器结构
 */
typedef struct {
    int sockfd;                      // UDP socket
    struct sockaddr_in server_addr;  // 服务器地址
    VerificationDatabase database;   // 验证数据库
} Server;

/**
 * Initialize server
 * 初始化服务器
 * 
 * 步骤：
 * 1. 加载验证数据库
 * 2. 创建UDP socket
 * 3. 绑定到指定端口
 */
int server_init(Server *server, int port, const char *db_filename) {
    /* Load verification database - 加载验证数据库 */
    printf("════════════════════════════════════════════════════\n");
    printf("  Access Permission Verification Server\n");
    printf("════════════════════════════════════════════════════\n\n");
    
    if (load_verification_database(db_filename, &server->database) < 0) {
        fprintf(stderr, "Failed to load database!\n");
        return -1;
    }
    
    /* Create UDP socket - 创建UDP socket */
    server->sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (server->sockfd < 0) {
        perror("Socket creation failed");
        return -1;
    }
    
    /* Initialize server address - 初始化服务器地址 */
    memset(&server->server_addr, 0, sizeof(server->server_addr));
    server->server_addr.sin_family = AF_INET;
    server->server_addr.sin_addr.s_addr = INADDR_ANY;
    server->server_addr.sin_port = htons(port);
    
    /* Bind socket to address - 绑定socket */
    if (bind(server->sockfd, (struct sockaddr*)&server->server_addr,
             sizeof(server->server_addr)) < 0) {
        perror("Bind failed");
        close(server->sockfd);
        return -1;
    }
    
    printf("Server started on port %d\n", port);
    printf("Waiting for access permission requests...\n\n");
    fflush(stdout);
    
    return 0;
}

/**
 * Process access permission request
 * 处理访问权限请求
 * 
 * 验证逻辑：
 * 1. 查找订户号码
 * 2. 如果不存在 → 返回 NOT_EXIST
 * 3. 如果技术不匹配 → 返回 NOT_EXIST
 * 4. 如果未付费 → 返回 NOT_PAID
 * 5. 全部OK → 返回 ACC_OK
 */
void process_access_request(Server *server, const uint8_t *buffer, int buffer_len,
                           struct sockaddr_in *client_addr) {
    AccessPermissionPacket request;
    uint8_t response_buffer[ACC_PER_PACKET_SIZE];
    uint64_t subscriber_no;
    SubscriberRecord *record;
    uint16_t response_type;
    char phone_str[32];
    
    /* Parse the request packet - 解析请求包 */
    if (parse_access_permission_packet(buffer, buffer_len, &request) < 0) {
        printf("Failed to parse packet\n\n");
        return;
    }
    
    /* Extract subscriber number from packet (5 bytes) - 从包中提取订户号码 */
    subscriber_no = 0;
    for (int i = 0; i < 5; i++) {
        subscriber_no = (subscriber_no << 8) | request.subscriber_no[i];
    }
    
    format_subscriber_number(subscriber_no, phone_str, sizeof(phone_str));
    
    printf("────────────────────────────────────────────────────\n");
    printf("Received Access Permission Request:\n");
    printf("  Client ID:       %d\n", request.client_id);
    printf("  Segment No:      %d\n", request.segment_no);
    printf("  Subscriber:      %s\n", phone_str);
    printf("  Technology:      %s (%02X)\n", 
           get_technology_string(request.technology), request.technology);
    fflush(stdout);
    
    /* Verify the request - 验证请求 */
    record = find_subscriber(&server->database, subscriber_no, request.technology);
    
    if (record == NULL) {
        /* Subscriber not found or technology mismatch - 未找到或技术不匹配 */
        printf("  Status:          NOT EXIST ✗\n");
        printf("  Reason:          ");
        
        /* Check if number exists at all - 检查号码是否存在 */
        int found = 0;
        for (int i = 0; i < server->database.count; i++) {
            if (server->database.records[i].subscriber_no == subscriber_no) {
                found = 1;
                printf("Technology mismatch (DB has %s)\n",
                       get_technology_string(server->database.records[i].technology));
                break;
            }
        }
        if (!found) {
            printf("Subscriber number not in database\n");
        }
        
        response_type = NOT_EXIST_PACKET;
        
    } else if (record->paid == 0) {
        /* Subscriber has not paid - 订户未付费 */
        printf("  Status:          NOT PAID ✗\n");
        printf("  Reason:          Subscriber has not paid\n");
        response_type = NOT_PAID_PACKET;
        
    } else {
        /* Access granted - 允许访问 */
        printf("  Status:          ACCESS OK ✓\n");
        printf("  Result:          Access granted to network\n");
        response_type = ACC_OK_PACKET;
    }
    
    printf("  Response:        %s (0x%04X)\n", 
           get_packet_type_string(response_type), response_type);
    printf("────────────────────────────────────────────────────\n\n");
    fflush(stdout);
    
    /* Create and send response - 创建并发送响应 */
    int response_len = create_access_permission_packet(
        response_buffer,
        request.client_id,
        response_type,
        request.segment_no,
        request.technology,
        subscriber_no
    );
    
    sendto(server->sockfd, response_buffer, response_len, 0,
           (struct sockaddr*)client_addr, sizeof(*client_addr));
}

/**
 * Main server loop
 * 主服务器循环
 */
void server_run(Server *server) {
    uint8_t buffer[ACC_PER_PACKET_SIZE * 2];
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    int recv_len;
    
    while (1) {
        /* Receive request from client - 接收客户端请求 */
        recv_len = recvfrom(server->sockfd, buffer, sizeof(buffer), 0,
                           (struct sockaddr*)&client_addr, &client_len);
        
        if (recv_len < 0) {
            perror("recvfrom failed");
            continue;
        }
        
        /* Process the request - 处理请求 */
        process_access_request(server, buffer, recv_len, &client_addr);
    }
}

/**
 * Cleanup and close server
 * 清理并关闭服务器
 */
void server_cleanup(Server *server) {
    close(server->sockfd);
    printf("\nServer shut down\n");
}

/**
 * Main function
 * 主函数
 */
int main(int argc, char *argv[]) {
    Server server;
    int port = DEFAULT_PORT;
    const char *db_file = "Verification_Database.txt";
    
    /* Parse command line arguments - 解析命令行参数 */
    if (argc >= 2) {
        port = atoi(argv[1]);
    }
    if (argc >= 3) {
        db_file = argv[2];
    }
    
    /* Initialize server - 初始化服务器 */
    if (server_init(&server, port, db_file) < 0) {
        return 1;
    }
    
    /* Run server (blocks until Ctrl+C) - 运行服务器 */
    server_run(&server);
    
    /* Cleanup - 清理 */
    server_cleanup(&server);
    
    return 0;
}

