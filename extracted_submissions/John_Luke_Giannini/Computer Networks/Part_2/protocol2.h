#ifndef PROTOCOL2_H
#define PROTOCOL2_H

#include <stdint.h>

#define START_OF_PACKET_ID 0xFFFF
#define END_OF_PACKET_ID   0xFFFF

#define MAX_CLIENT_ID      0xFF
#define MAX_LENGTH         0xFF

/* Packet types for Assignment 2 */
#define PACKET_TYPE_ACC_PER    0xFFF8  /* Access permission request       */
#define PACKET_TYPE_NOT_PAID   0xFFF9  /* Subscriber has not paid         */
#define PACKET_TYPE_NOT_EXIST  0xFFFA  /* Subscriber does not exist       */
#define PACKET_TYPE_ACCESS_OK  0xFFFB  /* Subscriber permitted to access  */

/* Technology codes */
#define TECH_2G  0x02
#define TECH_3G  0x03
#define TECH_4G  0x04
#define TECH_5G  0x05

/* File name for server verification database */
#define VERIFICATION_DB_FILE "Verification_Database.txt"

/* For this assignment we treat subscriber number as a string.
 * The spec mentions 5 bytes, but the example phone numbers are
 * longer (e.g., 408-554-6805), so we store them as text.
 */
#define MAX_SUBSCRIBER_LEN 32

#pragma pack(push, 1)

/* Access Permission Request and Response share the same structure:
 *  Start ID (2)
 *  Client ID (1)
 *  Packet Type (2)      -> ACC_PER / NOT_PAID / NOT_EXIST / ACCESS_OK
 *  Segment No (1)
 *  Length (1)           -> number of bytes in [technology + subscriber_no]
 *  Technology (1)
 *  Subscriber No (?)    -> sent as string, up to MAX_SUBSCRIBER_LEN
 *  End ID (2)
 */
typedef struct {
    uint16_t start_id;                           // Must always be 0xFFFF
    uint8_t  client_id;                          // Client (phone) identifier
    uint16_t packet_type;                        // Message type (ACC_PER, NOT_PAID, etc.)
    uint8_t  segment_no;                         // Segment number (always 1 for this assignment)
    uint8_t  length;                             // Length of payload = tech(1) + subscriber_no string length
    uint8_t  technology;                         // 02=2G, 03=3G, 04=4G, 05=5G
    char     subscriber_no[MAX_SUBSCRIBER_LEN];  // Null-terminated string of subscriber phone number
    uint16_t end_id;                             // Must always be 0xFFFF
} Packet;

#pragma pack(pop)

#endif /* PROTOCOL2_H */
