#pragma once

#include <fcntl.h>
#include <stdexcept>
#include <sys/file.h>
#include <unistd.h>

class DatabaseLock {
public:
    DatabaseLock() {
        descriptor = open(".hanoi.lock", O_CREAT | O_RDWR | O_NOFOLLOW, 0600);
        if (descriptor < 0) {
            throw std::runtime_error("Не удалось открыть файл блокировки базы.");
        }
        if (flock(descriptor, LOCK_EX | LOCK_NB) != 0) {
            close(descriptor);
            throw std::runtime_error("Не удалось заблокировать базу. Проверь, не запущена ли другая копия.");
        }
    }

    ~DatabaseLock() {
        close(descriptor);
    }

    DatabaseLock(const DatabaseLock&) = delete;
    DatabaseLock& operator=(const DatabaseLock&) = delete;

private:
    int descriptor;
};
