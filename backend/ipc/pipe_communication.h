#ifndef PIPE_COMMUNICATION_H
#define PIPE_COMMUNICATION_H

#include <stdbool.h>
#include <stddef.h>

// wrapping bidirectional posix pipe file descriptors
typedef struct {
    int read_fd;
    int write_fd;
    bool open;
} PipeChannel;

// opening a pipe pair and returning read and write descriptors
bool pipe_channel_create(PipeChannel *channel);

// attaching existing file descriptors such as stdin and stdout
void pipe_channel_attach(PipeChannel *channel, int read_fd, int write_fd);

// reading one newline-delimited message with length validation
int pipe_channel_read_line(PipeChannel *channel, char *buffer, size_t max_len);

// writing one newline-terminated message safely
bool pipe_channel_write_line(PipeChannel *channel, const char *message);

// closing open descriptors cleanly
void pipe_channel_close(PipeChannel *channel);

#endif
