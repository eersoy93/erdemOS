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

int main(void)
{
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
        // Set keyboard UTF-8 mode (K_UNICODE)
        ioctl(console_fd, KDSKBMODE, K_UNICODE);
        close(console_fd);
    }

    // Clear screen using ANSI escape code
    const char clear[] = "\033[2J\033[H";
    ssize_t ret = write(1, clear, sizeof(clear) - 1);
    if (ret < 0)
    {
        return 1;
    }

    // Print message
    const char msg[] = ERDEMOS_PRIMARY_COLOR "Welcome to erdemOS " ERDEMOS_VERSION "!\n";
    ret = write(1, msg, sizeof(msg) - 1);
    if (ret < 0)
    {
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
        while (waitpid(kbd_pid, NULL, 0) < 0)
        {
            if (errno != EINTR)
            {
                perror("init: cannot wait for loadkeys");
                break;
            }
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
            pid_t child = waitpid(-1, NULL, 0);
            if (child == pid)
            {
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

        fprintf(stderr, "init: shell exited; restarting\n");
        sleep(1);
    }
}
