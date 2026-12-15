// Copyright 2025-2026 Erdem Ersoy (eersoy93)
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <linux/kd.h>
#include <errno.h>
#include <stdio.h>
#include "../include/colors.h"
#include "../include/version.h"

#define CONSOLE_FONT_PATH "/usr/share/erdemOS/console.psf"
#define FONT_GLYPHS 256
#define FONT_HEIGHT 16
#define MAX_FONT_MAPPINGS 4096

static int write_all(int fd, const void *buffer, size_t length)
{
    const char *data = buffer;
    while (length > 0)
    {
        ssize_t written = write(fd, data, length);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0)
        {
            if (written == 0) errno = EIO;
            return -1;
        }
        data += written;
        length -= (size_t)written;
    }
    return 0;
}

static int read_font_word(FILE *font, unsigned short *value)
{
    int low = fgetc(font);
    int high = fgetc(font);
    if (low == EOF || high == EOF)
    {
        if (!ferror(font)) errno = EINVAL;
        return -1;
    }
    *value = (unsigned short)(low | (high << 8));
    return 0;
}

static int load_console_font(int fd)
{
    FILE *font = fopen(CONSOLE_FONT_PATH, "rb");
    if (font == NULL) return -1;

    unsigned char header[4];
    unsigned char glyphs[FONT_GLYPHS * 32] = {0};
    struct unipair mappings[MAX_FONT_MAPPINGS];
    size_t count = 0;
    const unsigned short required[] = {
        0x00c7, 0x00d6, 0x00dc, 0x00e7, 0x00e9, 0x00f6, 0x00fc,
        0x011e, 0x011f, 0x0130, 0x0131, 0x015e, 0x015f
    };
    int found[sizeof(required) / sizeof(required[0])] = {0};
    int ascii[95] = {0};

    if (fread(header, 1, sizeof(header), font) != sizeof(header))
    {
        if (!ferror(font)) errno = EINVAL;
        goto fail;
    }
    if (header[0] != 0x36 || header[1] != 0x04 ||
        header[2] != 0x02 || header[3] != FONT_HEIGHT)
    {
        errno = EINVAL;
        goto fail;
    }
    for (int glyph = 0; glyph < FONT_GLYPHS; glyph++)
    {
        if (fread(glyphs + glyph * 32, 1, FONT_HEIGHT, font) != FONT_HEIGHT)
        {
            if (!ferror(font)) errno = EINVAL;
            goto fail;
        }
    }
    for (int glyph = 0; glyph < FONT_GLYPHS; glyph++)
    {
        int sequence = 0;
        unsigned short value;
        for (;;)
        {
            if (read_font_word(font, &value) < 0) goto fail;
            if (value == 0xffff) break;
            if (value == 0xfffe)
            {
                sequence = 1;
                continue;
            }
            if (sequence) continue;
            if (count == MAX_FONT_MAPPINGS)
            {
                errno = EOVERFLOW;
                goto fail;
            }
            mappings[count].unicode = value;
            mappings[count++].fontpos = glyph;
            if (value >= 0x20 && value <= 0x7e) ascii[value - 0x20] = 1;
            for (size_t i = 0; i < sizeof(required) / sizeof(required[0]); i++)
            {
                if (value == required[i]) found[i] = 1;
            }
        }
    }
    for (size_t i = 0; i < sizeof(ascii) / sizeof(ascii[0]); i++)
    {
        if (!ascii[i])
        {
            errno = EINVAL;
            goto fail;
        }
    }
    for (size_t i = 0; i < sizeof(found) / sizeof(found[0]); i++)
    {
        if (!found[i])
        {
            errno = EINVAL;
            goto fail;
        }
    }
    if (fclose(font) != 0) return -1;

    struct console_font_op op = {
        .op = KD_FONT_OP_SET,
        .width = 8,
        .height = FONT_HEIGHT,
        .charcount = FONT_GLYPHS,
        .data = glyphs
    };
    struct unimapinit clear = {0};
    struct unimapdesc map = {
        .entry_ct = (unsigned short)count,
        .entries = mappings
    };
    if (ioctl(fd, KDFONTOP, &op) < 0 ||
        ioctl(fd, PIO_UNIMAPCLR, &clear) < 0 ||
        ioctl(fd, PIO_UNIMAP, &map) < 0)
    {
        return -1;
    }
    return 0;

fail:
    {
        int saved_errno = errno;
        fclose(font);
        errno = saved_errno;
        return -1;
    }
}

int main(void)
{
    // Enable UTF-8 output and clear the screen.
    const char clear[] = "\033%G\033[2J\033[H";
    if (write_all(STDOUT_FILENO, clear, sizeof(clear) - 1) != 0)
    {
        perror("init: cannot write console setup");
        return 1;
    }

    // Set console to Unicode (UTF-8) mode
    int console_fd = open("/dev/console", O_RDWR);
    if (console_fd < 0)
    {
        console_fd = open("/dev/tty", O_RDWR);
        if (console_fd < 0)
        {
            console_fd = open("/dev/tty0", O_RDWR);
        }
    }

    if (console_fd >= 0)
    {
        if (load_console_font(console_fd) < 0)
        {
            perror("init: cannot load console font");
        }
        if (ioctl(console_fd, KDSKBMODE, K_UNICODE) < 0)
        {
            perror("init: cannot enable Unicode keyboard mode");
        }
        close(console_fd);
    }
    else
    {
        perror("init: cannot open console");
    }

    // Print message
    const char msg[] = ERDEMOS_PRIMARY_COLOR "Welcome to erdemOS " ERDEMOS_VERSION "!\n";
    if (write_all(STDOUT_FILENO, msg, sizeof(msg) - 1) != 0)
    {
        perror("init: cannot write welcome message");
        return 1;
    }

    // Load English keyboard layout before starting shell
    pid_t kbd_pid = fork();
    if (kbd_pid == 0)
    {
        // Child process - load keyboard
        execl("/bin/loadkeys", "loadkeys", "us", NULL);
        perror("init: cannot execute loadkeys");
        _exit(1);
    }
    else if (kbd_pid > 0)
    {
        int status;
        pid_t child;
        while ((child = waitpid(kbd_pid, &status, 0)) < 0 && errno == EINTR)
        {
        }
        if (child < 0)
        {
            perror("init: cannot wait for loadkeys");
        }
        else if (WIFEXITED(status) && WEXITSTATUS(status) != 0)
        {
            fprintf(stderr, "init: loadkeys exited with status %d\n", WEXITSTATUS(status));
        }
        else if (WIFSIGNALED(status))
        {
            fprintf(stderr, "init: loadkeys terminated by signal %d\n", WTERMSIG(status));
        }
    }
    else
    {
        perror("init: cannot start loadkeys");
    }

    while (1)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            execl("/bin/ersh", "ersh", "--init-shell", NULL);
            perror("init: cannot execute ersh");
            _exit(1);
        }
        if (pid < 0)
        {
            perror("init: cannot start ersh");
            sleep(1);
            continue;
        }

        for (;;)
        {
            int status;
            pid_t child = waitpid(-1, &status, 0);
            if (child == pid)
            {
                if (WIFEXITED(status))
                {
                    fprintf(stderr, "init: shell exited with status %d; restarting\n", WEXITSTATUS(status));
                }
                else if (WIFSIGNALED(status))
                {
                    fprintf(stderr, "init: shell terminated by signal %d; restarting\n", WTERMSIG(status));
                }
                else
                {
                    fprintf(stderr, "init: shell terminated; restarting\n");
                }
                break;
            }
            if (child < 0 && errno != EINTR)
            {
                if (errno == ECHILD)
                {
                    perror("init: cannot wait for child");
                    break;
                }
                perror("init: cannot wait for child");
                sleep(1);
            }
        }

        sleep(1);
    }
}
