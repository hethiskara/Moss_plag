/**
 * server.c
 * COEN 233 Programming Assignment 1
 * UDP Server Implementation
 * UDP服务器实现 - 接收客户端的包，检查错误，发送ACK或REJECT
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "protocol.h"

#define MAX_CLIENTS 256  // 最多支持256个客户端

/**
 * Client state tracking structure
 * 客户端状态跟踪结构
 * 
 * 作用：为每个客户端记录状态，用于检测错误
 */
typedef struct {
    uint8_t  is_active;        // 这个客户端是否活跃（是否有数据）
    uint8_t  expected_seq;     // 期待接收的下一个包的序号（用于检测顺序错误）
    uint8_t  received_packets[MAX_SEGMENT_NO + 1];  // 已收到的包（用于检测重复包）
} ClientState;

/**
 * Server structure
 * 服务器结构
 * 
 * 包含服务器需要的所有信息
 */
typedef struct {
    int sockfd;                         // UDP socket文件描述符（用于收发数据）
    struct sockaddr_in server_addr;     // 服务器地址信息（IP和端口）
    ClientState clients[MAX_CLIENTS];   // 所有客户端的状态（每个客户端一个）
} Server;

/**
 * Initialize server
 * 初始化服务器
 * 
 * 步骤：
 * 1. 创建UDP socket（建立通信通道）
 * 2. 绑定到指定端口（告诉系统我要监听这个端口）
 * 3. 初始化客户端状态（准备记录每个客户端的信息）
 */
int server_init(Server *server, int port) {
    /* Create UDP socket */
    /* 创建UDP socket - 这是网络通信的基础 */
    /* AF_INET表示IPv4，SOCK_DGRAM表示UDP协议 */
    server->sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (server->sockfd < 0) {
        perror("Socket creation failed");
        return -1;
    }
    
    /* Initialize server address structure */
    /* 初始化服务器地址结构 */
    memset(&server->server_addr, 0, sizeof(server->server_addr));
    server->server_addr.sin_family = AF_INET;              // IPv4协议
    server->server_addr.sin_addr.s_addr = INADDR_ANY;      // 监听所有网卡的地址
    server->server_addr.sin_port = htons(port);            // 端口号（转换为网络字节序）
    
    /* Bind socket to address */
    /* 绑定socket到地址 - 告诉操作系统：发到这个端口的数据给我 */
    if (bind(server->sockfd, (struct sockaddr*)&server->server_addr, 
             sizeof(server->server_addr)) < 0) {
        perror("Bind failed");
        close(server->sockfd);
        return -1;
    }
    
    /* Initialize client states */
    /* 初始化所有客户端的状态 */
    memset(server->clients, 0, sizeof(server->clients));
    for (int i = 0; i < MAX_CLIENTS; i++) {
        server->clients[i].expected_seq = 1;  /* 每个客户端都从包1开始 */
    }
    
    printf("Server started on 0.0.0.0:%d\n", port);
    printf("Waiting for packets from client...\n\n");
    fflush(stdout);  // 立即输出到文件
    
    return 0;
}

/**
 * Send ACK packet to client
 * 发送ACK包给客户端
 * 
 * 什么时候调用：当收到一个正确的包时
 * 作用：告诉客户端"我收到了，没问题！"
 */
void send_ack(Server *server, struct sockaddr_in *client_addr, 
              uint8_t client_id, uint8_t segment_no) {
    uint8_t buffer[ACK_PACKET_SIZE];  // 创建缓冲区存放ACK包
    int packet_size;
    
    // 创建ACK包（把信息打包成规定的格式）
    packet_size = create_ack_packet(buffer, client_id, segment_no);
    
    // 发送ACK包给客户端
    sendto(server->sockfd, buffer, packet_size, 0,
           (struct sockaddr*)client_addr, sizeof(*client_addr));
    
    printf("  -> Sent ACK for segment %d\n\n", segment_no);
    fflush(stdout);  // 立即输出
}

/**
 * Send REJECT packet to client
 * 发送REJECT包给客户端
 * 
 * 什么时候调用：当收到一个有错误的包时
 * 作用：告诉客户端"你的包有问题！"，并说明是什么问题
 */
void send_reject(Server *server, struct sockaddr_in *client_addr,
                 uint8_t client_id, uint16_t reject_subcode, uint8_t segment_no) {
    uint8_t buffer[REJECT_PACKET_SIZE];  // 创建缓冲区存放REJECT包
    int packet_size;
    
    // 创建REJECT包，包含错误原因代码
    packet_size = create_reject_packet(buffer, client_id, reject_subcode, segment_no);
    
    // 发送REJECT包给客户端
    sendto(server->sockfd, buffer, packet_size, 0,
           (struct sockaddr*)client_addr, sizeof(*client_addr));
    
    printf("  -> Sent REJECT with sub-code: %s\n\n", get_reject_reason(reject_subcode));
    fflush(stdout);  // 立即输出
}

/**
 * Handle incoming DATA packet
 * 处理收到的DATA包
 * 
 * 这是服务器最核心的函数！
 * 
 * 功能：
 * 1. 解析收到的包
 * 2. 检查包的各种错误（顺序、长度、结束标记、重复）
 * 3. 发送ACK（如果正确）或REJECT（如果有错）
 * 
 * 检查顺序：
 * 1. 先检查结构（长度、结束标记）
 * 2. 再检查重复
 * 3. 最后检查顺序
 */
void handle_data_packet(Server *server, const uint8_t *buffer, int buffer_len,
                       struct sockaddr_in *client_addr) {
    DataPacket packet;
    ClientState *client_state;
    uint16_t validation_result;
    
    /* Parse the packet */
    /* 解析包 - 把二进制数据转换成我们能理解的结构 */
    if (parse_data_packet(buffer, buffer_len, &packet) < 0) {
        printf("Failed to parse packet\n\n");
        return;
    }
    
    printf("Received packet from Client %d\n", packet.client_id);
    printf("  Segment No: %d\n", packet.segment_no);
    printf("  Payload Length: %d bytes\n", packet.length);
    
    /* Print payload preview (first 50 chars) */
    if (packet.length > 0) {
        printf("  Payload: ");
        int preview_len = (packet.length < 50) ? packet.length : 50;
        for (int i = 0; i < preview_len; i++) {
            if (packet.payload[i] >= 32 && packet.payload[i] <= 126) {
                printf("%c", packet.payload[i]);
            } else {
                printf(".");
            }
        }
        if (packet.length > 50) {
            printf("...");
        }
        printf("\n");
    }
    fflush(stdout);
    
    /* Get client state */
    client_state = &server->clients[packet.client_id];
    if (!client_state->is_active) {
        client_state->is_active = 1;
        client_state->expected_seq = 1;
        memset(client_state->received_packets, 0, sizeof(client_state->received_packets));
    }
    
    /* Validate packet structure */
    validation_result = validate_data_packet(&packet, buffer_len);
    if (validation_result != 0) {
        /* Structural error */
        if (validation_result == REJECT_LENGTH_MISMATCH) {
            printf("  ERROR: Length mismatch detected!\n");
            printf("    Length field: %d\n", packet.length);
            printf("    Expected packet size: %d\n", 
                   DATA_PACKET_HEADER_SIZE + packet.length + DATA_PACKET_TRAILER_SIZE);
            printf("    Actual packet size: %d\n", buffer_len);
        } else if (validation_result == REJECT_END_MISSING) {
            printf("  ERROR: End of packet identifier missing!\n");
            printf("    Expected: 0x%04X\n", END_OF_PACKET);
            printf("    Got: 0x%04X\n", packet.end_id);
        }
        
        send_reject(server, client_addr, packet.client_id, validation_result, packet.segment_no);
        return;
    }
    
    /* Check for duplicate packet */
    if (client_state->received_packets[packet.segment_no]) {
        printf("  ERROR: Duplicate packet detected!\n");
        printf("    Segment %d has already been received\n", packet.segment_no);
        send_reject(server, client_addr, packet.client_id, REJECT_DUPLICATE, packet.segment_no);
        return;
    }
    
    /* Check for out of sequence */
    if (packet.segment_no != client_state->expected_seq) {
        printf("  ERROR: Out of sequence packet!\n");
        printf("    Expected segment: %d\n", client_state->expected_seq);
        printf("    Received segment: %d\n", packet.segment_no);
        send_reject(server, client_addr, packet.client_id, REJECT_OUT_OF_SEQUENCE, packet.segment_no);
        return;
    }
    
    /* Packet is valid - send ACK and update state */
    printf("  SUCCESS: Packet is valid!\n");
    
    send_ack(server, client_addr, packet.client_id, packet.segment_no);
    
    /* Update state */
    client_state->received_packets[packet.segment_no] = 1;
    client_state->expected_seq++;
}

/**
 * Main server loop
 */
void server_run(Server *server) {
    uint8_t buffer[MAX_PACKET_SIZE];
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    int recv_len;
    
    while (1) {
        /* Receive packet from client */
        recv_len = recvfrom(server->sockfd, buffer, MAX_PACKET_SIZE, 0,
                           (struct sockaddr*)&client_addr, &client_len);
        
        if (recv_len < 0) {
            perror("recvfrom failed");
            continue;
        }
        
        /* Determine packet type by checking the type field */
        if (recv_len >= 5) {
            uint16_t packet_type;
            memcpy(&packet_type, buffer + 3, 2);  /* Type field at offset 3 */
            packet_type = ntohs(packet_type);
            
            if (packet_type == DATA_PACKET) {
                handle_data_packet(server, buffer, recv_len, &client_addr);
            } else {
                printf("Received non-DATA packet (type: 0x%04X)\n\n", packet_type);
            }
        }
    }
}

/**
 * Cleanup and close server
 */
void server_cleanup(Server *server) {
    close(server->sockfd);
    printf("\nServer shut down\n");
}

/**
 * Main function
 */
int main(int argc, char *argv[]) {
    Server server;
    int port = DEFAULT_PORT;
    
    /* Parse command line arguments */
    if (argc >= 2) {
        port = atoi(argv[1]);
    }
    
    /* Initialize server */
    if (server_init(&server, port) < 0) {
        return 1;
    }
    
    /* Run server (blocks until Ctrl+C) */
    server_run(&server);
    
    /* Cleanup */
    server_cleanup(&server);
    
    return 0;
}

