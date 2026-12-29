// The controller's end of the link: what each second slot should hold, and which position the FX page shows.
// GUI processor only.
#include "Link.hpp"
#include "Marks.hpp"
#include "Page.hpp"
#include <opxy/experimental/fx_chain/Control.hpp>

extern "C" void fx_chain_send_word(opxy::u32 id, opxy::i32 value) __asm__("fx_chain_send_word");
extern "C" opxy::u32 fx_chain_selected() __asm__("fx_chain_selected");
extern "C" void fx_chain_popup(const char* text) __asm__("fx_chain_popup");

using opxy::i32;
using opxy::u32;

namespace {
/// A send's second slot as the controller last set it.
struct Position {
    fx_chain::Slot slot;
    bool shown;    ///< The FX page shows and edits the second effect, not stock's.
    bool unsent;   ///< Changed since the last group of messages.
};
Position positions[2];
bool held[2];      ///< The send's track key is down.
u32 sequence;
bool ready;

Position& position(u32 send) {
    if (!ready) {
        for (u32 i = 0; i < 2; ++i) positions[i].slot = fx_chain::initial_slot(i);
        ready = true;
    }
    return positions[send];
}
void show(Position& p, bool second) {
    p.shown = second;
    fx_chain_popup(second ? fx_chain::choices[p.slot.effect].name : "1/2");
}
/// Moves one effect along the list, stopping at its ends.
void choose(Position& p, bool up) {
    const u32 now = p.slot.effect;
    const u32 next = up ? now + (now + 1 < fx_chain::choice_count) : now - (now > 0);
    if (next != now) {
        p.slot.effect = next;
        for (u32 i = 0; i < 8; ++i) p.slot.values[i] = fx_chain::choices[next].parameters[i];
        p.unsent = true;
    }
    show(p, true);
}
}

bool fx_chain_turn(u32 encoder, const i32* event) {
    const u32 send = fx_chain_selected();
    if (send >= 2 || !held[send] || encoder >= 4 || !event) return false;
    const i32 detents = event[1];
    if (detents && encoder == 0) show(position(send), detents > 0);
    if (detents && encoder == 2) choose(position(send), detents > 0);
    return true;
}
void fx_chain_draw(unsigned short* frame, u32 send) {
    if (send >= 2) return;
    // The display task only reads: until the controller's first update the slots hold their start-up choice.
    const u32 effect = ready ? positions[send].slot.effect : fx_chain::initial[send];
    fx_chain::marks::draw(frame, positions[send].shown, 1u | (effect != 0) << 1, fx_chain::positions);
}
bool fx_chain_second(u32 send) { return send < 2 && position(send).shown; }
u32 fx_chain_engine(u32 send) { return fx_chain::choices[position(send).slot.effect].engine(); }
i32 fx_chain_value(u32 send, u32 slot) { return position(send).slot.values[slot & 7]; }
void fx_chain_edit(u32 send, u32 slot, i32 value) {
    Position& p = position(send);
    p.slot.values[slot & 7] = value < 0 ? 0 : value;
    p.unsent = true;
}

namespace opxy { namespace experimental { namespace fx_chain {
void send_key(u32 send, bool pressed) { if (send < 2) held[send] = pressed; }
void update() {
    for (u32 send = 0; send < 2; ++send) {
        Position& p = position(send);
        if (!p.unsent) continue;
        p.unsent = false;
        ::fx_chain::publish(fx_chain_send_word, send, p.slot, ++sequence);
    }
}
void clear_tails() {
    for (u32 send = 0; send < 2; ++send) {
        Position& p = position(send);
        p.slot.epoch = (p.slot.epoch + 1) & 255;
        p.unsent = true;
    }
}
}}}
