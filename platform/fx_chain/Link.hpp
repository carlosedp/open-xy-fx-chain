// The control link: one send's second effect and its settings, from the controller to the audio processor, as ten
// of stock's global parameter messages (8d4dc84c). Stock uses IDs 0-3 and the SDK 128-160 and 200-230.
#pragma once
#include <opxy/types.hpp>

namespace fx_chain {
using opxy::i32;
using opxy::u32;
/// The track words that hold the shift rows of a send's first and second effect; stock delivers both to the audio side.
constexpr u32 first_row = 36, second_row = 47;
/// Effect numbers are stock's, below its table's limit. No effect ever has 33, stock's "none"; 0 is the delay.
const u32 effect_limit = 63, empty = 33;
/// Effects in series on a send, stock's first one included.
const u32 positions = 2;
const u32 first_id = 240, commit_id = first_id + 9;

struct Slot {
    u32 effect;  ///< Its number, or empty.
    u32 epoch;   ///< Changes when the effect must start afresh.
    i32 values[8];
};
/// What both second slots hold at start-up, on both processors.
constexpr Slot initial_slot() { return {empty, 0, {}}; }

/// @brief Sends a slot: a header, its eight settings, and the header again to commit it.
template <class Send> void publish(Send send_word, u32 send, const Slot& slot, u32 sequence) {
    const i32 header = static_cast<i32>(send | (slot.effect & 63) << 1 | (slot.epoch & 255) << 7 | (sequence & 0xffff) << 15);
    send_word(first_id, header);
    for (u32 i = 0; i < 8; ++i) send_word(first_id + 1 + i, slot.values[i]);
    send_word(commit_id, header);
}

/// The audio processor's end. receive() may interrupt read(), never the reverse.
template <class Barrier> class Mailbox {
public:
    /// @return Whether the message was the link's. An incomplete or invalid group changes nothing.
    bool receive(u32 id, i32 value) {
        if (id < first_id || id > commit_id) return false;
        if (id == first_id) {
            const u32 word = static_cast<u32>(value);
            header = value, mask = 0;
            staged.effect = word >> 1 & 63, staged.epoch = word >> 7 & 255;
            staging = value >= 0 && staged.effect < effect_limit;
        } else if (id < commit_id) {
            if (value < 0) staging = false;
            staged.values[id - first_id - 1] = value;
            mask |= 1u << (id - first_id - 1);
        } else {
            if (staging && value == header && mask == 255) {
                Box& box = boxes[header & 1];
                const u32 next = box.generation + 1;
                box.slots[next & 1] = staged;
                Barrier()();
                box.generation = next;
            }
            staging = false;
        }
        return true;
    }
    /// @return Whether out holds a slot newer than the last one read. A read overtaken by two groups waits a block.
    bool read(u32 send, Slot& out) {
        Box& box = boxes[send];
        const u32 now = box.generation;
        if (now == box.seen) return false;
        Barrier()();
        const Slot copy = box.slots[now & 1];
        Barrier()();
        if (box.generation != now) return false;
        box.seen = now;
        out = copy;
        return true;
    }
private:
    struct Box { Slot slots[2]; volatile u32 generation; u32 seen; };
    Box boxes[2];
    Slot staged;
    i32 header;
    u32 mask;
    bool staging;
};
}
