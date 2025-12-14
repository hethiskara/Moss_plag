#include "protocol.h"

#include <fcntl.h>
#include <netdb.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

/* Return values: 0, fine; 1, not paid; 2: not found / incorrect technology */
enum msg_type lookup(struct db_node *db, struct packet *packet, long sub_id) {
  while (db != NULL) {
    if (sub_id == db->entry.sub_no &&
        packet->technology == db->entry.technology) {
      if (db->entry.paid == true) {
        return ACC_OK;
      }
      return NOT_PAID;
    }
    db = db->next;
  }
  return NOT_EXIST;
}

int main(void) {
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

    s = 1;
    setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &s, sizeof(s));
    if (sfd == -1) {
      continue;
    }

    if (bind(sfd, rp->ai_addr, rp->ai_addrlen) == 0) {
      break;
    }

    close(sfd);
  }
  freeaddrinfo(result);

  if (rp == NULL) {
    fprintf(stderr, "Could not bind \n");
    exit(EXIT_FAILURE);
  }

  /* Populate the database */
  struct db_node *db = NULL;

  char *tmp = NULL;
  FILE *dbfile = fopen(DB_FILE, "r");

  if (dbfile == NULL) {
    fprintf(stderr, "Could not open database\n");
    exit(EXIT_FAILURE);
  }

  size_t tmp_s;

  /* Database is in [123-456-7890 0X X] format */
  while (getline(&tmp, &tmp_s, dbfile) > 16) {
    struct db_node *dbent = malloc(sizeof(struct db_node));
    char *line = tmp;

    /* Remove dashes, assuming format is actually correct */
    for (int i = 3; i < 6; i++) {
      line[i] = line[i + 1];
    }
    for (int i = 6; i < 10; i++) {
      line[i] = line[i + 2];
    }
    line[10] = '\0';

    dbent->entry.sub_no = atol(line);

    line = &tmp[13];
    line[2] = '\0';
    dbent->entry.technology = atoi(line);

    line = &tmp[16];
    dbent->entry.paid = (*line == '0') ? false : true;

    dbent->next = db;
    db = dbent;

    free(tmp);
    tmp = NULL;
  }

  struct packet req;
  struct packet res;
  enum msg_type status;

  while (1) {
    peer_addr_size = sizeof(peer_addr);
    nread = recvfrom(sfd, buf, BUF_SIZE, 0, (struct sockaddr *)&peer_addr,
                     &peer_addr_size);
    if (nread != 15) {
      /* The packet should be exactly 15 bytes. This also catches a failed read
       */
      continue;
    }

    /* If -1 is returned, the packet is malformed. Don't bother with it */
    if (unpack_msg(buf, &req) == -1) {
      fprintf(stderr, "Bad packet\n");
      continue;
    }

    /* Convert the array of 5 uint8_t to an int */
    long sub_no = 0;

    for (int i = 0; i < 4; i++) {
      sub_no += req.sub_no[i];
      sub_no <<= 8;
    }
    sub_no += req.sub_no[4];

    status = lookup(db, &req, sub_no);

    /* set up response */
    res.client_id = req.client_id;
    res.segment = req.segment;
    res.technology = req.technology;

    for (int i = 0; i < 5; i++) {
      res.sub_no[i] = req.sub_no[i];
    }

    res.msg_type = status;
    res.length = 0x06;

    pack_msg(buf, &res);

    if (sendto(sfd, buf, BUF_SIZE, 0, (struct sockaddr *)&peer_addr,
               peer_addr_size) != BUF_SIZE) {
      fprintf(stderr, "Error sending response\n");
    }
  }
}
