#pragma once

#include <cstdio>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unistd.h>

class MissingBinaryFile : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

inline std::ifstream openBinaryInput(const std::string& path, bool allowMissing = false) {
    std::error_code error;
    const auto status = std::filesystem::symlink_status(path, error);
    if (error && error != std::errc::no_such_file_or_directory) {
        throw std::runtime_error("Не удалось проверить доступ к файлу " + path + ".");
    }
    if (!std::filesystem::exists(status)) {
        if (allowMissing) {
            std::ifstream input;
            input.setstate(std::ios::failbit);
            return input;
        }
        throw MissingBinaryFile("Файл " + path + " отсутствует.");
    }
    if (!std::filesystem::is_regular_file(status)) {
        throw std::runtime_error("Ожидался обычный файл " + path + ".");
    }

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Не удалось открыть файл " + path + " для чтения.");
    }
    return input;
}

template <class Record>
bool readRecord(std::istream& input, Record& record, const std::string& path) {
    static_assert(std::is_trivially_copyable_v<Record>);
    input.read(reinterpret_cast<char*>(&record), sizeof record);

    if (input) {
        return true;
    }
    if (input.eof() && !input.bad()) {
        if (input.gcount() == 0) {
            return false;
        }
        throw std::runtime_error("Нарушен формат " + path + ": неполная запись.");
    }
    throw std::runtime_error("Не удалось прочитать файл " + path + ".");
}

class BinaryOutput {
public:
    explicit BinaryOutput(const std::string& path)
        : path(path), temporaryPath(path + ".tmp") {
        // Убираем временный файл, оставшийся после прерванной операции.
        std::error_code error;
        const auto status = std::filesystem::symlink_status(temporaryPath, error);
        if (std::filesystem::is_directory(status) ||
            (error && error != std::errc::no_such_file_or_directory)) {
            throw std::runtime_error("Не удалось открыть временный файл для " + path + ".");
        }
        std::filesystem::remove(temporaryPath, error);
        if (error) {
            throw std::runtime_error("Не удалось очистить временный файл для " + path + ".");
        }
        int descriptor = open(temporaryPath.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
        if (descriptor < 0) {
            throw std::runtime_error("Не удалось открыть файл для записи " + path + ".");
        }
        output = fdopen(descriptor, "wb");
        if (!output) {
            close(descriptor);
            std::filesystem::remove(temporaryPath, error);
            throw std::runtime_error("Не удалось открыть поток записи " + path + ".");
        }
    }

    BinaryOutput(const BinaryOutput&) = delete;
    BinaryOutput& operator=(const BinaryOutput&) = delete;

    ~BinaryOutput() {
        if (output) std::fclose(output);
        if (!saved) {
            std::error_code error;
            std::filesystem::remove(temporaryPath, error);
        }
    }

    template <class Record>
    void write(const Record& record) {
        static_assert(std::is_trivially_copyable_v<Record>);
        if (std::fwrite(&record, sizeof record, 1, output) != 1) {
            throw std::runtime_error("Не удалось записать файл " + path + ".");
        }
    }

    void save() {
        int result = std::fclose(output);
        output = nullptr;
        if (result != 0) {
            throw std::runtime_error("Не удалось завершить запись файла " + path + ".");
        }

        // Исходный файл заменяется одной операцией после полной записи.
        std::error_code error;
        std::filesystem::rename(temporaryPath, path, error);
        if (error) {
            throw std::runtime_error("Не удалось заменить файл " + path + ".");
        }
        saved = true;
    }

private:
    std::string path;
    std::string temporaryPath;
    std::FILE* output = nullptr;
    bool saved = false;
};
