#ifndef PROTOCOL_H_
#define PROTOCOL_H_

#include <stdint.h>

/* The longest packet size is 264 bytes + \0 */
#define BUF_SIZE 265
#define PAYLOAD_SIZE 255

#define PORT "8221"

#define PACKET_START 0xFFFF
#define PACKET_END 0xFFFF

enum packet_type {
  PACKET_DATA = 0xFFF1,
  PACKET_ACK = 0xFFF2,
  PACKET_REJECT = 0xFFF3
};

enum packet_rej {
  PACKET_REJ_OOS = 0xFFF4, /* The packet was received out of sequence */
  PACKET_REJ_LMM =
      0xFFF5, /* The packet was not the length given in the length segment */
  PACKET_REJ_EOPM = 0xFFF6, /* PACKET_END was not received */
  PACKET_REJ_DUP = 0xFFF7   /* The packet is a duplicate */
};

struct data_packet {
  uint8_t client_id;
  uint8_t segment;
  uint8_t length;
  char *payload;
};

struct response_packet {
  uint8_t client_id;
  enum packet_type type;
  enum packet_rej rej_code;
  uint8_t segment;
};

#endif // PROTOCOL_H_
