#pragma once

#include "run_statistics.hpp"
#include "outfits.hpp"
#include "ui_layout.hpp"
#include "save_io.hpp"
#include "input_mapping.hpp"

namespace game_settings {

struct Config {
    int music = 80, sfx = 100, profile = 0;
    bool fps = false, battery = true, eco = false, parallax = true, spanish = false;
    unsigned disabledOutfits = 0;
    bool dualJump = false; // Optional accessibility preset.
    bool circleJump = false; // X/Circle instead of X/Square; preserve the older preset.
    unsigned timer = 0; // 0 off (original default), 1 standard, 2 precise.
    ui20::Progress progress = ui20::Progress::Off;

    // Logical jump, interact, stats, practice replay -> physical face button index.
    std::array<uint32_t, 4> face{0, 1, 2, 3};

    void adjust(int& v, int d) {
        v = std::clamp(v + d * 10, 0, 100);
    }

    void remap(int action, int delta) {
        if (action < 0 || action >= int(face.size())) return;
        const auto previous = face[action];
        if (previous >= face.size()) return;
        const auto next = static_cast<uint32_t>((int(previous) + 4 + delta % 4) % 4);
        for (auto& x : face) if (x == next) {
            x = previous;
            break;
        }
        face[action] = next;
    }

    // Two fixed accessibility layouts follow the four single-button choices.
    // Preserve the custom permutation until selecting a single button.
    void adjustControl(int action, int delta) {
        if (action < 0 || action > 2) return;
        if (action == 0) {
            const int current = dualJump ? (circleJump ? 5 : 4) : int(face[0]);
            const int next = (current + 6 + delta % 6) % 6;
            if (next >= 4) {
                dualJump = true;
                circleJump = next == 5;
                return;
            }
            dualJump = false;
            circleJump = false;
            remap(0, next - int(face[0]));
        } else if (!dualJump) remap(action, delta);
    }

    unsigned displayedFace(unsigned action) const {
        constexpr unsigned preset[] = {0, 3, 2, 1};
        return action < 4 ? (dualJump && !circleJump ? preset[action] : dualJump ? action : face[action]) : 4;
    }

    void resetControls() {
        face = {0, 1, 2, 3};
        dualJump = false;
        circleJump = false;
    }

    // Physical buttons are supplied in the existing X, Square, Triangle,
    // Circle order. Aliases are combined before jump edge detection.
    unsigned mapButtons(unsigned raw, const unsigned (&buttons)[4],
                        bool replayChord = false, bool practice = false) const {
        return input_mapping::mapButtons(raw, buttons, face, dualJump, circleJump,
                                         replayChord, practice);
    }
};

struct Store {
    // JKC4 serialized layout: changing these values breaks existing options files.
    static constexpr uint32_t kOptionsMagic = 0x34434b4a;
    static constexpr unsigned kFpsFlag = 0x10000u;
    static constexpr unsigned kTimerShift = 17;
    static constexpr unsigned kDualJumpFlag = 0x80000u;
    static constexpr unsigned kCircleJumpFlag = 0x100000u;
    static constexpr unsigned kPresentationFlags = 0x1f0000u;

    using Rec = std::array<uint32_t, 12>;
    int slot = -1;
    uint32_t seq = 0;
    unsigned damaged = 0;

    bool blocked() const {
        return slot < 0 && damaged != 0;
    }

    static uint32_t checksum(const Rec& r) {
        uint32_t h = 2166136261u;
        for (size_t i = 0; i + 1 < r.size(); ++i) h = session09::hashWord(h, r[i]);
        return h;
    }

    static void path(char* p, int i) {
        std::snprintf(p, 32, "jk201-options-%c.cfg", 'a' + i);
    }

    static bool valid(const Rec& r) {
        if (r[0] != kOptionsMagic || r[2] > 100 || r[3] > 100 || r[4] > 1 || r[5] > 1 ||
            ((r[10] >> kTimerShift) & 3u) > 2u || ((r[10] & kCircleJumpFlag) && !(r[10] & kDualJumpFlag)) ||
            !outfit251::validOptions(r[10] & ~kPresentationFlags) || r[11] != checksum(r)) return false;
        unsigned mask = 0;
        for (int i = 6; i < 10; ++i) {
            if (r[i] > 3) return false;
            mask |= 1u << r[i];
        }
        return mask == 15;
    }

private:
    // Decode the persisted record without changing its on-disk layout.
    static void applyRecord(Config& c, const Rec& r, int legacy) {
        c.music = int(r[2]);
        c.sfx = int(r[3]);
        c.battery = r[4];
        c.eco = r[5];
        const unsigned packed = r[10] & ~kPresentationFlags;
        c.dualJump = !legacy && (r[10] & kDualJumpFlag);
        c.circleJump = c.dualJump && (r[10] & kCircleJumpFlag);
        c.timer = legacy ? 0u : ((r[10] >> kTimerShift) & 3u);
        c.fps = !legacy && (r[10] & kFpsFlag);
        const unsigned old = outfit251::oldOptions(packed);
        c.disabledOutfits = legacy ? 0 : outfit251::disabledOptions(packed);
        c.profile = int(old % 3);
        c.parallax = old % 12 < 6;
        c.spanish = old % 24 >= 12;
        c.progress = legacy ? ui20::Progress::Off : static_cast<ui20::Progress>(old / 24);
        for (int j = 0; j < 4; ++j) c.face[j] = r[j + 6];
    }

    // Encode only the data; checksum and alternating-file I/O stay in save().
    static Rec encodeRecord(const Config& c, uint32_t sequence) {
        return Rec{
            kOptionsMagic, sequence, uint32_t(c.music), uint32_t(c.sfx),
            uint32_t(c.battery), uint32_t(c.eco),
            c.face[0], c.face[1], c.face[2], c.face[3],
            outfit251::packOptions(unsigned(c.profile + (c.parallax ? 0 : 6) +
                (c.spanish ? 12 : 0) + 24 * static_cast<int>(c.progress)), c.disabledOutfits) |
                (c.fps ? kFpsFlag : 0u) | (c.timer << kTimerShift) |
                (c.dualJump ? kDualJumpFlag : 0u) | (c.dualJump && c.circleJump ? kCircleJumpFlag : 0u),
            0
        };
    }

public:
    bool load(Config& c) {
        slot = -1;
        seq = 0;
        damaged = 0;
        for (int legacy = 0; legacy < 4; ++legacy) {
            for (int i = 0; i < 2; ++i) {
                char p[32];
                if (legacy) std::snprintf(p, 32, "jk%d-options-%c.cfg", legacy == 1 ? 20 : legacy == 2 ? 19 : 14, 'a' + i);
                else path(p, i);
                Rec r{};
                const auto status = safe14::readRecord(p, r);
                if (status == safe14::Missing) continue;
                if (status != safe14::Valid || !valid(r) || (legacy && r[10] > (legacy == 1 ? 23u : 11u))) {
                    if (!legacy) damaged |= 1u << i;
                    continue;
                }
                if (slot >= 0 && !safe14::newer(r[1], seq)) continue;
                slot = i;
                seq = r[1];
                applyRecord(c, r, legacy);
            }
            if (slot >= 0) {
                if (legacy) {
                    slot = -1;
                    seq = 0;
                }
                return true;
            }
            if (damaged) return false;
        }
        return false;
    }

    bool save(const Config& c) {
        Rec r = encodeRecord(c, seq + 1);
        r[11] = checksum(r);
        if (blocked() || c.timer > 2 || !valid(r)) return false;
        int next = slot == 0 ? 1 : 0;
        char p[32];
        path(p, next);
        const unsigned bit = 1u << next;
        if (damaged & bit) {
            if (!safe14::preserveDamagedRecord(p)) return false;
            damaged &= ~bit;
        }
        if (!safe14::writeRecord(p, r)) return false;
        slot = next;
        seq = r[1];
        return true;
    }
};

}
