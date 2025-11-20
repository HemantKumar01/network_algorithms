#ifndef COMMONH_H
#define COMMONH_H

#include <stdint.h>

#define MSEQ 4 // max sequence number is 4 bit

// format for the frame
typedef struct __attribute__((packed)) {
    uint16_t seqn;
    char data;
} FrameData;

#define FRAME_DATA_SIZE sizeof(FrameData)

// acknowledgement for a particular sequence number
typedef struct __attribute__((packed)) {
    uint16_t seqn;
} ACK;

#define ACK_SIZE sizeof(ACK)

typedef enum {
    FRAME_ACK,
    FRAME_DATA
} FrameType;

#define FRAME_CONTENT_SIZE 256
typedef struct __attribute__((packed)) {
    FrameType type;
    uint32_t size;
    uint8_t content[FRAME_CONTENT_SIZE];
} Frame;

#define FRAME_SIZE sizeof(Frame)

typedef enum {
    SENDER_READY,
    SENDER_WAITING
} SenderState;

typedef struct {
    uint32_t cur; // current cursor in the buffer
    char *data; // pointer to the frames containing data
    uint32_t len;  // length of the buffer
    uint32_t winlen; // window length of the sender
    SenderState state; // state of the sender
    int seqn; // current sequence number
} Sender;

typedef struct {
    uint32_t cur; // current cursor of the buffer
    char* data; // pointer to the frames buffer
    uint32_t maxlen;
} Receiver;

#endif // COMMONH_H