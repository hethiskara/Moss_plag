#include "protocol.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

struct timeval tv;
fd_set readfds;
struct data_packet packet;
struct response_packet res;
uint8_t buf[BUF_SIZE];

int pack_data(struct data_packet *data, uint8_t *buffer) {
  uint8_t *ptr = buffer;

  *((uint16_t *)ptr) = htons(PACKET_START);
  ptr += 2;

  *ptr = data->client_id;
  ptr++;

  *((uint16_t *)ptr) = htons(PACKET_DATA);
  ptr += 2;

  *ptr = data->segment;
  ptr++;

  *ptr = data->length;
  ptr++;

  memcpy(ptr, data->payload, data->length);
  ptr += data->length;

  *((uint16_t *)ptr) = htons(PACKET_END);
  ptr += 2;

  return ptr - buffer;
}

int unpack_response(struct response_packet *res, uint8_t *buffer) {
  uint8_t *ptr = buffer;

  if (*((uint16_t *)ptr) != ntohs(PACKET_START)) {
    return -1;
  }
  ptr += 2;

  res->client_id = *ptr;
  ptr++;

  res->type = ntohs(*((uint16_t *)ptr));
  ptr += 2;

  if (res->type == PACKET_REJECT) {
    res->rej_code = ntohs(*((uint16_t *)ptr));
    ptr += 2;
  }

  res->segment = *ptr;
  ptr++;

  if (*((uint16_t *)ptr) != ntohs(PACKET_END)) {
    return -2;
  }

  return 1;
}

void send_to_server(int sfd, size_t size) {

  int timer = 3;
  for (timer = 3; timer > 0; timer--) {
    if (write(sfd, buf, size) != size) {
      fprintf(stderr, "partial/failed write\n");
      exit(EXIT_FAILURE);
    }

    FD_SET(sfd, &readfds);
    tv.tv_sec = 3;

    if (select(sfd + 1, &readfds, NULL, NULL, &tv) == 1) {
      break; /* We got a response */
    }
  }
  if (timer == 0) {
    fprintf(stderr, "Server does not respond\n");
    close(sfd);
    exit(EXIT_FAILURE);
  }

  ssize_t nread = read(sfd, buf, 255);
  if (nread == -1) {
    perror("read");
    exit(EXIT_FAILURE);
  }

  int status = unpack_response(&res, buf);
  if (status < 0) {
    fprintf(stderr, "bad response");
  }

  if (res.type == PACKET_ACK) {
    printf("Recieved ack for Segment %d\n", res.segment);
  } else {
    char *error;
    switch (res.rej_code) {
    case PACKET_REJ_DUP:
      error = "Duplicate packet";
      break;
    case PACKET_REJ_EOPM:
      error = "Missing end of packet";
      break;
    case PACKET_REJ_LMM:
      error = "Length mismatch";
      break;
    case PACKET_REJ_OOS:
      error = "Packets arrived out of sequence";
      break;
    }
    fprintf(stderr, "Recieved error %X: %s\n", res.rej_code, error);
  }
}

int main(int argc, char *argv[]) {
  int sfd, s;
  size_t size;
  ssize_t nread;
  struct addrinfo hints;
  struct addrinfo *result, *rp;

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;     /* Allow IPv4 or IPv6 */
  hints.ai_socktype = SOCK_DGRAM;  /* Datagram socket */
  hints.ai_flags = AI_PASSIVE;     /* For wildcard IP address */
  hints.ai_protocol = IPPROTO_UDP; /* UDP */
  hints.ai_canonname = NULL;
  hints.ai_addr = NULL;
  hints.ai_next = NULL;

  s = getaddrinfo(NULL, PORT, &hints, &result);
  if (s != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(s));
    exit(EXIT_FAILURE);
  }

  for (rp = result; rp != NULL; rp = rp->ai_next) {
    sfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);

    if (sfd == -1) {
      continue;
    }

    if (connect(sfd, rp->ai_addr, rp->ai_addrlen) != -1) {
      break; /* Success */
    }

    close(sfd);
  }

  freeaddrinfo(result);

  if (rp == NULL) {
    fprintf(stderr, "Could not connect\n");
    exit(EXIT_FAILURE);
  }

  packet.client_id = 1;
  packet.payload = "hello";
  packet.length = 6;

  int status;

  for (int i = 0; i < 5; i++) {
    packet.segment = i;

    size = pack_data(&packet, buf);
    send_to_server(sfd, size);
  }

  /* Intentionally bad packets */
  for (int i = 5; i < 10; i++) {

    if (i == 5) {
      /* Should be a normal packet */
      packet.segment = 5;
      packet.length = 6;
    } else if (i == 6) {
      /* Out of sequence packet */
      packet.segment = 8;
      packet.length = 6;
    } else if (i == 7) {
      /* length mismatch, previous packet does not increment counter, handled
       * later */
      packet.segment = 6;
      packet.length = 6;
    } else if (i == 8) {
      /* EOF missing */
      packet.segment = 7;
      packet.length = 6;
    } else if (i == 9) {
      /* duplicate packet, fix prev segment, since it did not increment
         counter */
      packet.length = 6;
    }

    size = pack_data(&packet, buf);
    if (i == 8) {
      buf[6] = 4;
      size -= 2;
    } else if (i == 7) {
      /* modify buffer to change length value */
      buf[6] = 1;
    }

    send_to_server(sfd, size);
  }

  /* Simulate a hung server */
  memcpy(buf, "hello", 6);
  send_to_server(sfd, 6);

  // printf("Received %zd bytes: %hhn\n", nread, buf);

  return 0;
}
