// Ragha Yalamarty
// SCU id: 07700012596

#include <stdio.h>
#include <string.h>
#include "packet.h"

// ======================================================================
// Build and populate a DATA packet structure
// ======================================================================
void Make_DataPkt(uint8_t id_of_client, DataPkt *pkt, uint8_t no_of_segment, const char *payload)
{
    pkt->starting_id = STARTING_OF_PKT_ID;
    pkt->id_of_client = id_of_client;
    pkt->type_of_packet = PACKET_TYPEIS_DATA;
    pkt->no_of_segment = no_of_segment;
    pkt->length_of_payload = strlen(payload);

    // Clear the payload buffer and copy message content
    memset(pkt->payload, 0, MAX_POSSIBLE_PAYLOAD_SIZE);
    strncpy(pkt->payload, payload, MAX_POSSIBLE_PAYLOAD_SIZE - 1);
    pkt->payload[MAX_POSSIBLE_PAYLOAD_SIZE - 1] = '\0'; // Safety null-terminator

    pkt->ending_id = ENDING_OF_PKT_ID;
}

// ======================================================================
// Construct an ACK packet
// ======================================================================
void Make_AckPkt(uint8_t id_of_client, AckPkt *ack_pkt, uint8_t no_of_segment)
{
    ack_pkt->starting_id = STARTING_OF_PKT_ID;
    ack_pkt->id_of_client = id_of_client;
    ack_pkt->type_of_packet = PACKET_TYPEIS_ACK;
    ack_pkt->segment_no_of_received = no_of_segment;
    ack_pkt->ending_id = ENDING_OF_PKT_ID;
}

// ======================================================================
// Construct a REJECT packet
// ======================================================================
void Make_RejectPkt(uint8_t id_of_client, RejectPkt *reject_pkt, uint16_t rejected_code, uint8_t no_of_segment)
{
    reject_pkt->starting_id = STARTING_OF_PKT_ID;
    reject_pkt->id_of_client = id_of_client;
    reject_pkt->type_of_packet = PACKET_TYPEIS_REJECT;
    reject_pkt->rejected_sub_code = rejected_code;
    reject_pkt->segment_no_of_received = no_of_segment;
    reject_pkt->ending_id = ENDING_OF_PKT_ID;
}

// ======================================================================
// Print the contents of a DATA packet
// ======================================================================
void DataPkt_Printing(const DataPkt *datapkt)
{
    printf("\n******** DATA PACKET CONTENT ********\n");
    printf("Start ID: 0x%04X\n", datapkt->starting_id);
    printf("Client ID: %u\n", datapkt->id_of_client);
    printf("Packet Type: 0x%04X\n", datapkt->type_of_packet);
    printf("Segment No: %u\n", datapkt->no_of_segment);
    printf("Payload Length: %u\n", datapkt->length_of_payload);
    printf("Payload: \"%.*s\"\n", datapkt->length_of_payload, datapkt->payload);
    printf("End ID: 0x%04X\n", datapkt->ending_id);
    printf("Total Packet Size: %zu bytes\n", sizeof(*datapkt));
    printf("********************************************\n");
}

// ======================================================================
// Print the contents of an ACK packet
// ======================================================================
void AckPkt_Printing(const AckPkt *ackpkt)
{
    printf("\n******** ACK PACKET CONTENT ********\n");
    printf("Start ID: 0x%04X\n", ackpkt->starting_id);
    printf("Client ID: %u\n", ackpkt->id_of_client);
    printf("Packet Type: 0x%04X\n", ackpkt->type_of_packet);
    printf("Segment Acknowledged: %u\n", ackpkt->segment_no_of_received);
    printf("End ID: 0x%04X\n", ackpkt->ending_id);
    printf("Total Packet Size: %zu bytes\n", sizeof(*ackpkt));
    printf("********************************************\n");
}

// ======================================================================
// Print the contents of a REJECT packet
// ======================================================================
void RejectPkt_Printing(const RejectPkt *rejectpkt)
{
    printf("\n******** REJECT PACKET CONTENT ********\n");
    printf("Start ID: 0x%04X\n", rejectpkt->starting_id);
    printf("Client ID: %u\n", rejectpkt->id_of_client);
    printf("Packet Type: 0x%04X\n", rejectpkt->type_of_packet);
    printf("Reject Code: 0x%04X\n", rejectpkt->rejected_sub_code);
    printf("Segment Number: %u\n", rejectpkt->segment_no_of_received);
    printf("End ID: 0x%04X\n", rejectpkt->ending_id);
    printf("Total Packet Size: %zu bytes\n", sizeof(*rejectpkt));
    printf("********************************************\n");
}
