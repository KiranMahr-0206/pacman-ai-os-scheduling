#include "pipe_communication.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

bool pipe_channel_create(PipeChannel *channel) {
    if (!channel) {
        return false;
    }
    int fds[2];
    if (pipe(fds) != 0) {
        channel->read_fd = -1;
        channel->write_fd = -1;
        channel->open = false;
        return false;
    }
    channel->read_fd = fds[0];
    channel->write_fd = fds[1];
    channel->open = true;
    return true;
}

void pipe_channel_attach(PipeChannel *channel, int read_fd, int write_fd) {
    if (!channel) {
        return;
    }
    channel->read_fd = read_fd;
    channel->write_fd = write_fd;
    channel->open = (read_fd >= 0 && write_fd >= 0);
}

int pipe_channel_read_line(PipeChannel *channel, char *buffer, size_t max_len) {
    if (!channel || !channel->open || !buffer || max_len < 2 || channel->read_fd < 0) {
        return -1;
    }

    size_t idx = 0;
    while (idx < max_len - 1) {
        char ch = '\0';
        ssize_t n = read(channel->read_fd, &ch, 1);
        if (n == 0) {
            // reaching end of pipe stream
            if (idx == 0) {
                return 0;
            }
            break;
        }
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (ch == '\n') {
            break;
        }
        if (ch != '\r') {
            buffer[idx++] = ch;
        }
    }
    buffer[idx] = '\0';
    return (int)idx;
}

bool pipe_channel_write_line(PipeChannel *channel, const char *message) {
    if (!channel || !channel->open || !message || channel->write_fd < 0) {
        return false;
    }

    size_t len = strlen(message);
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = write(channel->write_fd, message + sent, len - sent);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        sent += (size_t)n;
    }

    // appending message boundary newline if missing
    if (len == 0 || message[len - 1] != '\n') {
        char nl = '\n';
        while (write(channel->write_fd, &nl, 1) < 0) {
            if (errno != EINTR) {
                return false;
            }
        }
    }
    return true;
}

void pipe_channel_close(PipeChannel *channel) {
    if (!channel || !channel->open) {
        return;
    }
    if (channel->read_fd >= 0 && channel->read_fd != STDIN_FILENO) {
        close(channel->read_fd);
    }
    if (channel->write_fd >= 0 && channel->write_fd != STDOUT_FILENO) {
        close(channel->write_fd);
    }
    channel->read_fd = -1;
    channel->write_fd = -1;
    channel->open = false;
}
