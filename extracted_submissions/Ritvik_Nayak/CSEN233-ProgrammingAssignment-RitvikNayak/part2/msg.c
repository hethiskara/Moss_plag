#include "protocol.h"

#include <arpa/inet.h>

/* Since both the client and server will be sending and receiving the same
   packet type, share the code between them */

int unpack_msg(uint8_t *buffer, struct packet *packet) {
  uint8_t *ptr = buffer;

  if (*((uint16_t *)ptr) != ntohs(START_OF_PACKET)) {
    return -1;
  }
  ptr += 2;

  packet->client_id = *ptr;
  ptr++;

  packet->msg_type = ntohs(*((uint16_t *)ptr));
  ptr += 2;

  packet->segment = *ptr;
  ptr++;

  packet->length = *ptr;
  ptr++;

  packet->technology = *ptr;
  ptr++;

  /* The subscriber number is 5 bytes. Since there is no uint40_t, use 5 uint8_t in sequential order */
  for (int i = 0; i < 5; i++) {
    packet->sub_no[i] = *ptr;
    ptr++;
  }

  if (*((uint16_t *)ptr) != ntohs(END_OF_PACKET)) {
    return -1;
  }

  return 1;
}

void pack_msg(uint8_t *buffer, struct packet *packet) {
  uint8_t *ptr = buffer;
  *((uint16_t *)ptr) = htons(START_OF_PACKET);
  ptr+=2;

  *ptr = packet->client_id;
  ptr++;

  *((uint16_t *) ptr) = htons(packet->msg_type);
  ptr+=2;

  *ptr = packet->segment;
  ptr++;

  *ptr = packet->length;
  ptr++;

  *ptr = packet->technology;
  ptr++;

  /* Subscriber number is 5 bytes. As part of the payload, put it in sequential order */
  for (int i= 0; i < 5; i++) {
    *ptr = packet->sub_no[i];
    ptr++;
  }

  *((uint16_t *)ptr) = htons(END_OF_PACKET);
}
