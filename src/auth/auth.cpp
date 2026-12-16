#include "auth.h"
#include "binary_io.h"
#include "storage.h"
#include <set>
#include <algorithm>
#include <sodium.h>

using namespace std;

static const string usersPath = "users.bin";
static array<char, crypto_pwhash_STRBYTES> dummyHash{};

struct UserRecord {
    array<char, loginSize> login;
    array<char, crypto_pwhash_STRBYTES> hash;
};

static bool validHash(const UserRecord& record) {
    if (record.hash.back() != '\0') return false;
    string hash(record.hash.data());
    // libsodium сохраняет 16 байт соли и 32 байта хэша в Base64 без дополнения.
    size_t salt = hash.find(",p=1$");
    if (hash.find("$argon2id$v=19$") != 0 || salt == string::npos) return false;
    salt += 5;
    if (hash.size() != salt + 22 + 1 + 43 || hash[salt + 22] != '$') return false;
    for (size_t i = hash.size(); i < record.hash.size(); ++i) {
        if (record.hash[i] != '\0') return false;
    }
    return crypto_pwhash_str_needs_rehash(record.hash.data(),
        crypto_pwhash_OPSLIMIT_INTERACTIVE, crypto_pwhash_MEMLIMIT_INTERACTIVE) == 0;
}

static bool findUser(const string& login, UserRecord& result) {
    ifstream input = openBinaryInput(usersPath, true);
    UserRecord record{};
    bool found = false;
    set<string> logins;
    while (input && readRecord(input, record, usersPath)) {
        if (!validStoredLogin(record.login) || !validHash(record)) {
            throw runtime_error("Повреждена запись в users.bin.");
        }
        if (!logins.insert(record.login.data()).second) {
            throw runtime_error("Повтор логина в users.bin.");
        }
        if (login == record.login.data()) {
            result = record;
            found = true;
        }
    }
    return found;
}

struct CanonicalSecret {
    array<char, maxSecretMoves * 2> data{};
    size_t size = 0;

    ~CanonicalSecret() { sodium_memzero(data.data(), data.size()); }
};

static void canonicalSequence(string_view sequence, CanonicalSecret& result) {
    Hanoi board(authConfig);
    constexpr string_view spaces = " \t\n\v\f\r";
    size_t start = sequence.find_first_not_of(spaces);
    while (start != string_view::npos) {
        size_t end = sequence.find_first_of(spaces, start);
        string_view token = sequence.substr(start, end - start);
        if (token.size() != 2 ||
            token[0] < '1' || token[0] > '3' ||
            token[1] < '1' || token[1] > '3') {
            throw invalid_argument("Записывай ходы парами цифр.");
        }
        if (const char* error = board.move(token[0] - '1', token[1] - '1')) {
            throw invalid_argument(error);
        }
        if (board.moves() > maxSecretMoves) throw invalid_argument("Максимум 64 хода.");
        result.data[result.size++] = token[0];
        result.data[result.size++] = token[1];
        if (end == string_view::npos) break;
        start = sequence.find_first_not_of(spaces, end);
    }
    if (board.moves() < minSecretMoves) throw invalid_argument("Минимум 12 ходов.");
}

static void hashSecret(char* hash, string_view secret) {
    if (crypto_pwhash_str_alg(hash, secret.data(), secret.size(),
                             crypto_pwhash_OPSLIMIT_INTERACTIVE,
                             crypto_pwhash_MEMLIMIT_INTERACTIVE,
                             crypto_pwhash_ALG_ARGON2ID13) != 0) {
        throw runtime_error("Не удалось вычислить хэш.");
    }
}

void initAuth() {
    if (sodium_init() < 0) throw runtime_error("Ошибка запуска libsodium.");
    if (dummyHash.front() == '\0') hashSecret(dummyHash.data(), "HanoiTowers");
}

void registerUser(const string& login, string_view sequence,
                  string_view confirmation) {
    if (!validLogin(login)) {
        throw invalid_argument("Некорректный логин.");
    }

    UserRecord user{};
    if (findUser(login, user)) throw invalid_argument("Логин уже занят.");
    if (hasSavedGames(login)) {
        throw runtime_error("Для логина сохранены партии, но отсутствует учётная запись. Проверьте users.bin.");
    }
    {
        CanonicalSecret password;
        CanonicalSecret repeated;
        canonicalSequence(sequence, password);
        canonicalSequence(confirmation, repeated);
        if (password.size != repeated.size ||
            sodium_memcmp(password.data.data(), repeated.data.data(), password.size) != 0) {
            throw invalid_argument("Последовательности не совпадают.");
        }

        copy(login.begin(), login.end(), user.login.begin());
        hashSecret(user.hash.data(), string_view(password.data.data(), password.size));
    }

    ifstream input = openBinaryInput(usersPath, true);
    BinaryOutput output(usersPath);
    UserRecord existing{};
    while (input && readRecord(input, existing, usersPath)) {
        output.write(existing);
    }
    output.write(user);
    output.save();
}

bool authenticate(const string& login, string_view sequence) {
    UserRecord user{};
    CanonicalSecret password;
    try {
        canonicalSequence(sequence, password);
    } catch (const invalid_argument&) {
        return false;
    }
    const bool found = findUser(login, user);
    // Для неизвестного логина выполняем ту же проверку Argon2id.
    const char* hash = found ? user.hash.data() : dummyHash.data();
    const int result = crypto_pwhash_str_verify(hash, password.data.data(), password.size);
    return found && result == 0;
}
