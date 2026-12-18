#include "storage/Storage.hpp"

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

void appendBytes(std::vector<unsigned char>& out,
                 const void* data,
                 size_t size) {
    const auto* bytes = static_cast<const unsigned char*>(data);
    out.insert(out.end(), bytes, bytes + size);
}

void writeAll(int fd, const unsigned char* data, size_t size) {
    while (size > 0) {
        ssize_t written = ::write(fd, data, size);

        if (written < 0) {
            if (errno == EINTR)
                continue;
            throw std::runtime_error("Failed to write vault file");
        }

        data += written;
        size -= static_cast<size_t>(written);
    }
}

// Best effort: makes the rename itself durable across a power loss.
void syncParentDirectory(const std::string& filename) {
    std::filesystem::path dir =
        std::filesystem::path(filename).parent_path();

    if (dir.empty())
        dir = ".";

    int fd = ::open(dir.c_str(), O_RDONLY | O_DIRECTORY);
    if (fd < 0)
        return;

    ::fsync(fd);
    ::close(fd);
}

} // namespace

void Storage::save(
    const std::string& filename,
    const VaultData& data
) {
    // Build the whole file image in memory first.
    const uint64_t ciphertextSize = data.encrypted.ciphertext.size();

    std::vector<unsigned char> buffer;
    buffer.reserve(
        data.salt.size() +
        data.encrypted.nonce.size() +
        sizeof(ciphertextSize) +
        ciphertextSize
    );

    appendBytes(buffer, data.salt.data(), data.salt.size());
    appendBytes(buffer, data.encrypted.nonce.data(),
                data.encrypted.nonce.size());
    appendBytes(buffer, &ciphertextSize, sizeof(ciphertextSize));
    appendBytes(buffer, data.encrypted.ciphertext.data(), ciphertextSize);

    // Write to a temp file next to the real one (same filesystem, so the
    // final rename is atomic). The real vault is never touched until the
    // new contents are fully on disk.
    const std::string tmp = filename + ".tmp";

    int fd = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC,
                    S_IRUSR | S_IWUSR);

    if (fd < 0)
        throw std::runtime_error("Failed to open temporary vault file");

    try {
        // Owner read/write only, even if a stale temp file already existed.
        if (::fchmod(fd, S_IRUSR | S_IWUSR) != 0)
            throw std::runtime_error("Failed to set vault file permissions");

        writeAll(fd, buffer.data(), buffer.size());

        if (::fsync(fd) != 0)
            throw std::runtime_error("Failed to sync vault file to disk");
    }
    catch (...) {
        ::close(fd);
        ::unlink(tmp.c_str());
        throw;
    }

    if (::close(fd) != 0) {
        ::unlink(tmp.c_str());
        throw std::runtime_error("Failed to close vault file");
    }

    if (::rename(tmp.c_str(), filename.c_str()) != 0) {
        ::unlink(tmp.c_str());
        throw std::runtime_error("Failed to replace vault file");
    }

    syncParentDirectory(filename);
}

VaultData Storage::load(const std::string& filename) {

    std::ifstream file(filename, std::ios::binary);

    if (!file)
        throw std::runtime_error("Failed to open vault file");

    VaultData data;

    file.read(
        reinterpret_cast<char*>(data.salt.data()),
        data.salt.size()
    );

    file.read(
        reinterpret_cast<char*>(data.encrypted.nonce.data()),
        data.encrypted.nonce.size()
    );

    uint64_t ciphertextSize = 0;

    file.read(
        reinterpret_cast<char*>(&ciphertextSize),
        sizeof(ciphertextSize)
    );

    data.encrypted.ciphertext.resize(ciphertextSize);

    file.read(
        reinterpret_cast<char*>(data.encrypted.ciphertext.data()),
        ciphertextSize
    );

    if (!file)
        throw std::runtime_error("Invalid or corrupted vault file");

    return data;
}
