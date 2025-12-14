#ifndef PROTOCOL_H_
#define PROTOCOL_H_

#include <stdint.h>
#include <stdbool.h>

#define BUF_SIZE 15
#define PORT "8222"

#define START_OF_PACKET 0xFFFF
#define END_OF_PACKET 0xFFFF

#define DB_FILE "Verification_Database.txt"

enum technology {
  _2G = 0x02,
  _3G = 0x03,
  _4G = 0x04,
  _5G = 0x05
};

enum msg_type {
  ACC_PER = 0xFFF8, /* Client is trying to access */
  NOT_PAID = 0xFFF9, /* Subscriber has not paid */
  NOT_EXIST = 0xFFFA, /* Either subscriber does not exist, or the subscriber is using the wrong technology */
  ACC_OK = 0xFFFB /* Subscriber has paid and is allowed to use specified technology */
};

struct packet {
  uint8_t client_id; /* ID of the client, not the subscriber number */
  enum msg_type msg_type;
  uint8_t segment; /*  */
  uint8_t length; /* Length should always 6 bytes: 1 for technology and 5 for source_no */
  enum technology technology;
  uint8_t sub_no[5]; /* subscriber number. Stored as an array since there is no uint40_t */
};

struct db_ent {
  long int sub_no; /* The dashes are removed */
  enum technology technology; /* The technology the subscriber is allowed to use */
  bool paid; /* Whether or not the subscriber has paid */
};

struct db_node {
  struct db_ent entry;
  struct db_node *next;
};

int unpack_msg(uint8_t *buffer, struct packet *packet);

void pack_msg(uint8_t *buffer, struct packet *packet);

#endif // PROTOCOL_H_
