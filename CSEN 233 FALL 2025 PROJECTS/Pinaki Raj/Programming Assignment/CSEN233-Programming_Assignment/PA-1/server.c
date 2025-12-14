// Pinaki Raj
// scu_id:07700025857
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PORT 8080

// Packet constants
#define START_OF_PACKET_ID 0xFFFF
#define END_OF_PACKET_ID 0xFFFF

#define DATA 0xFFF1
#define ACK 0xFFF2
#define REJECT 0xFFF3

// Reject subcodes
#define REJECT_OUT_OF_SEQUENCE 0xFFF4
#define REJECT_LENGTH_MISMATCH 0xFFF5
#define REJECT_END_MISSING 0xFFF6
#define REJECT_DUPLICATE_PACKET 0xFFF7
#define REJECT_UNKNOWN 0xFFF8

#pragma pack(1)
typedef struct
{
  uint16_t start_id;
  uint8_t client_id;
  uint16_t type;
  uint8_t segment_no;
  uint8_t length;
  char payload[255];
  uint16_t end_id;
} DataPacket;

typedef struct
{
  uint16_t start_id;
  uint8_t client_id;
  uint16_t type;
  uint8_t received_segment_no;
  uint16_t end_id;
} AckPacket;

typedef struct
{
  uint16_t start_id;
  uint8_t client_id;
  uint16_t type;
  uint16_t sub_code;
  uint8_t received_segment_no;
  uint16_t end_id;
} RejectPacket;
#pragma pack()

// --------------------------------------------------------
// Send ACK
// --------------------------------------------------------
void sendAck(int sockfd, struct sockaddr_in *cliaddr, socklen_t len,
             uint8_t client_id, uint8_t segment_no)
{

  AckPacket ack;
  ack.start_id = START_OF_PACKET_ID;
  ack.client_id = client_id;
  ack.type = ACK;
  ack.received_segment_no = segment_no;
  ack.end_id = END_OF_PACKET_ID;

  sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr *)cliaddr, len);

  printf("ACK sent for segment %u\n", segment_no);
}

// --------------------------------------------------------
// Send Reject Packet in HOST BYTE ORDER
// --------------------------------------------------------
void sendReject(int sockfd, struct sockaddr_in *cliaddr, socklen_t len,
                uint8_t client_id, uint8_t segment_no,
                uint16_t sub_code)
{

  RejectPacket rej;
  rej.start_id = START_OF_PACKET_ID;
  rej.client_id = client_id;
  rej.type = REJECT;
  rej.sub_code = sub_code;
  rej.received_segment_no = segment_no;
  rej.end_id = END_OF_PACKET_ID;

  sendto(sockfd, &rej, sizeof(rej), 0, (struct sockaddr *)cliaddr, len);

  switch (sub_code)
  {
  case REJECT_OUT_OF_SEQUENCE:
    printf("REJECT (Out of Sequence) for segment %u\n", segment_no);
    break;
  case REJECT_LENGTH_MISMATCH:
    printf("REJECT (Length Mismatch) for segment %u\n", segment_no);
    break;
  case REJECT_END_MISSING:
    printf("REJECT (End Missing) for segment %u\n", segment_no);
    break;
  case REJECT_DUPLICATE_PACKET:
    printf("REJECT (Duplicate Packet) for segment %u\n", segment_no);
    break;
  }
}

// --------------------------------------------------------
// Packet Validation (HOST BYTE ORDER)
// --------------------------------------------------------
int checkPacket(DataPacket *pkt, int expected_segment,
                int sockfd, struct sockaddr_in *cliaddr, socklen_t len)
{

  // Validate start ID
  if (pkt->start_id != START_OF_PACKET_ID)
    return 0;

  // End of Packet Missing
  if (pkt->end_id != END_OF_PACKET_ID)
  {
    sendReject(sockfd, cliaddr, len, pkt->client_id, pkt->segment_no, REJECT_END_MISSING);
    return 0;
  }

  // Duplicate Packet
  if (pkt->segment_no < expected_segment)
  {
    sendReject(sockfd, cliaddr, len, pkt->client_id, pkt->segment_no, REJECT_DUPLICATE_PACKET);
    return 0;
  }

  // Out of Sequence
  if (pkt->segment_no > expected_segment)
  {
    sendReject(sockfd, cliaddr, len, pkt->client_id, pkt->segment_no, REJECT_OUT_OF_SEQUENCE);
    return 0;
  }

  // Length Mismatch
  if (pkt->length != strlen(pkt->payload))
  {
    sendReject(sockfd, cliaddr, len, pkt->client_id, pkt->segment_no, REJECT_LENGTH_MISMATCH);
    return 0;
  }

  return 1; // valid
}

// --------------------------------------------------------
// MAIN SERVER LOOP
// --------------------------------------------------------
int main()
{
  int sockfd;
  struct sockaddr_in servaddr, cliaddr;
  socklen_t len = sizeof(cliaddr);
  DataPacket recv_pkt;
  int expected_segment = 0;

  sockfd = socket(AF_INET, SOCK_DGRAM, 0);
  if (sockfd < 0)
  {
    perror("Socket creation failed");
    exit(1);
  }

  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = INADDR_ANY;
  servaddr.sin_port = htons(PORT); // ONLY port must be htons()

  if (bind(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0)
  {
    perror("Bind failed");
    close(sockfd);
    exit(1);
  }

  printf("Server started... listening on port %d\n", PORT);

  while (1)
  {
    ssize_t n = recvfrom(sockfd, &recv_pkt, sizeof(recv_pkt), 0,
                         (struct sockaddr *)&cliaddr, &len);
    if (n < 0)
    {
      perror("recvfrom failed");
      continue;
    }

    printf("\nReceived packet %u | Client ID: %u | Len: %u | Payload: %s\n",
           recv_pkt.segment_no, recv_pkt.client_id,
           recv_pkt.length, recv_pkt.payload);

    if (checkPacket(&recv_pkt, expected_segment, sockfd, &cliaddr, len))
    {
      sendAck(sockfd, &cliaddr, len, recv_pkt.client_id, recv_pkt.segment_no);
      expected_segment++;
      printf("Expected segment updated to %d\n", expected_segment);
    }

    printf("-----------------------------------------------------------\n");
  }

  close(sockfd);
  return 0;
}
