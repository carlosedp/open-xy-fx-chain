// The controller's end of the link: what each second slot should hold, and which position the FX page shows.
// GUI processor only.
#include "Link.hpp"
#include "Marks.hpp"
#include "Page.hpp"
#include <opxy/experimental/fx_chain/Control.hpp>

extern "C" void fx_chain_send_word(opxy::u32 id, opxy::i32 value) __asm__("fx_chain_send_word");
extern "C" opxy::u32 fx_chain_selected() __asm__("fx_chain_selected");

using opxy::i32;
using opxy::u32;

namespace {
/// A send's second slot as the controller last set it.
struct Position {
    fx_chain::Slot slot;
    u32 kept;      ///< The effect an emptied slot held; its settings are still in slot.
    bool shown;    ///< The FX page shows and edits the second effect, not stock's.
    bool unsent;   ///< Changed since the last group of messages.
};
Position positions[2] = {{fx_chain::initial_slot(), fx_chain::empty, false, false},
                         {fx_chain::initial_slot(), fx_chain::empty, false, false}};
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
    p.unsent = true;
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
    p.unsent = true;
}
}

bool fx_chain_turn(u32 encoder, const i32* event) {
    const u32 send = fx_chain_selected();
    if (send >= 2 || !held[send] || encoder >= 4 || !event) return false;
    if (event[1] && encoder == 0) positions[send].shown = event[1] > 0;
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
    p.unsent = true;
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
    for (u32 send = 0; send < 2; ++send) {
        Position& p = positions[send];
        take(p, choices[send]);
        if (!p.unsent) continue;
        p.unsent = false;
        ::fx_chain::publish(fx_chain_send_word, send, p.slot, ++sequence);
    }
}
void clear_tails() {
    for (u32 send = 0; send < 2; ++send) {
        Position& p = positions[send];
        p.slot.epoch = (p.slot.epoch + 1) & 255;
        p.unsent = true;
    }
}
}}}
