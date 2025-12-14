#include "helper.h"

void error(const char *msg)
{
    perror(msg);
    exit(EXIT_FAILURE);
}

uint16_t check_client_segment(bool *seq_active,
                              uint8_t *last_seg_no,
                              data_packet_t *curr_pkt,
                              data_packet_t *prev_pkt)
{
    /* duplicate check (same segment as previous in this group) */
    if (*seq_active && curr_pkt->segment_no == prev_pkt->segment_no)
    {
        printf("ERROR: Duplicate packet received!\n");
        return REJECT_DUPLICATE_PACKET;
    }

    /* sequence ordering checks */
    if (*seq_active && curr_pkt->segment_no != prev_pkt->segment_no)
    {
        if (curr_pkt->segment_no != (*last_seg_no + 1))
        {
            printf("ERROR: Out of order packet!\n");
            return REJECT_OUT_OF_SEQUENCE;
        }
    }
    else
    {
        if (curr_pkt->segment_no != 0)
        {
            printf("ERROR: Out of order packet!\n");
            return REJECT_OUT_OF_SEQUENCE;
        }
    }

    /* length mismatch */
    if (strlen(curr_pkt->payload) != curr_pkt->length)
    {
        printf("ERROR: Length Mismatch!\n");
        return REJECT_LENGTH_MISMATCH;
    }

    /* end-of-packet marker check */
    if (curr_pkt->end_packet != END_PACKET)
    {
        printf("ERROR: End of Packet Missing!\n");
        return REJECT_END_OF_PACKET_MISSING;
    }

    return PACKET_OK;
}

void reset_data_packet(data_packet_t *packet)
{
    packet->start_packet = START_PACKET;
    packet->client_id = DEFAULT_VALUE;
    packet->packet_type = PACKET_DATA;
    packet->segment_no = DEFAULT_VALUE;
    packet->length = DEFAULT_VALUE;
    memset(packet->payload, DEFAULT_VALUE, sizeof(PACKET_DATA_PAYLOAD_SIZE));
    packet->end_packet = END_PACKET;
}
void reset_ack_packet(ack_packet_t *packet)
{
    packet->start_packet = START_PACKET;
    packet->client_id = DEFAULT_VALUE;
    packet->packet_type = PACKET_ACK;
    packet->received_segment_no = DEFAULT_VALUE;
    packet->end_packet = END_PACKET;
}
void reset_reject_packet(reject_packet_t *packet)
{
    packet->start_packet = START_PACKET;
    packet->client_id = DEFAULT_VALUE;
    packet->packet_type = PACKET_REJECT;
    packet->sub_code = DEFAULT_VALUE;
    packet->received_segment_no = DEFAULT_VALUE;
    packet->end_packet = END_PACKET;
}

void update_data_packet(data_packet_t *packet, uint8_t client_id, uint8_t segment_no, uint8_t length, char *payload)
{
    packet->client_id = client_id;
    packet->segment_no = segment_no;
    packet->length = length;
#ifdef DEBUGGING
    printf("DATA LENGTH: %d\n", length);
#endif
    memset(packet->payload, DEFAULT_VALUE, PACKET_DATA_PAYLOAD_SIZE);
    memcpy(packet->payload, payload, length);
}
void update_ack_packet(ack_packet_t *packet, uint8_t client_id, uint8_t received_segment_no)
{
    packet->client_id = client_id;
    packet->received_segment_no = received_segment_no;
}
void update_reject_packet(reject_packet_t *packet, uint8_t client_id, REJECT_SUB_CODE sub_code, uint8_t received_segment_no)
{
    packet->client_id = client_id;
    packet->sub_code = sub_code;
    packet->received_segment_no = received_segment_no;
}
