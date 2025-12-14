#ifndef UTILS_H
#define UTILS_H

#include "protocol.h"

void build_data_packet(data_packet *pkt, uint8_t client_id, uint16_t seg_no, char *msg);
int get_payload_len(data_packet *pkt);

#endif
