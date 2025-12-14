// Pinaki Raj
// scu_id:07700025857
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <arpa/inet.h>
#include <errno.h>
#include <unistd.h>
#include <sys/time.h>

#define PORT 8080

#define START_OF_PACKET_ID 0xFFFF
#define END_OF_PACKET_ID 0xFFFF

#define DATA 0xFFF1
#define ACK 0xFFF2
#define REJECT 0xFFF3

#define REJECT_OUT_OF_SEQUENCE 0xFFF4
#define REJECT_LENGTH_MISMATCH 0xFFF5
#define REJECT_END_MISSING 0xFFF6
#define REJECT_DUPLICATE_PACKET 0xFFF7
#define REJECT_UNKNOWN 0xFFF8

static const char *reject_reason(uint16_t sub_code)
{
  switch (sub_code)
  {
  case REJECT_OUT_OF_SEQUENCE:
    return "Out of Sequence";
  case REJECT_LENGTH_MISMATCH:
    return "Length Mismatch";
  case REJECT_END_MISSING:
    return "End Missing";
  case REJECT_DUPLICATE_PACKET:
    return "Duplicate Packet";
  case REJECT_UNKNOWN:
    return "Unknown Packet";
  default:
    return "Unrecognized";
  }
}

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

// ------------------------------------------------------
// Read input file and process data
// ------------------------------------------------------
typedef struct
{
  uint8_t segment_no;
  char message[256];
  uint8_t length;
} InputEntry;

InputEntry read_input_line(FILE *file)
{
  char line[512];

  while (fgets(line, sizeof(line), file))
  {
    char *cursor = line;
    while (*cursor && isspace((unsigned char)*cursor))
      cursor++;

    if (*cursor == '\0' || *cursor == '\n')
      continue;

    if (*cursor == '/' || *cursor == '#')
      continue;

    unsigned int segment_temp = 0;
    unsigned int length_temp = 0;
    char message_buf[256] = "";

    int matched = sscanf(cursor, "%u,%255[^,\n],%u", &segment_temp, message_buf, &length_temp);
    if (matched == 3)
    {
      size_t msg_len = strlen(message_buf);
      while (msg_len > 0 && isspace((unsigned char)message_buf[msg_len - 1]))
        message_buf[--msg_len] = '\0';

      InputEntry entry = {
          .segment_no = (uint8_t)segment_temp,
          .length = (uint8_t)length_temp};

      strncpy(entry.message, message_buf, sizeof(entry.message));
      entry.message[sizeof(entry.message) - 1] = '\0';
      return entry;
    }
  }

  return (InputEntry){
      .segment_no = UINT8_MAX,
      .message = "",
      .length = 0};
}

// ------------------------------------------------------
// Create packet
// ------------------------------------------------------
DataPacket create_packet(uint8_t client_id, uint8_t seg_no, const char *msg,
                         uint8_t declared_length, int include_end_id)
{
  DataPacket pkt = {
      .start_id = START_OF_PACKET_ID,
      .client_id = client_id,
      .type = DATA,
      .segment_no = seg_no,
      .length = declared_length,
  };

  strcpy(pkt.payload, msg);

  pkt.end_id = include_end_id ? END_OF_PACKET_ID : 0;

  return pkt;
}

// ------------------------------------------------------
// Send packet with retry logic
// ------------------------------------------------------
int send_with_retry(int sockfd, struct sockaddr_in *servaddr, DataPacket *pkt, socklen_t len)
{
  struct timeval tv = {.tv_sec = 3, .tv_usec = 0};
  setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

  uint8_t buf[sizeof(RejectPacket)];
  int retries = 0;

  while (retries < 3)
  {
    sendto(sockfd, pkt, sizeof(*pkt), 0, (struct sockaddr *)servaddr, len);
    printf("Sent packet %hhu | Payload: %s | Length: %hhu\n",
           pkt->segment_no, pkt->payload, pkt->length);

    ssize_t n = recvfrom(sockfd, buf, sizeof(buf), 0, NULL, NULL);

    if (n > 0)
    {
      // Server responded - check what type of response
      uint16_t type = ((AckPacket *)buf)->type;

      if (type == ACK)
      {
        AckPacket *ack = (AckPacket *)buf;
        printf("ACK received for segment %hhu\n", ack->received_segment_no);
        return 1; // Success - got ACK
      }
      else if (type == REJECT)
      {
        RejectPacket *rej = (RejectPacket *)buf;
        const char *reason = reject_reason(rej->sub_code);
        printf("REJECT received for segment %hhu, sub_code=0x%04X (%s)\n",
               rej->received_segment_no, rej->sub_code, reason);

        return 1; // Server rejected - don't retry
      }
      else
      {
        printf("Unknown response type 0x%04X\n", type);
        return 1; // Unknown response - don't retry
      }
    }

    retries++;
    // No response (timeout) - retry if we haven't reached max retries
    if (retries < 3)
      printf("Timeout waiting for response. Retrying (%d)...\n", retries);
  }

  printf("Server does not respond\n");
  return 0;
}

// ------------------------------------------------------
// Read ACK/REJECT for error packets
// ------------------------------------------------------
void read_response(int sockfd)
{
  uint8_t buf[sizeof(RejectPacket)];

  ssize_t len = recvfrom(sockfd, buf, sizeof(buf), 0, NULL, NULL);
  if (len <= 0)
    return;

  uint16_t type = ((AckPacket *)buf)->type;

  if (type == ACK)
  {
    AckPacket *ack = (AckPacket *)buf;
    printf("ACK start=0x%04X client=%hhu type=0x%04X seg=%hhu end=0x%04X\n",
           ack->start_id, ack->client_id, ack->type,
           ack->received_segment_no, ack->end_id);
  }
  else if (type == REJECT)
  {
    RejectPacket *rej = (RejectPacket *)buf;
    const char *reason = reject_reason(rej->sub_code);
    printf("REJECT start=0x%04X client=%hhu type=0x%04X sub=0x%04X (%s) seg=%hhu end=0x%04X\n",
           rej->start_id, rej->client_id, rej->type,
           rej->sub_code, reason, rej->received_segment_no, rej->end_id);
  }
  else
  {
    printf("Unknown response type (%zd bytes)\n", len);
  }
}

// ------------------------------------------------------
// Main
// ------------------------------------------------------
int main()
{
  int sockfd;
  struct sockaddr_in servaddr;
  socklen_t len = sizeof(servaddr);

  // Open input file
  FILE *input_file = fopen("input.txt", "r");
  if (!input_file)
  {
    printf("Error: Could not open input.txt\n");
    return 1;
  }

  sockfd = socket(AF_INET, SOCK_DGRAM, 0);
  if (sockfd < 0)
  {
    perror("Socket failed");
    fclose(input_file);
    exit(1);
  }

  servaddr.sin_family = AF_INET;
  servaddr.sin_port = htons(PORT);
  servaddr.sin_addr.s_addr = inet_addr("127.0.0.1");

  printf("Client started. Processing input data and sending packets...\n");

  // Read and send all packets from input file
  printf("\nSending packets from input file...\n");

  int packet_count = 0;
  InputEntry entry;
  while ((entry = read_input_line(input_file)).segment_no != UINT8_MAX)
  {
    printf("\n\n");
    // Check for special error simulation cases
    int include_end_id = 1;

    if (strstr(entry.message, "Missing End ID") != NULL)
    {
      // Missing end ID for segment 8
      include_end_id = 0;
      printf("Packet[%d]: Segment=%hhu, Message='%s'\n",
             packet_count + 1, entry.segment_no, entry.message);
    }

    else
    {
      printf("Packet[%d]: Segment=%hhu, Message='%s'\n",
             packet_count + 1, entry.segment_no, entry.message);
    }

    DataPacket pkt = create_packet(1, entry.segment_no, entry.message,
                                   entry.length, include_end_id);

    // For ALL packets, use retry logic with 3 attempts and 3-second timeout
    int success = send_with_retry(sockfd, &servaddr, &pkt, len);
    if (!success)
    {
      printf("Failed to get response after 3 retries for segment %hhu\n", pkt.segment_no);
    }
    packet_count++;
  }

  printf("\nClient done.\n");

  // Clean up
  fclose(input_file);
  close(sockfd);
  return 0;
}
