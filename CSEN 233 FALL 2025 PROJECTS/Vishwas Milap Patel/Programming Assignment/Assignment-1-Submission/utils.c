#include "utils.h"
#include <string.h>

void build_data_packet(data_packet *pkt, uint8_t client_id, uint16_t seg_no, char *msg) {
    pkt->start_id = START_OF_PKT;
    pkt->client_id = client_id;
    pkt->type = DATA_PKT;
    pkt->segment_no = seg_no;
    pkt->length = strlen(msg);
    strcpy(pkt->payload, msg);
    pkt->end_id = END_OF_PKT;
}

int get_payload_len(data_packet *pkt) {
    return strlen(pkt->payload);
}
