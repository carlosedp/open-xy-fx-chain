// The controller's end of the link: what each second slot should hold, and which position the FX page shows.
// GUI processor only.
#include "Link.hpp"
#include "Marks.hpp"
#include "Page.hpp"
#include <opxy/detail/abi/SendChain.hpp>
#include <opxy/experimental/fx_chain/Control.hpp>

// The second effect's shift row, for the FX page (synth_controls.diff).
extern "C" opxy::i32 fx_chain_row(opxy::u32 send) __asm__("fx_chain_row");
extern "C" void fx_chain_edit_row(opxy::u32 send, opxy::i32 value) __asm__("fx_chain_edit_row");
extern "C" void fx_chain_send_word(opxy::u32 id, opxy::i32 value) __asm__("fx_chain_send_word");
extern "C" opxy::u32 fx_chain_selected() __asm__("fx_chain_selected");
// The send's part of its current pattern (send_fx.diff).
extern "C" opxy::i32* fx_chain_words(opxy::u32 send) __asm__("fx_chain_words");
extern "C" void fx_chain_store(opxy::i32* words, opxy::u32 index, opxy::i32 value) __asm__("fx_chain_store");
extern "C" void fx_chain_play(opxy::u32 send, opxy::u32 index, opxy::i32 value) __asm__("fx_chain_play");
extern "C" opxy::u32 fx_chain_first(const opxy::i32* words) __asm__("fx_chain_first");
extern "C" void fx_chain_set_first(opxy::u32 send, opxy::i32* words, opxy::u32 effect) __asm__("fx_chain_set_first");

using opxy::i32;
using opxy::u32;
namespace send_chain = opxy::platform::send_chain;

namespace {
/// A send's second slot as the controller last set it.
struct Position {
    fx_chain::Slot slot;
    u32 kept;      ///< The effect an emptied slot held; its settings are still in slot.
    i32 row;       ///< The effect's shift row, kept for when it is the send's first.
    bool shown;    ///< The FX page shows and edits the second effect, not stock's.
    bool unsent;   ///< Changed since the last group of messages.
    bool edited;   ///< Changed here since the pattern's words were last written.
    bool swap;     ///< The two effects are to change places.
};
constexpr Position nothing() { return {fx_chain::initial_slot(), fx_chain::empty, 0, false, false, false, false}; }
Position positions[2] = {nothing(), nothing()};
/// The pattern words each position was last read from or written to, and what they held.
struct Seen {
    const i32* words;
    i32 held[send_chain::words];
};
Seen seen[2];
u32 opened;        ///< The open project, or 0.
bool held[2];      ///< The send's track key is down.
u32 sequence;

/// The last choice from stock's effect list, which another task makes. count is odd while it is being written.
struct Choice {
    u32 effect;
    i32 values[8];
    volatile u32 count;
    u32 seen;
};
Choice choices[2];
inline void ordered() { __atomic_signal_fence(__ATOMIC_SEQ_CST); }  // both tasks run on the one processor

/// Empties the slot, or puts back what it held.
void toggle(Position& p) {
    const u32 effect = p.slot.effect;
    if (effect == fx_chain::empty && p.kept == fx_chain::empty) return;  // it never held one
    p.slot.effect = effect == fx_chain::empty ? p.kept : fx_chain::empty;
    p.kept = effect;
    p.unsent = p.edited = true;
}
/// Takes a finished choice from the list.
void take(Position& p, Choice& choice) {
    const u32 now = choice.count;
    if (now == choice.seen || now & 1) return;
    ordered();
    fx_chain::Slot next = p.slot;
    next.effect = choice.effect;
    for (u32 i = 0; i < 8; ++i) next.values[i] = choice.values[i];
    ordered();
    if (choice.count != now) return;
    choice.seen = now;
    p.slot = next;
    p.row = 0;
    p.unsent = p.edited = true;
}

/// The shift row of a send's first effect among the track's words, and how many settings an effect has.
const u32 row_word = fx_chain::first_row, settings = 8;
static_assert(fx_chain::second_row == send_chain::word + send_chain::words - 1, "The second shift row's word");
/// A setting as the pattern keeps it: its top 15 bits, as fine as a step lock. Full scale stays full scale.
inline i32 packed(i32 value) { return value >> 16; }
inline i32 unpacked(i32 half) { return (half & 0x7fff) << 16 | (half & 0x7fff) << 1 | (half & 0x7fff) >> 14; }

/// Whether the pattern's words are not the ones last read or written: another pattern, a paste, a loaded project.
bool moved(const Seen& last, const i32* words) {
    if (last.words != words) return true;
    for (u32 i = 0; i < send_chain::words; ++i)
        if (last.held[i] != words[send_chain::word + i]) return true;
    return false;
}
void note(Seen& last, const i32* words) {
    last.words = words;
    for (u32 i = 0; i < send_chain::words; ++i) last.held[i] = words[send_chain::word + i];
}
/// Takes the pattern's second effect.
void read(u32 send, Position& p, const i32* words) {
    const i32* const from = words + send_chain::word;
    const u32 name = static_cast<u32>(from[0]), effect = name & send_chain::effect_mask;
    const bool used = send_chain::used(name) && effect < fx_chain::effect_limit && effect != fx_chain::empty;
    const bool off = name & send_chain::off;
    fx_chain::Slot next = fx_chain::initial_slot();
    next.epoch = p.slot.epoch;
    if (used) {
        if (!off) next.effect = effect;
        for (u32 i = 0; i < settings; ++i) next.values[i] = unpacked(from[1 + i / 2] >> (i % 2 * 16));
    }
    p.kept = used && off ? effect : fx_chain::empty;
    const i32 row = used ? from[5] : 0;
    if (row != p.row) fx_chain_play(send, fx_chain::second_row, row);  // stock sends it only at a change of pattern
    p.row = row;
    bool same = next.effect == p.slot.effect;
    for (u32 i = 0; i < settings; ++i) same = same && next.values[i] == p.slot.values[i];
    p.slot = next;
    p.unsent = p.unsent || !same;
    p.edited = p.swap = false;
}
/// Gives the pattern the second effect.
void write(u32 send, const Position& p, i32* words) {
    const bool off = p.slot.effect == fx_chain::empty;
    const u32 effect = off ? p.kept : p.slot.effect;
    i32 next[send_chain::words] = {};
    if (effect != fx_chain::empty) {
        next[0] = static_cast<i32>(send_chain::mark | (off ? send_chain::off : 0) | effect);
        for (u32 i = 0; i < settings; ++i) next[1 + i / 2] |= packed(p.slot.values[i]) << (i % 2 * 16);
        next[5] = p.row;
    }
    if (next[5] != words[fx_chain::second_row]) fx_chain_play(send, fx_chain::second_row, next[5]);
    for (u32 i = 0; i < send_chain::words; ++i)
        if (next[i] != words[send_chain::word + i]) fx_chain_store(words, send_chain::word + i, next[i]);
}
/// Changes the places of the send's two effects, with their settings and shift rows; the page stays on the one it shows.
void exchange(u32 send, Position& p, i32* words) {
    const u32 first = fx_chain_first(words);
    if (p.slot.effect == fx_chain::empty || first >= fx_chain::effect_limit || first == fx_chain::empty) return;
    const auto give = [&](u32 index, i32& value) {
        const i32 old = words[index];
        fx_chain_store(words, index, value);
        fx_chain_play(send, index, value);
        value = old;
    };
    fx_chain_set_first(send, words, p.slot.effect);
    p.slot.effect = first;
    for (u32 i = 0; i < settings; ++i) {
        give(i, p.slot.values[i]);
        if (p.slot.values[i] < 0) p.slot.values[i] = 0;
    }
    give(row_word, p.row);
    p.shown = !p.shown;
    p.unsent = p.edited = true;
}
}

bool fx_chain_turn(u32 encoder, const i32* event) {
    const u32 send = fx_chain_selected();
    if (send >= 2 || !held[send] || encoder >= 4 || !event) return false;
    Position& p = positions[send];
    const bool right = event[1] > 0;
    if (event[1] && encoder == 0) p.shown = right;
    if (event[1] && encoder == 1) p.swap = right != p.shown;  // the effect shown moves that way, if it can
    return true;
}
bool fx_chain_click(u32 send, u32 encoder) {
    if (send >= 2 || !held[send]) return false;
    if (encoder == 0 && positions[send].shown) toggle(positions[send]);
    return true;
}
void fx_chain_draw(unsigned short* frame, u32 send, bool stock_page) {
    // A machine's own screen may use all of the display, so there the row shows only while the key is held.
    if (send >= 2 || (!stock_page && !held[send])) return;
    const bool used = positions[send].slot.effect != fx_chain::empty;
    fx_chain::marks::draw(frame, positions[send].shown, 1u | used << 1, fx_chain::positions);
}
bool fx_chain_second(u32 send) { return send < 2 && positions[send].shown; }
u32 fx_chain_engine(u32 send) { return positions[send].slot.effect; }
i32 fx_chain_value(u32 send, u32 slot) { return positions[send].slot.values[slot & 7]; }
void fx_chain_edit(u32 send, u32 slot, i32 value) {
    Position& p = positions[send];
    p.slot.values[slot & 7] = value < 0 ? 0 : value;
    p.unsent = p.edited = true;
}
i32 fx_chain_row(u32 send) { return positions[send].row; }
void fx_chain_edit_row(u32 send, i32 value) {
    positions[send].row = value;
    positions[send].edited = true;
}
void fx_chain_load(u32 send, u32 effect, const i32* values) {
    if (send >= 2 || effect >= fx_chain::effect_limit) return;
    Choice& choice = choices[send];
    choice.count = choice.count + 1;
    ordered();
    choice.effect = effect;
    for (u32 i = 0; i < 8; ++i) choice.values[i] = values[i] < 0 ? 0 : values[i];
    ordered();
    choice.count = choice.count + 1;
}

namespace opxy { namespace experimental { namespace fx_chain {
void send_key(u32 send, bool pressed) { if (send < 2) held[send] = pressed; }
void update() {
    if (!opened) return;
    for (u32 send = 0; send < 2; ++send) {
        Position& p = positions[send];
        i32* const words = fx_chain_words(send);
        if (moved(seen[send], words)) {
            read(send, p, words);  // an edit not written yet was the last pattern's
        } else {
            take(p, choices[send]);
            if (p.swap) exchange(send, p, words);
            p.swap = false;
            if (p.edited) write(send, p, words);
            p.edited = false;
        }
        note(seen[send], words);
        if (!p.unsent) continue;
        p.unsent = false;
        ::fx_chain::publish(fx_chain_send_word, send, p.slot, ++sequence);
    }
}
void project(u32 open) {
    static u32 last = 0;
    opened = open;
    if (!open || open == last) return;
    last = open;
    for (u32 send = 0; send < 2; ++send) {
        const u32 epoch = (positions[send].slot.epoch + 1) & 255;  // silences the last project's tail
        positions[send] = nothing();
        positions[send].slot.epoch = epoch;
        positions[send].unsent = true;
        seen[send].words = nullptr;
        choices[send].seen = choices[send].count & ~1u;  // a choice made for the last project
    }
}
}}}
