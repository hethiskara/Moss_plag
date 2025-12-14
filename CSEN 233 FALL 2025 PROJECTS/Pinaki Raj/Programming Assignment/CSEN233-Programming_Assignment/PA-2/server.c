// Pinaki Raj
// scu_id:07700025857
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PORT 8080
#define START_OF_PACKET 0xFFFF
#define END_OF_PACKET 0xFFFF

#define ACCESS_OK 0XFFFB
#define NOT_PAID 0XFFF9
#define NOT_EXIST 0XFFFA

#define MAX_DB 100

struct DataPacket
{
  uint16_t startOfPacketID;    // 2 bytes
  uint8_t clientID;            // 1 byte
  uint16_t accPer;             // 2 bytes
  uint8_t segmentNo;           // 1 byte
  uint8_t length;              // 1 byte
  uint8_t technology;          // 1 byte
  uint32_t sourceSubscriberNo; // 4 bytes
  uint16_t endOfPacketID;      // 2 bytes
};

struct Subscriber
{
  uint32_t number;
  uint8_t technology;
  uint8_t paid;
};

// Global DB
struct Subscriber db[MAX_DB];
int db_count = 0;

// Load database once at server startup
int loadDatabase(const char *filename)
{
  FILE *fp = fopen(filename, "r");
  if (!fp)
  {
    perror("Failed to open database file");
    return -1;
  }

  db_count = 0;
  while (fscanf(fp, "%u %hhu %hhu", &db[db_count].number,
                &db[db_count].technology, &db[db_count].paid) == 3)
  {
    db_count++;
    if (db_count >= MAX_DB)
      break;
  }
  fclose(fp);
  printf("Loaded %d subscribers from database.\n", db_count);
  return 0;
}

// Verify subscriber in memory
uint16_t verifySubscriber(uint32_t subNo, uint8_t tech, uint8_t *reason)
{
  for (int i = 0; i < db_count; i++)
  {
    if (db[i].number == subNo)
    {
      if (db[i].technology != tech)
      {
        *reason = 2; // tech mismatch
        return NOT_EXIST;
      }
      if (db[i].paid == 0)
        return NOT_PAID;
      return ACCESS_OK;
    }
  }
  *reason = 1; // subscriber not found
  return NOT_EXIST;
}

int main()
{
  if (loadDatabase("Verification_Database.txt") != 0)
  {
    return 1; // exit if DB load fails
  }

  int sockfd;
  struct sockaddr_in serverAddr, clientAddr;
  socklen_t addr_size = sizeof(clientAddr);
  struct DataPacket recv_pkt, send_pkt;

  sockfd = socket(AF_INET, SOCK_DGRAM, 0);
  serverAddr.sin_family = AF_INET;
  serverAddr.sin_port = htons(PORT);
  serverAddr.sin_addr.s_addr = INADDR_ANY;

  if (bind(sockfd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0)
  {
    perror("Bind failed");
    return 1;
  }

  printf("Server running on port %d...\n", PORT);

  while (1)
  {
    recvfrom(sockfd, &recv_pkt, sizeof(recv_pkt), 0,
             (struct sockaddr *)&clientAddr, &addr_size);

    uint32_t subNo = recv_pkt.sourceSubscriberNo;
    uint8_t reason = 0;

    uint16_t result = verifySubscriber(subNo, recv_pkt.technology, &reason);

    // Zero out subscriber number if not found
    if (reason == 1)
      send_pkt.sourceSubscriberNo = 0;
    else
      send_pkt.sourceSubscriberNo = subNo;

    send_pkt.startOfPacketID = START_OF_PACKET;
    send_pkt.segmentNo = recv_pkt.segmentNo;
    send_pkt.length = 5; // Payload: technology(1) + sourceSubscriberNo(4) = 5 bytes
    send_pkt.clientID = recv_pkt.clientID;
    send_pkt.accPer = result;
    send_pkt.technology = recv_pkt.technology;
    send_pkt.endOfPacketID = END_OF_PACKET;

    sendto(sockfd, &send_pkt, sizeof(send_pkt), 0,
           (struct sockaddr *)&clientAddr, addr_size);

    printf("Processed subscriber %u, result: 0x%X, reason: %u\n", subNo, result, reason);
  }

  close(sockfd);
  return 0;
}
