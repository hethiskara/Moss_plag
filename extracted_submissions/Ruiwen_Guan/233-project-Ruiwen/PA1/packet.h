// This is the library of the primitives and structs

#define START_ID 0xFFFF
#define END_ID 0xFFFF

#define DATA 0xFFF1
#define ACK 0xFFF2
#define REJECT 0xFFF3

#define REJECT_OUT_OF_SEQ 0xFFF4
#define REJECT_LEN_MISMATCH 0xFFF5
#define REJECT_END_MISSING 0xFFF6
#define REJECT_DUPLICATE 0xFFF7

typedef struct
{
    unsigned short startID; // 2 bytes, so short
    unsigned char clientID;
    unsigned short type;  // could be DATA, ACK, REJECT
    unsigned char segNum; // the segment number
    unsigned char length;
    char payload[255];
    unsigned short endID;
} DataPacket;

typedef struct
{
    unsigned short startID;
    unsigned char clientID;
    unsigned short type;
    unsigned char segNum;
    unsigned short endID;
} AckPacket;

typedef struct
{
    unsigned short startID;
    unsigned char clientID;
    unsigned short type;
    unsigned short subcode;
    unsigned char segNum;
    unsigned short endID;
} RejectPacket;
