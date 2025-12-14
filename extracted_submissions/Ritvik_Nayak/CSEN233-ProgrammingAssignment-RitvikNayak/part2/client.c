#include "protocol.h"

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

void send_to_server(int sfd, uint8_t *buf, size_t size, struct packet *res) {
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

  ssize_t nread = read(sfd, buf, BUF_SIZE);
  if (nread < 0) {
    perror("read");
    exit(EXIT_FAILURE);
  }

  if (unpack_msg(buf, res) == -1) {
    fprintf(stderr, "bad response");
    return;
  }

  switch (res->msg_type) {
  case NOT_PAID:
    fprintf(stderr, "Error: you have not paid\n");
    break;
  case NOT_EXIST:
    fprintf(stderr,
            "Error: either the subscriber number doesn't exist, or the "
            "subscriber is not registered to use the specified technology\n");
    break;
  case ACC_OK:
    printf("Authorization successful\n");
    break;
  default:
    fprintf(stderr, "Unknown response type\n");
  }
}

int main(void) {
  int sfd, s;
  size_t size;
  ssize_t nread;
  struct addrinfo hints;
  struct addrinfo *result, *rp;

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_DGRAM;
  hints.ai_flags = AI_PASSIVE;
  hints.ai_protocol = IPPROTO_UDP;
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

  uint8_t buf[BUF_SIZE];
  struct packet res;

  /* Send a correct packet */
  struct packet req;
  req.client_id = 0x01;
  req.msg_type = ACC_PER;
  req.segment = 0x01;
  req.length = 0x06;
  req.technology = _4G;

  /* 4085546805 = 0x00F3847F35 */
  req.sub_no[0] = 0x00;
  req.sub_no[1] = 0xF3;
  req.sub_no[2] = 0x84;
  req.sub_no[3] = 0x7F;
  req.sub_no[4] = 0x35;

  pack_msg(buf, &req);
  send_to_server(sfd, buf, BUF_SIZE, &res);

  /* not paid */
  req.client_id = 0x02;
  req.technology = _3G;
  /* 4086668821 = 0x00F3959E15 */

  req.sub_no[2] = 0x95;
  req.sub_no[3] = 0x9E;
  req.sub_no[4] = 0x15;

  pack_msg(buf, &req);
  send_to_server(sfd, buf, BUF_SIZE, &res);

  /* Wrong technology */
  req.technology = _2G;
  pack_msg(buf, &req);
  send_to_server(sfd, buf, BUF_SIZE, &res);

  /* Unregistered number */
  req.sub_no[4] = 0x00;
  pack_msg(buf, &req);
  send_to_server(sfd, buf, BUF_SIZE, &res);

  /* Intentionally malformed requests for the server to drop */
  buf[0] = 0x00;
  send_to_server(sfd, buf, BUF_SIZE, &res);
}
