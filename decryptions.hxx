#pragma once
#include <bit>
#include <cstdint>
#include "offsets.hxx"

namespace Rust
{

    template<typename T> inline bool ReadChecked(uintptr_t address, T& value) {
        value = {};
        return address >= 0x10000 && address <= 0x7FFFFFFFFFFFULL - sizeof(T)
            && Rust::Memory->ReadBytes(address, sizeof(T), reinterpret_cast<unsigned char*>(&value));
    }

    inline uintptr_t Il2CppGetHandle(uint64_t handle) {
        if (!handle) return 0;
        uint64_t stored = 0;
        if (!(handle & 1)) return ReadChecked(handle, stored) ? stored : 0;
        const auto page = handle & 0xFFFFFFFFFFFFE000ULL;
        const auto slots = page + 0x28;
        uint8_t kind = 0;
        uint32_t capacity = 0, bits = 0;
        uintptr_t bitmap = 0;
        if (handle < slots || !ReadChecked(page + 0x20, kind) || kind >= 0x4
            || !ReadChecked(page + 0x1C, capacity)) return 0;
        const auto index = (handle - slots) / 0x8;
        if (index >= capacity || !ReadChecked(page + 0x10, bitmap) || !bitmap
            || !ReadChecked(bitmap + (index / 0x20) * sizeof(bits), bits)
            || !(bits & (1u << (index % 0x20))) || !ReadChecked(slots + index * 0x8, stored)) return 0;
        return kind <= 0x1 ? (stored ? ~stored : 0) : stored;
    }

    namespace Decryptions
    {
        template<typename F> inline constexpr uint64_t Words(uint64_t value, F transform) {
            return uint64_t(transform(uint32_t(value))) | (uint64_t(transform(uint32_t(value >> 32))) << 32);
        }

        namespace BasePlayer
        {

            inline constexpr uint64_t ActiveItem(uint64_t encrypted) {
                return Words(encrypted, [](uint32_t value) {
                    return (std::rotl(((value ^ 0x1224453Du) + 0x18581B58u), 1) + 0x3F4FBB99u);
                });
            }

            // Expects the wrapper pointer stored at player + Offsets::BasePlayer::Eyes.
            inline uintptr_t Eyes(uintptr_t field)
            {
                uint8_t valid = 0;
                uint64_t raw = 0, after = 0;
                if (!field || !ReadChecked(field + 0x14, valid) || !valid
                    || !ReadChecked(field + 0x18, raw) || !raw) return 0;
                const auto decoded = Words(raw, [](uint32_t value) { return std::rotl((std::rotl(value, 9) + 0x10380645u), 28); });
                const auto object = Il2CppGetHandle(decoded);
                return ReadChecked(field + 0x18, after) && after == raw
                    && ReadChecked(field + 0x14, valid) && valid ? object : 0;
            }

            inline constexpr uint64_t Inventory(uint64_t encrypted) {
                return Words(encrypted, [](uint32_t value) {
                    return ((std::rotl(value, 19) - 0x1DBD52E0u) ^ 0x5BB0238Cu);
                });
            }
        }

        namespace BaseNetworkable
        {
            inline uintptr_t Resolve(uint64_t decoded) {
                if (!decoded) return 0;
                if (decoded & 1) return Il2CppGetHandle(decoded);
                uintptr_t result = 0;
                return ReadChecked(decoded, result) ? result : 0;
            }

            inline uintptr_t First(uint64_t encrypted)
            {
                if (!encrypted) return 0;
                return Resolve(Words(encrypted, [](uint32_t value) { return std::rotl(((std::rotl(value, 7) ^ 0xA3A47336u) + 0x7F7483D7u), 30); }));
            }

            inline uintptr_t Second(uint64_t encrypted)
            {
                if (!encrypted) return 0;
                return Resolve(Words(encrypted, [](uint32_t value) { return ((std::rotl((value + 0xF4B1106Au), 17) - 0x62122FCFu) ^ 0xFA5519B3u); }));
            }

            inline constexpr uint32_t PrefabId(uint32_t value) {
                return std::rotl((std::rotl(value, 7) + 0xC3CD8EE9u), 11);
            }
        }
    }
}
