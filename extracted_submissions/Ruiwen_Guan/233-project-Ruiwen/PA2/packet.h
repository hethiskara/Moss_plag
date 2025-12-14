// This is the library of the primitives and structs for PA2

#define START_ID 0xFFFF
#define END_ID 0xFFFF

#define DATA 0xFFF1
#define ACK 0xFFF2
#define REJECT 0xFFF3

#define REJECT_OUT_OF_SEQ 0xFFF4
#define REJECT_LEN_MISMATCH 0xFFF5
#define REJECT_END_MISSING 0xFFF6
#define REJECT_DUPLICATE 0xFFF7

#define ACC_PER 0xFFF8
#define NOT_PAID 0xFFF9
#define NOT_EXIST 0xFFFA
#define ACC_OK 0xFFFB

#define TECH_2G 0x02
#define TECH_3G 0x03
#define TECH_4G 0x04
#define TECH_5G 0x05

typedef struct
{
    unsigned short startID; // 2 bytes, so short
    unsigned char clientID;
    unsigned short type;
    unsigned char segNum; // the segment number
    unsigned char length;
    unsigned char tech; // the technology
    char subNum[11];    // stores the phone number
    unsigned short endID;
} Packet;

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
