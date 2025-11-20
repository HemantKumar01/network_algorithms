#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <assert.h>

#include "commonh.h"

#define PROBLEM1

int send_ack_frame(int fd, int seqn);
int send_data_frame(int fd, int seqn, char data);
int send_packet(int fd, uint8_t* buffer, uint32_t size, FrameType type);

// routine to send the acknowledgement
int send_ack_frame(int fd, int seqn) {
  ACK ack;
  ack.seqn = seqn;
  return send_packet(fd, (uint8_t*)&ack, ACK_SIZE, FRAME_ACK);
}

// keeping data as simple character for now
int send_data_frame(int fd, int seqn, char data) {
  FrameData fdata;
  fdata.seqn = seqn;
  fdata.data = data;
  return send_packet(fd, (uint8_t*)&fdata, FRAME_DATA_SIZE, FRAME_DATA);
}

int get_packet(int fd, Frame* frame) {
  if (frame == NULL) {
    return -1;
  } 

  return recv(fd, frame, FRAME_SIZE, 0);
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
    printf("Frame sent successfully. (%d bytes)\n", ret);
  } else {
    printf("Failed to send the frame.\n");
  }

  return ret;
}

#define WINDOW_LENGTH 4

int test_send_data(int fd) {
    Sender sender;
    sender.cur = 0;
    char msg[] = "Hello from the server, I am sending the data.";
    int len = strlen(msg);
  
    sender.data = msg;
    sender.len = len;
    sender.winlen = WINDOW_LENGTH;
    sender.state = SENDER_READY;
    sender.seqn = 0;
    while (1) {
      if (sender.state == SENDER_READY) {
        // try to send the data
        if (send_data_frame(fd, sender.seqn, sender.data[sender.cur]) == FRAME_SIZE) {
          sender.state = SENDER_WAITING;
        }
      } else {
          Frame frame;
          while (get_packet(fd, &frame) != FRAME_SIZE) {
            printf("waiting for the ACK...\n");
            sleep(1);
          }
          // update the sender state
          if (frame.type == FRAME_ACK) {
            printf("ACK received...\n");
            ACK* ack = (ACK*)frame.content;
            if (ack->seqn == sender.seqn) {
              printf("ACK seqn matched...\n");
              sender.cur += 1;
              sender.seqn = (sender.seqn + 1) % MSEQ;
              if (sender.cur == sender.len) {
                // stop sending after completion
                break;
              }
              printf("Sender moving ahead...\n");
              sender.state = SENDER_READY;
            } else {
              printf("seqn number mismatch...\n");
            }
          } else {
            printf("invalid frame received...\n");
          }
      }
      sleep(1);
    }
}

int test_send_data_gbn(int fd) {
    Sender sender;
    sender.cur = 0;
    char msg[] = "Hello from the server, I am sending the data.";
    int len = strlen(msg);
  
    sender.data = msg;
    sender.len = len;
    sender.winlen = WINDOW_LENGTH;
    sender.state = SENDER_READY;
    sender.seqn = 0;
    while (1) {
      if (sender.state == SENDER_READY) {
        // send all the data uptill the window length
        int i = 0;
        while (i < sender.winlen && sender.cur + i < sender.len) {
          if (send_data_frame(fd, (sender.seqn + i) % MSEQ, sender.data[sender.cur + i]) == FRAME_SIZE) {
            i += 1;
          }
        }
        printf("All frames in the window sent...\n");
        sender.state = SENDER_WAITING;
      } else {
          Frame frame;
          while (get_packet(fd, &frame) != FRAME_SIZE) {
            printf("waiting for the ACK...\n");
            sleep(1);
          }
          // update the sender state
          if (frame.type == FRAME_ACK) {
            printf("ACK received...\n");
            ACK* ack = (ACK*)frame.content;
            int diff = MSEQ - sender.seqn;
            int relseqn = (diff + ack->seqn) % MSEQ;
            int reldiff = relseqn + 1;

            sender.cur += reldiff;
            sender.seqn = (ack->seqn + reldiff) % MSEQ;
            if (sender.cur == sender.len) {
                // stop sending after completion
              break;
            }
            printf("Sender moving ahead...\n");
            sender.state = SENDER_READY;
          } else {
            printf("invalid frame received...\n");
          }
      }
      sleep(1);
    }
}

int main(){

  char *ip = "127.0.0.1";
  int port = 5566;

  int server_sock, client_sock;
  struct sockaddr_in server_addr, client_addr;
  socklen_t addr_size;
  char buffer[1024];
  int n;

  server_sock = socket(AF_INET, SOCK_STREAM, 0);
  if (server_sock < 0){
    perror("[-]Socket error");
    exit(1);
  }
  printf("[+]TCP server socket created.\n");

  memset(&server_addr, '\0', sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = port;
  server_addr.sin_addr.s_addr = inet_addr(ip);

  n = bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
  if (n < 0){
    perror("[-]Bind error");
    exit(1);
  }
  printf("[+]Bind to the port number: %d\n", port);

  listen(server_sock, 5);
  printf("Listening...\n");

  while(1){
    addr_size = sizeof(client_addr);
    client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &addr_size);
    printf("[+]Client connected.\n");

    // clear the buffer
    bzero(buffer, sizeof(buffer));
    // receive the data
    recv(client_sock, buffer, sizeof(buffer), 0);
    // parse the data
    bzero(buffer, 1024);
    printf("Client: %s\n", buffer);

    bzero(buffer, 1024);
    strcpy(buffer, "HI, THIS IS SERVER. HAVE A NICE DAY!!!");
    printf("Server: %s\n", buffer);
    send(client_sock, buffer, strlen(buffer), 0);

#ifdef PROBLEM1
    test_send_data(client_sock);
#else
    test_send_data_gbn(client_sock);
#endif

    close(client_sock);
    printf("[+]Client disconnected.\n\n");

  }

  return 0;
}