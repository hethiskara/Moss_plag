/**
 * protocol2.h
 * COEN 233 Programming Assignment 2
 * Access Permission Protocol Definitions
 * 访问权限协议定义
 */

#ifndef PROTOCOL2_H
#define PROTOCOL2_H

#include <stdint.h>
#include <arpa/inet.h>

/* Protocol Constants - 协议常量 */
#define START_OF_PACKET     0xFFFF    // 包开始标记
#define END_OF_PACKET       0xFFFF    // 包结束标记

/* Packet Types - 包类型 */
#define ACC_PER_PACKET      0xFFF8    // 访问权限请求
#define NOT_PAID_PACKET     0xFFF9    // 未付费响应
#define NOT_EXIST_PACKET    0xFFFA    // 不存在响应
#define ACC_OK_PACKET       0xFFFB    // 允许访问响应

/* Technology Types - 技术类型 */
#define TECHNOLOGY_2G       0x02      // 2G网络
#define TECHNOLOGY_3G       0x03      // 3G网络
#define TECHNOLOGY_4G       0x04      // 4G网络
#define TECHNOLOGY_5G       0x05      // 5G网络

/* Maximum Sizes - 最大值 */
#define MAX_CLIENT_ID       255
#define MAX_SEGMENT_NO      255
#define MAX_SUBSCRIBERS     100       // 数据库最多100个订户

/* Packet Structure Size - 包结构大小 */
#define ACC_PER_PACKET_SIZE 15        // 所有包都是15字节固定长度

/* Default Network Parameters - 默认网络参数 */
#define DEFAULT_PORT        12346  // 使用不同的端口避免与作业1冲突
#define DEFAULT_HOST        "127.0.0.1"
#define ACK_TIMEOUT_SEC     3
#define MAX_RETRIES         3

/**
 * Access Permission Packet Structure
 * 访问权限包结构
 * 
 * 用于所有4种包类型：
 * - 访问请求 (ACC_PER_PACKET)
 * - 未付费 (NOT_PAID_PACKET)
 * - 不存在 (NOT_EXIST_PACKET)
 * - 允许访问 (ACC_OK_PACKET)
 * 
 * 格式: [Start(2)] [ClientID(1)] [Type(2)] [SegNo(1)] [Len(1)] 
 *       [Tech(1)] [SubNo(5)] [End(2)]
 */
typedef struct {
    uint16_t start_id;         // 开始标记 0xFFFF
    uint8_t  client_id;        // 客户端ID
    uint16_t packet_type;      // 包类型 (0xFFF8/9/A/B)
    uint8_t  segment_no;       // 序号
    uint8_t  length;           // 长度 (固定为13)
    uint8_t  technology;       // 技术类型 (02/03/04/05)
    uint8_t  subscriber_no[5]; // 订户号码 (5字节，40位)
    uint16_t end_id;           // 结束标记 0xFFFF
} AccessPermissionPacket;

/**
 * Subscriber Record Structure
 * 订户记录结构
 * 
 * 用于服务器端存储数据库中的订户信息
 */
typedef struct {
    uint64_t subscriber_no;    // 订户号码（10位数字）
    uint8_t  technology;       // 技术类型 (02/03/04/05)
    uint8_t  paid;             // 付费状态 (0=未付费, 1=已付费)
} SubscriberRecord;

/**
 * Verification Database Structure  
 * 验证数据库结构
 * 
 * 存储所有订户记录
 */
typedef struct {
    SubscriberRecord records[MAX_SUBSCRIBERS];  // 订户记录数组
    int count;                                   // 实际记录数
} VerificationDatabase;

/* Function Prototypes - 函数声明 */

/**
 * Create an Access Permission packet
 * 创建访问权限包
 * 
 * @param buffer 输出缓冲区
 * @param client_id 客户端ID
 * @param packet_type 包类型 (0xFFF8/9/A/B)
 * @param segment_no 序号
 * @param technology 技术类型 (02/03/04/05)
 * @param subscriber_no 订户号码 (64位)
 * @return 包的大小（字节）
 */
int create_access_permission_packet(uint8_t *buffer, uint8_t client_id, 
                                    uint16_t packet_type, uint8_t segment_no,
                                    uint8_t technology, uint64_t subscriber_no);

/**
 * Parse an Access Permission packet
 * 解析访问权限包
 * 
 * @param buffer 输入缓冲区
 * @param buffer_len 缓冲区长度
 * @param packet 输出：解析后的包结构
 * @return 0=成功, -1=失败
 */
int parse_access_permission_packet(const uint8_t *buffer, int buffer_len, 
                                   AccessPermissionPacket *packet);

/**
 * Get packet type string
 * 获取包类型字符串
 * 
 * @param packet_type 包类型代码
 * @return 类型名称字符串
 */
const char* get_packet_type_string(uint16_t packet_type);

/**
 * Get technology string
 * 获取技术类型字符串
 * 
 * @param technology 技术代码 (02/03/04/05)
 * @return 技术名称字符串 ("2G"/"3G"/"4G"/"5G")
 */
const char* get_technology_string(uint8_t technology);

/**
 * Convert subscriber number from string to uint64_t
 * 将订户号码从字符串转换为数字
 * 
 * @param phone_str 电话号码字符串 (如 "408-554-6805")
 * @return 数字形式的电话号码
 */
uint64_t parse_subscriber_number(const char *phone_str);

/**
 * Convert subscriber number from uint64_t to string
 * 将订户号码从数字转换为字符串
 * 
 * @param subscriber_no 数字形式的电话号码
 * @param buffer 输出缓冲区
 * @param buffer_size 缓冲区大小
 */
void format_subscriber_number(uint64_t subscriber_no, char *buffer, int buffer_size);

/**
 * Load verification database from file
 * 从文件加载验证数据库
 * 
 * @param filename 数据库文件名
 * @param database 数据库结构指针
 * @return 加载的记录数，失败返回-1
 */
int load_verification_database(const char *filename, VerificationDatabase *database);

/**
 * Find subscriber in database
 * 在数据库中查找订户
 * 
 * @param database 数据库指针
 * @param subscriber_no 订户号码
 * @param technology 技术类型
 * @return 找到的记录指针，未找到返回NULL
 */
SubscriberRecord* find_subscriber(VerificationDatabase *database, 
                                  uint64_t subscriber_no, uint8_t technology);

#endif /* PROTOCOL2_H */

