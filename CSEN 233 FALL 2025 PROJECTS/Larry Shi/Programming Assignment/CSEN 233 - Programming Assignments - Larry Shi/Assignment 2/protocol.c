/*
Larry Shi
07700019497
*/
#include "protocol.h"

void set_data_packet(DATA_PACKET *packet, UINT8 client_id, UINT8 sequence_number, UINT8 length, char *payload)
{
    packet->client_id = client_id;
    packet->sequence_number = sequence_number;
    packet->length = length;
    memcpy(packet->payload, payload, length);
}

void set_ack_packet(ACK_PACKET *packet, UINT8 client_id, UINT8 sequence_number)
{
    packet->client_id = client_id;
    packet->sequence_number = sequence_number;
}

void set_reject_packet(REJECT_PACKET *packet, UINT8 client_id, REJECT_SUB_CODE sub_code, UINT8 sequence_number)
{
    packet->client_id = client_id;
    packet->sub_code = sub_code;
    packet->sequence_number = sequence_number;
}

void set_access_packet(ACCESS_PACKET *packet, UINT8 client_id, SUBSCRIBER_ACCESS_CODE access_code, UINT8 sequence_number,
                       TECHNOLOGY_TYPE technology, UINT32 subscriber_number)
{
    packet->client_id = client_id;
    packet->access_code = access_code;
    packet->sequence_number = sequence_number;
    packet->technology = technology;
    packet->subscriber_number = subscriber_number;
}

void reset_data_packet(DATA_PACKET *packet)
{
    packet->start_of_packet = START_OF_PACKET;
    packet->client_id = DEFAULT_VALUE;
    packet->packet_type = DATA_PACKET_CODE;
    packet->sequence_number = DEFAULT_VALUE;
    packet->length = DEFAULT_VALUE;
    memset(packet->payload, DEFAULT_VALUE, sizeof(packet->payload));
    packet->end_of_packet = END_OF_PACKET;
}

void reset_ack_packet(ACK_PACKET *packet)
{
    packet->start_of_packet = START_OF_PACKET;
    packet->client_id = DEFAULT_VALUE;
    packet->packet_type = ACK_PACKET_CODE;
    packet->sequence_number = DEFAULT_VALUE;
    packet->end_of_packet = END_OF_PACKET;
}

void reset_reject_packet(REJECT_PACKET *packet)
{
    packet->start_of_packet = START_OF_PACKET;
    packet->client_id = DEFAULT_VALUE;
    packet->packet_type = REJECT_PACKET_CODE;
    packet->sub_code = DEFAULT_VALUE;
    packet->sequence_number = DEFAULT_VALUE;
    packet->end_of_packet = END_OF_PACKET;
}

void reset_access_packet(ACCESS_PACKET *packet)
{
    packet->start_of_packet = START_OF_PACKET;
    packet->client_id = DEFAULT_VALUE;
    packet->access_code = DEFAULT_VALUE;
    packet->sequence_number = DEFAULT_VALUE;
    packet->length = ACCESS_PAYLOAD_LENGTH;
    packet->technology = DEFAULT_VALUE;
    packet->subscriber_number = DEFAULT_VALUE;
    packet->end_of_packet = END_OF_PACKET;
}