#ifndef PACKETS_H
#define PACKETS_H

#include <stdint.h>

// ======================================================================
//                     CONSTANT DEFINITIONS
// ======================================================================

// Packet boundary identifiers (start and end markers)
#define startPktId 0xFFFF
#define endPktId 0xFFFF

// Response and request codes for different subscriber states
#define accPerReq 0xFFF8    // Access Request
#define notPaidCode 0xFFF9  // Payment outstanding
#define notExistCode 0xFFFA // Subscriber missing
#define accessOkCode 0xFFFB // Access approved

// Supported technology codes
#define tech2G 0x02
#define tech3G 0x03
#define tech4G 0x04
#define tech5G 0x05

// ======================================================================
//                           PACKET STRUCTURES
// ======================================================================

// Access Request Packet Format (Total: 14 bytes)
// Breakdown:
//   2 bytes: Start Header
//   1 byte : Client ID
//   2 bytes: Access Permission Code
//   1 byte : Segment Number
//   1 byte : Payload Length
//   1 byte : Technology Type
//   4 bytes: Subscriber Number
//   2 bytes: End Header
typedef struct
{
    uint16_t startHdr;
    uint8_t cliId;
    uint16_t accPerm;
    uint8_t segNo;
    uint8_t payLen;
    uint8_t techTyp;
    uint32_t subNo;
    uint16_t endHdr;
} __attribute__((packed)) AccessReqPkt;

// Response Packet: Subscriber Has Not Paid
typedef struct
{
    uint16_t startHdr;
    uint8_t cliId;
    uint16_t notPaidResp;
    uint8_t segNo;
    uint8_t payLen;
    uint8_t techTyp;
    uint32_t subNo;
    uint16_t endHdr;
} __attribute__((packed)) NotPaidRespPkt;

// Response Packet: Subscriber Does Not Exist
typedef struct
{
    uint16_t startHdr;
    uint8_t cliId;
    uint16_t notExistResp;
    uint8_t segNo;
    uint8_t payLen;
    uint8_t techTyp;
    uint32_t subNo;
    uint16_t endHdr;
} __attribute__((packed)) NotExistRespPkt;

// Response Packet: Access Approved
typedef struct
{
    uint16_t startHdr;
    uint8_t cliId;
    uint16_t accessOkResp;
    uint8_t segNo;
    uint8_t payLen;
    uint8_t techTyp;
    uint32_t subNo;
    uint16_t endHdr;
} __attribute__((packed)) AccessOkRespPkt;

// ======================================================================
//                   FUNCTION DECLARATION SECTION
// ======================================================================

// Build an Access Request packet
void mkAccReqPkt(AccessReqPkt *reqPkt, uint8_t cliId, uint8_t techTyp, uint32_t subNo);

// Build a Not-Paid Response packet
void mkNotPaidPkt(NotPaidRespPkt *respPkt, uint8_t cliId, uint8_t techTyp, uint32_t subNo);

// Build a Not-Exist Response packet
void mkNotExistPkt(NotExistRespPkt *respPkt, uint8_t cliId, uint8_t techTyp, uint32_t subNo);

// Build an Access-Granted Response packet
void mkAccOkPkt(AccessOkRespPkt *respPkt, uint8_t cliId, uint8_t techTyp, uint32_t subNo);

// Display helper functions
void dispAccReqPkt(const AccessReqPkt *reqPkt);
void dispNotPaidPkt(const NotPaidRespPkt *respPkt);
void dispNotExistPkt(const NotExistRespPkt *respPkt);
void dispAccOkPkt(const AccessOkRespPkt *respPkt);

#endif
