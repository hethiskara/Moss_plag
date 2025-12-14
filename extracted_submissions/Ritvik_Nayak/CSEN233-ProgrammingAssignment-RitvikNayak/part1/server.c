#include "protocol.h"

#include <netdb.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

uint8_t cur_segment[256];

int unpack_data(struct data_packet *data, uint8_t *buffer, ssize_t read) {
  uint8_t *ptr = buffer;

  if (*((uint16_t *)ptr) != ntohs(PACKET_START)) {
    return -1;
  }
  ptr += 2;

  data->client_id = *ptr;
  ptr++;

  if (*((uint16_t *)ptr) != ntohs(PACKET_DATA)) {
    return -2;
  }
  ptr += 2;

  data->segment = *ptr;

  /* Check for segment order */
  if (data->segment == 0 || cur_segment[data->client_id] == data->segment - 1) {
    cur_segment[data->client_id] = data->segment;
  } else if (cur_segment[data->client_id] == data->segment) {
    /* dupe packet */
    return -3;
  } else {
    /* out of order packet */
    return -4;
  }
  ptr++;

  data->length = *ptr;
  /* payload length is 9 bytes less than the buffer length */
  if (data->length != read - 9) {
    return -5;
  }
  ptr++;

  memcpy(data->payload, ptr, data->length);
  ptr += data->length;

  if (*((uint16_t *)ptr) != ntohs(PACKET_END)) {
    return -6;
  }

  return 1;
}

int pack_response(struct response_packet *res, uint8_t *buffer) {
  uint8_t *ptr = buffer;
  *((uint16_t *)ptr) = htons(PACKET_START);
  ptr += 2;
  *ptr = res->client_id;
  ptr++;
  *((uint16_t *)ptr) = htons(res->type);
  ptr += 2;

  /* If sending an error, need a reject code. Else, don't add anything */
  if (res->type == PACKET_REJECT) {
    *((uint16_t *)ptr) = htons(res->rej_code);
    ptr += 2;
  }
  *ptr = res->segment;
  ptr++;

  *((uint16_t *)ptr) = htons(PACKET_END);
  ptr += 2;
  return ptr - buffer;
}

int main(int argc, char *argv[]) {
  struct addrinfo hints;
  struct addrinfo *result, *rp;
  int sfd, s;

  struct sockaddr_storage peer_addr;
  socklen_t peer_addr_size;

  ssize_t nread;
  uint8_t buf[BUF_SIZE];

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

    /* might as well reuse s */
    s = 1;
    setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &s, sizeof(s));
    if (sfd == -1) {
      continue;
    }

    if (bind(sfd, rp->ai_addr, rp->ai_addrlen) == 0) {
      break; /*success*/
    }

    close(sfd);
  }
  freeaddrinfo(result);

  if (rp == NULL) {
    fprintf(stderr, "Could not bind\n");
    exit(EXIT_FAILURE);
  }

  struct data_packet packet;
  char payload[255];
  packet.payload = payload;
  int status;

  struct response_packet res;

  while (1) {
    peer_addr_size = sizeof(peer_addr);
    nread = recvfrom(sfd, buf, BUF_SIZE, 0, (struct sockaddr *)&peer_addr,
                     &peer_addr_size);
    if (nread == -1) {
      continue; /* Ignore failed read */
    }

    status = unpack_data(&packet, buf, nread);
    res.client_id = packet.client_id;
    res.segment = packet.segment;

    if (status == 1) {
      printf("Payload for Client %d Segment %d: %s\n", res.client_id,
             res.segment, packet.payload);
      res.type = PACKET_ACK;
    } else {
      res.type = PACKET_REJECT;
      switch (status) {
      case -1:
        fprintf(stderr, "Bad packet\n");
        break;
      case -2:
        fprintf(stderr, "Not a data packet\n");
        break;
      case -3:
        fprintf(stderr, "Client %d Segment %d: Duplicate packet\n",
                res.client_id, res.segment);
        res.rej_code = PACKET_REJ_DUP;
        break;
      case -4:
        fprintf(stderr, "Client %d Segment %d: Out of order packet\n",
                res.client_id, res.segment);
        res.rej_code = PACKET_REJ_OOS;
        break;
      case -5:
        fprintf(stderr, "Client %d Segment %d: Length mismatch\n",
                res.client_id, res.segment);
        res.rej_code = PACKET_REJ_LMM;
        break;
      case -6:
        fprintf(stderr, "Client %d Segment %d: End of packet missing\n",
                res.client_id, res.segment);
        res.rej_code = PACKET_REJ_EOPM;
        break;
      }
    }

    /* Use status = -1 to simulate a hung server */
    if (status == -1) {
      continue;
    }

    nread = pack_response(&res, buf);

    if (sendto(sfd, buf, nread, 0, (struct sockaddr *)&peer_addr,
               peer_addr_size) != nread) {
      fprintf(stderr, "Error sending response\n");
    }
  }

  return 0;
}
