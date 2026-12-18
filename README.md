# PasswordManager

A command-line password manager written in modern C++17. Credentials are stored in a single encrypted vault file, protected by a master password, using well-vetted primitives from [libsodium](https://libsodium.org).

> **Status:** Educational project / work in progress. It is not yet recommended for protecting real credentials. See [Limitations](#limitations) and [Roadmap](#roadmap).

---

## Features

- **Encrypted vault**: all credentials live in one file (`vault.dat`), encrypted at rest.
- **Master password**: the encryption key is derived from your password; nothing is stored in plaintext.
- **Tamper detection**: authenticated encryption rejects any modified vault file or wrong password.
- **Password generator**: configurable length, with lowercase, uppercase, digits and special characters, backed by the OS CSPRNG.
- **Simple CLI**: add, view and remove credentials, generate passwords, and save on exit.
- **Unit tests** for encryption, storage and vault serialization.

## Security Design

| Concern | Approach |
|---|---|
| Key derivation | Argon2id (`crypto_pwhash`) with a random 16-byte salt per vault |
| Encryption | XChaCha20-Poly1305 AEAD (`crypto_aead_xchacha20poly1305_ietf`) |
| Nonces | Fresh random 24-byte nonce generated on every save |
| Integrity | AEAD authentication tag; decryption fails on any modification |
| Random numbers | Linux `getrandom()` with rejection sampling to avoid modulo bias |
| Key handling | Key is zeroed with `sodium_memzero` on destruction; `Encryption` is non-copyable |
| Vault writes | Written to a temp file, `fsync`ed, then atomically renamed; file mode `0600` |

### Vault file format

```
| salt (16 B) | nonce (24 B) | ciphertext length (uint64) | ciphertext + auth tag |
```

The plaintext inside the ciphertext is a simple newline-delimited serialization of the credential list.

### Threat model

**Intended to protect against:** an attacker who obtains a copy of `vault.dat` but does not know the master password.

**Does not protect against:** malware or keyloggers on your machine, memory inspection of a running process, shoulder surfing, or a weak master password.

## Project Structure

```
.
├── CMakeLists.txt
├── include/
│   ├── App.hpp
│   ├── generator/PasswordGenerator.hpp
│   ├── random/{MyCSPRNG,MyPRNG}.hpp
│   ├── security/Encryption.hpp
│   ├── storage/Storage.hpp
│   └── vault/{Credential,Vault}.hpp
├── src/
│   ├── main.cpp, App.cpp
│   ├── generator/    # password generation
│   ├── random/       # CSPRNG (and an unused xorshift PRNG)
│   ├── security/     # key derivation + AEAD encryption
│   ├── storage/      # binary vault file I/O
│   └── vault/        # credential model + serialization
└── tests/
    ├── TestUtil.hpp
    ├── test_encryption.cpp
    ├── test_storage.cpp
    ├── test_vault.cpp
    ├── test_generator.cpp
    └── test_integration.cpp
```

## Getting Started

### Prerequisites

- A C++17 compiler (GCC or Clang)
- CMake 3.16+
- `pkg-config`
- libsodium development headers
- Linux (the CSPRNG uses `<sys/random.h>`)

On Debian/Ubuntu:

```bash
sudo apt install build-essential cmake pkg-config libsodium-dev
```

### Build

```bash
cmake -S . -B build
cmake --build build
```

### Run

```bash
./build/PasswordManager
```

On first launch you will be asked to create a master password, and `vault.dat` is created in the current directory. On later launches, enter the same password to unlock it.

```
===== PASSWORD MANAGER =====
1. Add credential
2. View credentials
3. Remove credential
4. Generate password
5. Save and exit
```

### Tests

```bash
cd build && ctest --output-on-failure
```

The suite covers encryption (tamper detection, wrong password), storage (atomic saves, file permissions, corrupted files), the vault, the password generator, and a full save/load round trip.

> The tests currently use `assert`, so build without `-DNDEBUG` (e.g. a Debug build) for them to be meaningful.

## Limitations

This is a learning project, and the following are known gaps:

- The master password is echoed to the terminal while typing.
- The master password is not confirmed when creating a vault.
- Secrets in memory (master password, decrypted credentials) are not securely wiped.
- The vault file has no version header, and the loader does not bound-check stored sizes.
- Linux only.

## Roadmap

- [ ] Hide master password input and confirm it on creation
- [X] Atomic saves (write to temp file, then rename) with restrictive file permissions
- [ ] Versioned vault header that stores KDF parameters
- [ ] Harden the loader against corrupted or malicious files
- [X] Register tests with CTest and expand coverage (generator, wrong password, removal)
- [ ] Edit credentials, change master password, search
- [ ] Secure memory handling for sensitive buffers
- [ ] Higher Argon2id cost parameters
- [ ] Cross-platform support

## Tech Stack

C++17 · CMake · libsodium (Argon2id, XChaCha20-Poly1305)

## License

No license has been chosen yet. Add one (for example MIT) before accepting contributions or reuse.
