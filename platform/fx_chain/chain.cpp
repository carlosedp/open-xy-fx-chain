// A second effect on each send, after the one stock runs there. Audio thread, once per send per block.
// It is the same object the SDK builds for stock's slot, kept in storage of its own.
#include "Chain.hpp"
#include "Link.hpp"

using opxy::i32;
using opxy::u32;

// SendFx.cpp, as send_fx.diff extends it.
extern "C" u32 fx_chain_send(const void* object) __asm__("fx_chain_send");
extern "C" bool fx_chain_stale(u32 send) __asm__("fx_chain_stale");
/// An effect's factory from stock's table, or null for a number this build has no effect for.
extern "C" void* (*fx_chain_factory(u32 effect))(void*) __asm__("fx_chain_factory");
extern "C" u32 fx_chain_start(u32 send, void* object) __asm__("fx_chain_start");
extern "C" volatile i32* fx_chain_heard(u32 send) __asm__("fx_chain_heard");
extern "C" u32 fx_chain_hold(u32 send, u32 first) __asm__("fx_chain_hold");
extern "C" bool fx_chain_take(u32 id, i32 value) __asm__("fx_chain_take");
extern "C" void fx_chain_process(void* object, i32* left, i32* right, const i32* parameters) __asm__("fx_chain_process");

namespace {
using Process = void (*)(void* object, i32* left, i32* right, const i32* parameters);
using Dry = i32 (*)(void* object, const i32* parameters);
/// An effect object's method table (fx_object.cpp.in): +0x10 process, +0x1c dry level.
template <class Method> Method method(void* object, u32 index) { return (*static_cast<const Method* const*>(object))[index]; }

/// Finishes earlier stores before later ones, as the SDK's platform barrier does.
struct Barrier {
    void operator()() const {
        __atomic_signal_fence(__ATOMIC_SEQ_CST);
#ifdef __bfin__
        __builtin_bfin_ssync();
#endif
        __atomic_signal_fence(__ATOMIC_SEQ_CST);
    }
};
fx_chain::Mailbox<Barrier> mailbox;

/// Stock's effect slot size, which the SDK holds every effect to.
const u32 kObjectBytes = 480;
struct Second {
    fx_chain::Slot now, next;  ///< What runs, and what the controller last asked for.
    void* object;              ///< Null while the slot is empty.
    u32 hold, level;           ///< Its own tail in blocks; its fade, 0 to fade_blocks.
    bool ready;
    alignas(8) unsigned char storage[kObjectBytes];
};
Second seconds[2];

/// Puts next in the slot as stock builds a first effect: cleared storage, factory, init.
void build(u32 send, Second& second) {
    second.now = second.next;
    second.object = nullptr;
    second.hold = 0;
    void* (*const factory)(void*) = fx_chain_factory(second.now.effect);
    if (!factory) return;
    u32* const words = reinterpret_cast<u32*>(second.storage);
    for (u32 i = 0; i < kObjectBytes / 4; ++i) words[i] = 0;
    second.object = factory(second.storage);
    second.hold = fx_chain_start(send, second.object);
}
bool changing(const Second& second) {
    return second.now.effect != second.next.effect || second.now.epoch != second.next.epoch;
}
}

/// @brief The audio processor's receiver: whether a global parameter message was the link's.
bool fx_chain_take(u32 id, i32 value) { return mailbox.receive(id, value); }

/// @brief Before each send's block: takes the controller's last request, and adds the second effect's tail to the
/// first one's hold. A send never idles while a change is under way.
u32 fx_chain_hold(u32 send, u32 first) {
    Second& second = seconds[send];
    if (!second.ready) {
        second.now = second.next = fx_chain::initial_slot();
        second.ready = true;
    }
    if (mailbox.read(send, second.next) && !changing(second)) second.now = second.next;
    if (changing(second)) return fx_chain::endless;
    return fx_chain::chained_hold(first, second.hold);
}

/// @brief Stands in for stock's call of a send effect's process: makes it, then runs the send's second effect
/// over its output. Effects return wet audio only, so the first one's output is added back at the second's Dry.
void fx_chain_process(void* object, i32* left, i32* right, const i32* parameters) {
    method<Process>(object, 4)(object, left, right, parameters);
    const u32 send = fx_chain_send(object);
    if (send >= 2) return;
    Second& second = seconds[send];
    if (!second.ready) return;
    if (fx_chain_stale(send)) {  // stock faded the output out for its reset
        build(send, second);
        second.level = fx_chain::fade_blocks;
    } else if (changing(second) && (!second.object || !second.level)) {
        build(send, second);
        second.level = 0;
    }
    if (!second.object) return;
    const u32 from = second.level;
    if (changing(second)) --second.level;
    else if (from < fx_chain::fade_blocks) ++second.level;

    const i32* const own = second.now.values;
    static i32 in_left[opxy::block_frames], in_right[opxy::block_frames];
    fx_chain::copy(left, in_left);
    fx_chain::copy(right, in_right);
    const i32 dry = method<Dry>(second.object, 7)(second.object, own);
    // An effect reads its shift row from the send track's word 36, which is the first effect's: this one's own word
    // stands in for the call. A new choice for the first effect that arrives meanwhile is kept.
    volatile i32* const words = fx_chain_heard(send);
    const i32 first_row = words[fx_chain::first_row], own_row = words[fx_chain::second_row];
    words[fx_chain::first_row] = own_row;
    method<Process>(second.object, 4)(second.object, left, right, own);
    if (words[fx_chain::first_row] == own_row) words[fx_chain::first_row] = first_row;
    fx_chain::mix(in_left, left, dry);
    fx_chain::mix(in_right, right, dry);
    if (from == second.level) return;
    fx_chain::fade(in_left, left, from, second.level);
    fx_chain::fade(in_right, right, from, second.level);
}
