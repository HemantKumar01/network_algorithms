// receiver

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <assert.h>

#include "commonh.h"

int send_ack_frame(int fd, int seqn);
int send_packet(int fd, uint8_t* buffer, uint32_t size, FrameType type);

// routine to send the acknowledgement
int send_ack_frame(int fd, int seqn) {
  ACK ack;
  ack.seqn = seqn;
  return send_packet(fd, (uint8_t*)&ack, ACK_SIZE, FRAME_ACK);
}

// routine to send the packet
int send_packet(int fd, uint8_t* buffer, uint32_t size, FrameType type) {
  assert(size <= FRAME_CONTENT_SIZE);
  Frame frame;
  frame.type = type;
  frame.size = size;
  memcpy(frame.content, buffer, size);
  // send the frame
  int ret;
  if ((ret = send(fd, &frame, FRAME_SIZE, 0)) == FRAME_SIZE) {
    printf("Frame sent successfully.\n");
  } else {
    printf("Failed to send the frame.\n");
  }

  return ret;
}

int get_packet(int fd, Frame* frame) {
  if (frame == NULL) {
    return -1;
  } 

  return recv(fd, frame, FRAME_SIZE, 0);
}

#define RECEIVER_MAX_BUFFER 1024
int test_receive(int fd) {
  char buffer[RECEIVER_MAX_BUFFER];
  Receiver receiver;
  receiver.cur = 0;
  receiver.maxlen = RECEIVER_MAX_BUFFER;
  receiver.data = buffer;

  while (1) {
    Frame frame;
    int ret;
    while ((ret = get_packet(fd, &frame)) != FRAME_SIZE) {
      // try to get the frame
      printf("waiting for frames... %d\n", ret);
    }
    printf("Frame received...\n");
    // frame received
    if (frame.type == FRAME_DATA) {
      printf("data found in frame...\n");
      FrameData *fdata = (FrameData*)frame.content;
      printf("Data [seqn=%d]: %c\n", fdata->seqn, fdata->data);
      // send the acknowledgement for the current seqn
      while (send_ack_frame(fd, fdata->seqn) != FRAME_SIZE) {
        printf("waiting to send ack for seq=%d...\n", fdata->seqn);
      }
      printf("ACK sent for seqn=%d\n", fdata->seqn);
    } else {
      printf("invalid frame type...\n");
    }
  }
}

int main(){

  char *ip = "127.0.0.1";
  int port = 5566;

  int sock;
  struct sockaddr_in addr;
  socklen_t addr_size;
  char buffer[1024];
  int n;

  sock = socket(AF_INET, SOCK_STREAM, 0);
  if (sock < 0){
    perror("[-]Socket error");
    exit(1);
  }
  printf("[+]TCP server socket created.\n");

  memset(&addr, '\0', sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_port = port;
  addr.sin_addr.s_addr = inet_addr(ip);

  while (!connect(sock, (struct sockaddr*)&addr, sizeof(addr)) == 0) {
    printf("Waiting for the server...\n");
    sleep(1);
  }
  printf("Connected to the server.\n");

  bzero(buffer, 1024);
  strcpy(buffer, "HELLO, THIS IS CLIENT.");
  printf("Client: %s\n", buffer);
  send(sock, buffer, strlen(buffer), 0);

  bzero(buffer, 1024);
  
  test_receive(sock);
  
  close(sock);
  printf("Disconnected from the server.\n");

  return 0;

}