// Pinaki Raj
// scu_id:07700025857
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PORT 8080
#define SERVER_IP "127.0.0.1"
#define START_OF_PACKET 0xFFFF
#define END_OF_PACKET 0xFFFF

#define ACCESS_OK 0XFFFB
#define NOT_PAID 0XFFF9
#define NOT_EXIST 0XFFFA

struct DataPacket
{
  uint16_t startOfPacketID;    // 2 bytes
  uint8_t clientID;            // 1 byte
  uint16_t accPer;             // 2 bytes
  uint8_t segmentNo;           // 1 byte
  uint8_t length;              // 1 bytes
  uint8_t technology;          // 1 byte
  uint32_t sourceSubscriberNo; // 4 bytes
  uint16_t endOfPacketID;      // 2 bytes
};

typedef struct
{
  uint8_t clientID;
  uint8_t technology;
  uint32_t subscriberNo;
} TestCase;

TestCase readInputLine(FILE *file)
{
  TestCase testCase = {0, 0, 0};
  char line[512];

  if (fgets(line, sizeof(line), file))
  {
    // Skip comments and empty lines
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\r')
    {
      return readInputLine(file); // Recursively skip to next valid line
    }

    // Parse: clientID,technology,subscriberNo
    sscanf(line, "%hhu,%hhu,%u", &testCase.clientID, &testCase.technology, &testCase.subscriberNo);
  }

  return testCase;
}

void sendRequest(int sockfd, struct sockaddr_in *serverAddr, uint8_t clientID,
                 uint8_t technology, uint32_t subscriberNo)
{

  int retries = 0;
  struct timeval tv;

  while (retries < 3)
  {

    struct DataPacket send_pkt, recv_pkt;
    socklen_t addr_size = sizeof(*serverAddr);

    send_pkt.startOfPacketID = START_OF_PACKET;
    send_pkt.segmentNo = 0;
    send_pkt.length = 4; // 4 bytes for uint32_t sourceSubscriberNo
    send_pkt.clientID = clientID;
    send_pkt.accPer = 0XFFF8; // Access request
    send_pkt.technology = technology;
    send_pkt.sourceSubscriberNo = subscriberNo;
    send_pkt.endOfPacketID = END_OF_PACKET;

    sendto(sockfd, &send_pkt, sizeof(send_pkt), 0,
           (struct sockaddr *)serverAddr, addr_size);
    tv.tv_sec = 3;
    tv.tv_usec = 0;

    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    ssize_t n = recvfrom(sockfd, &recv_pkt, sizeof(recv_pkt), 0,
                         (struct sockaddr *)serverAddr, &addr_size);
    if (n > 0)
    {
      printf("\nClientID: %u | Tech: %u | Subscriber: %u\n", clientID, technology, subscriberNo);
      printf("Server Response: 0x%X | Subscriber: %u\n", recv_pkt.accPer, recv_pkt.sourceSubscriberNo);

      switch (recv_pkt.accPer)
      {
      case ACCESS_OK:
        printf("Access Granted\n");
        break;
      case NOT_PAID:
        printf("Not Paid\n");
        break;
      case NOT_EXIST:
        printf("Subscriber Not Found or Technology Mismatch\n");
        break;
      default:
        printf("Unknown Response\n");
      }
      break;
    }
    else
    {
      if (retries < 3)
        printf("Timeout waiting for ACK. Retrying (%d)...\n", retries);

      retries++;
    }
  }
  if (retries == 3)
    printf("Server does not respond\n");
}

int main()
{
  int sockfd;
  struct sockaddr_in serverAddr;

  // Open input file
  FILE *input_file = fopen("input.txt", "r");
  if (!input_file)
  {
    printf("Error: Could not open input.txt\n");
    return 1;
  }

  sockfd = socket(AF_INET, SOCK_DGRAM, 0);
  serverAddr.sin_family = AF_INET;
  serverAddr.sin_port = htons(PORT);
  inet_pton(AF_INET, SERVER_IP, &serverAddr.sin_addr);

  printf("UDP Client started.\n");
  printf("Reading test cases from input.txt...\n");

  // Read and process test cases from input file
  TestCase testCase;
  int caseNumber = 1;
  while ((testCase = readInputLine(input_file)).clientID != 0 ||
         testCase.technology != 0 ||
         testCase.subscriberNo != 0)
  {
    printf("\n=== Test Case %d ===\n", caseNumber);
    sendRequest(sockfd, &serverAddr, testCase.clientID, testCase.technology, testCase.subscriberNo);
    caseNumber++;
  }

  fclose(input_file);
  close(sockfd);
  printf("\nAll test cases completed.\n");
  return 0;
}
