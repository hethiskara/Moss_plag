/**
 * protocol2.c
 * COEN 233 Programming Assignment 2
 * Access Permission Protocol Implementation
 * 访问权限协议实现
 */

#include "protocol2.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

/**
 * Create an Access Permission packet
 * 创建访问权限包
 * 
 * 包格式（15字节）：
 * [开始2] [ID1] [类型2] [序号1] [长度1] [技术1] [号码5] [结束2]
 */
int create_access_permission_packet(uint8_t *buffer, uint8_t client_id,
                                    uint16_t packet_type, uint8_t segment_no,
                                    uint8_t technology, uint64_t subscriber_no) {
    int offset = 0;
    uint16_t temp16;
    
    /* Start of packet identifier - 开始标记 */
    temp16 = htons(START_OF_PACKET);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    /* Client ID - 客户端ID */
    buffer[offset++] = client_id;
    
    /* Packet type - 包类型 */
    temp16 = htons(packet_type);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    /* Segment number - 序号 */
    buffer[offset++] = segment_no;
    
    /* Length - 长度（固定为13：从client_id到subscriber_no的长度） */
    buffer[offset++] = 13;
    
    /* Technology - 技术类型 */
    buffer[offset++] = technology;
    
    /* Subscriber number (5 bytes, big-endian) - 订户号码（5字节，大端序） */
    /* 将64位号码的最低40位（5字节）写入包中 */
    buffer[offset++] = (subscriber_no >> 32) & 0xFF;  // 最高字节
    buffer[offset++] = (subscriber_no >> 24) & 0xFF;
    buffer[offset++] = (subscriber_no >> 16) & 0xFF;
    buffer[offset++] = (subscriber_no >> 8) & 0xFF;
    buffer[offset++] = subscriber_no & 0xFF;           // 最低字节
    
    /* End of packet identifier - 结束标记 */
    temp16 = htons(END_OF_PACKET);
    memcpy(buffer + offset, &temp16, 2);
    offset += 2;
    
    return offset;  // 应该总是返回15
}

/**
 * Parse an Access Permission packet
 * 解析访问权限包
 */
int parse_access_permission_packet(const uint8_t *buffer, int buffer_len,
                                   AccessPermissionPacket *packet) {
    int offset = 0;
    uint16_t temp16;
    
    /* Check minimum size - 检查最小长度 */
    if (buffer_len < ACC_PER_PACKET_SIZE) {
        return -1;
    }
    
    /* Parse start identifier - 解析开始标记 */
    memcpy(&temp16, buffer + offset, 2);
    packet->start_id = ntohs(temp16);
    offset += 2;
    
    /* Parse client ID - 解析客户端ID */
    packet->client_id = buffer[offset++];
    
    /* Parse packet type - 解析包类型 */
    memcpy(&temp16, buffer + offset, 2);
    packet->packet_type = ntohs(temp16);
    offset += 2;
    
    /* Parse segment number - 解析序号 */
    packet->segment_no = buffer[offset++];
    
    /* Parse length - 解析长度 */
    packet->length = buffer[offset++];
    
    /* Parse technology - 解析技术类型 */
    packet->technology = buffer[offset++];
    
    /* Parse subscriber number (5 bytes) - 解析订户号码（5字节） */
    memcpy(packet->subscriber_no, buffer + offset, 5);
    offset += 5;
    
    /* Parse end identifier - 解析结束标记 */
    memcpy(&temp16, buffer + offset, 2);
    packet->end_id = ntohs(temp16);
    offset += 2;
    
    return 0;
}

/**
 * Get packet type string
 * 获取包类型字符串
 */
const char* get_packet_type_string(uint16_t packet_type) {
    switch (packet_type) {
        case ACC_PER_PACKET:
            return "Access Permission Request";
        case NOT_PAID_PACKET:
            return "Not Paid";
        case NOT_EXIST_PACKET:
            return "Not Exist";
        case ACC_OK_PACKET:
            return "Access OK";
        default:
            return "Unknown";
    }
}

/**
 * Get technology string
 * 获取技术类型字符串
 */
const char* get_technology_string(uint8_t technology) {
    switch (technology) {
        case TECHNOLOGY_2G:
            return "2G";
        case TECHNOLOGY_3G:
            return "3G";
        case TECHNOLOGY_4G:
            return "4G";
        case TECHNOLOGY_5G:
            return "5G";
        default:
            return "Unknown";
    }
}

/**
 * Convert subscriber number from string to uint64_t
 * 将订户号码从字符串转换为数字
 * 
 * 输入: "408-554-6805"
 * 输出: 4085546805
 */
uint64_t parse_subscriber_number(const char *phone_str) {
    char clean_str[32];
    int j = 0;
    
    /* Remove dashes - 去除连字符 */
    for (int i = 0; phone_str[i] != '\0' && i < 31; i++) {
        if (isdigit(phone_str[i])) {
            clean_str[j++] = phone_str[i];
        }
    }
    clean_str[j] = '\0';
    
    /* Convert to number - 转换为数字 */
    return strtoull(clean_str, NULL, 10);
}

/**
 * Convert subscriber number from uint64_t to string
 * 将订户号码从数字转换为字符串
 * 
 * 输入: 4085546805
 * 输出: "408-554-6805"
 */
void format_subscriber_number(uint64_t subscriber_no, char *buffer, int buffer_size) {
    snprintf(buffer, buffer_size, "%03llu-%03llu-%04llu",
             subscriber_no / 10000000,        // 前3位
             (subscriber_no / 10000) % 1000,  // 中间3位
             subscriber_no % 10000);          // 后4位
}

/**
 * Load verification database from file
 * 从文件加载验证数据库
 * 
 * 文件格式：
 * 408-554-6805 04 1
 * 408-666-8821 03 0
 */
int load_verification_database(const char *filename, VerificationDatabase *database) {
    FILE *file;
    char line[256];
    char phone_str[32];
    int tech_int, paid_int;
    
    database->count = 0;
    
    /* Open file - 打开文件 */
    file = fopen(filename, "r");
    if (!file) {
        perror("Failed to open database file");
        return -1;
    }
    
    printf("Loading verification database from %s...\n", filename);
    
    /* Read line by line - 逐行读取 */
    while (fgets(line, sizeof(line), file) && database->count < MAX_SUBSCRIBERS) {
        /* Skip comments and empty lines - 跳过注释和空行 */
        if (line[0] == '#' || line[0] == '\n') {
            continue;
        }
        
        /* Parse line: phone technology paid - 解析行 */
        if (sscanf(line, "%s %d %d", phone_str, &tech_int, &paid_int) == 3) {
            SubscriberRecord *record = &database->records[database->count];
            
            /* Convert phone string to number - 转换电话号码 */
            record->subscriber_no = parse_subscriber_number(phone_str);
            record->technology = (uint8_t)tech_int;
            record->paid = (uint8_t)paid_int;
            
            char formatted_phone[32];
            format_subscriber_number(record->subscriber_no, formatted_phone, sizeof(formatted_phone));
            
            printf("  Loaded: %s, Tech=%s, Paid=%d\n", 
                   formatted_phone,
                   get_technology_string(record->technology),
                   record->paid);
            
            database->count++;
        }
    }
    
    fclose(file);
    
    printf("Successfully loaded %d subscriber records.\n\n", database->count);
    fflush(stdout);
    
    return database->count;
}

/**
 * Find subscriber in database
 * 在数据库中查找订户
 * 
 * 返回: 找到的记录指针，未找到返回NULL
 */
SubscriberRecord* find_subscriber(VerificationDatabase *database,
                                  uint64_t subscriber_no, uint8_t technology) {
    /* Linear search through database - 线性搜索 */
    for (int i = 0; i < database->count; i++) {
        SubscriberRecord *record = &database->records[i];
        
        /* Check if subscriber number matches - 检查号码是否匹配 */
        if (record->subscriber_no == subscriber_no) {
            /* Check if technology matches - 检查技术类型是否匹配 */
            if (record->technology == technology) {
                return record;  // 找到匹配的记录
            } else {
                return NULL;  // 号码匹配但技术不匹配
            }
        }
    }
    
    return NULL;  // 号码不存在
}

