#include "packets_2.h"
#include <stdio.h>
#include <string.h>

// ======================================================================
//             PACKET CREATION FUNCTIONS (REQUEST / RESPONSES)
// ======================================================================

// Build an Access Request Packet
void mkAccReqPkt(AccessReqPkt *reqPkt, uint8_t cliId, uint8_t techTyp, uint32_t subNo)
{
    reqPkt->startHdr = startPktId;
    reqPkt->cliId = cliId;
    reqPkt->accPerm = accPerReq;
    reqPkt->segNo = 0;
    reqPkt->payLen = 5;
    reqPkt->techTyp = techTyp;
    reqPkt->subNo = subNo;
    reqPkt->endHdr = endPktId;
}

// Build a Not-Paid Response Packet
void mkNotPaidPkt(NotPaidRespPkt *respPkt, uint8_t cliId, uint8_t techTyp, uint32_t subNo)
{
    respPkt->startHdr = startPktId;
    respPkt->cliId = cliId;
    respPkt->notPaidResp = notPaidCode;
    respPkt->segNo = 0;
    respPkt->payLen = 5;
    respPkt->techTyp = techTyp;
    respPkt->subNo = subNo;
    respPkt->endHdr = endPktId;
}

// Build a Subscriber-Does-Not-Exist Response Packet
void mkNotExistPkt(NotExistRespPkt *respPkt, uint8_t cliId, uint8_t techTyp, uint32_t subNo)
{
    respPkt->startHdr = startPktId;
    respPkt->cliId = cliId;
    respPkt->notExistResp = notExistCode;
    respPkt->segNo = 0;
    respPkt->payLen = 5;
    respPkt->techTyp = techTyp;
    respPkt->subNo = subNo;
    respPkt->endHdr = endPktId;
}

// Build an Access-OK Response Packet
void mkAccOkPkt(AccessOkRespPkt *respPkt, uint8_t cliId, uint8_t techTyp, uint32_t subNo)
{
    respPkt->startHdr = startPktId;
    respPkt->cliId = cliId;
    respPkt->accessOkResp = accessOkCode;
    respPkt->segNo = 0;
    respPkt->payLen = 5;
    respPkt->techTyp = techTyp;
    respPkt->subNo = subNo;
    respPkt->endHdr = endPktId;
}

// ======================================================================
//                       PACKET DISPLAY UTILITIES
// ======================================================================

// Display Access Request Packet Details
void dispAccReqPkt(const AccessReqPkt *reqPkt)
{
    printf(">>> ACCESS REQUEST PACKET <<<\n");
    printf("| Start Header      : 0x%04X\n", reqPkt->startHdr);
    printf("| Client ID         : %u\n", reqPkt->cliId);
    printf("| Permission Code   : 0x%04X\n", reqPkt->accPerm);
    printf("| Segment Number    : %u\n", reqPkt->segNo);
    printf("| Payload Length    : %u\n", reqPkt->payLen);
    printf("| Technology Type   : 0x%02X\n", reqPkt->techTyp);
    printf("| Subscriber Number : %u\n", reqPkt->subNo);
    printf("| End Header        : 0x%04X\n", reqPkt->endHdr);
    printf("| Packet Size       : %zu bytes\n", sizeof(*reqPkt));
    printf("---------------------------------------------\n");
}

// Display Not-Paid Response Packet
void dispNotPaidPkt(const NotPaidRespPkt *respPkt)
{
    printf("*** NOT-PAID RESPONSE PACKET ***\n");
    printf("Start Header  : 0x%04X\n", respPkt->startHdr);
    printf("Client ID     : %u\n", respPkt->cliId);
    printf("Not Paid Code : 0x%04X\n", respPkt->notPaidResp);
    printf("Segment No    : %u\n", respPkt->segNo);
    printf("Length Field  : %u\n", respPkt->payLen);
    printf("Tech Type     : 0x%02X\n", respPkt->techTyp);
    printf("Subscriber ID : %u\n", respPkt->subNo);
    printf("End Header    : 0x%04X\n", respPkt->endHdr);
    printf("Total Size    : %zu bytes\n", sizeof(*respPkt));
    printf("--------------------------------\n");
}

// Display Not-Exist Response Packet
void dispNotExistPkt(const NotExistRespPkt *respPkt)
{
    printf("### SUBSCRIBER-NOT-FOUND RESPONSE ###\n");
    printf("Start Header     : 0x%04X\n", respPkt->startHdr);
    printf("Client ID        : %u\n", respPkt->cliId);
    printf("Not Exist Code   : 0x%04X\n", respPkt->notExistResp);
    printf("Segment Number   : %u\n", respPkt->segNo);
    printf("Payload Length   : %u\n", respPkt->payLen);
    printf("Technology Code  : 0x%02X\n", respPkt->techTyp);
    printf("Subscriber Number: %u\n", respPkt->subNo);
    printf("End Header       : 0x%04X\n", respPkt->endHdr);
    printf("Packet Size      : %zu bytes\n", sizeof(*respPkt));
    printf("---------------------------------------\n");
}

// Display Access-OK Response Packet
void dispAccOkPkt(const AccessOkRespPkt *respPkt)
{
    printf("@@@ ACCESS-OK RESPONSE PACKET @@@\n");
    printf("Start Header      : 0x%04X\n", respPkt->startHdr);
    printf("Client ID         : %u\n", respPkt->cliId);
    printf("Access OK Code    : 0x%04X\n", respPkt->accessOkResp);
    printf("Segment Number    : %u\n", respPkt->segNo);
    printf("Payload Length    : %u\n", respPkt->payLen);
    printf("Technology Type   : 0x%02X\n", respPkt->techTyp);
    printf("Subscriber Number : %u\n", respPkt->subNo);
    printf("End Header        : 0x%04X\n", respPkt->endHdr);
    printf("Total Packet Size : %zu bytes\n", sizeof(*respPkt));
    printf("****************************************************\n");
}
