// The effects a second slot can hold. A build needs each machine listed here.
// Settings are round(default * 0x7fffffff) of each control in the machine's definition.json.
#pragma once
#include <opxy/types.hpp>

extern "C" void* pingpong_fx_factory(void*) __asm__("pingpong_fx_factory");
extern "C" void* halo_fx_factory(void*) __asm__("halo_fx_factory");
/// Absolute symbols: each address is the effect's engine ID in this build.
extern "C" const char pingpong_fx_id[] __asm__("pingpong_fx_id");
extern "C" const char halo_fx_id[] __asm__("halo_fx_id");

namespace fx_chain {
struct Choice {
    const char* name;
    const char* id;
    void* (*factory)(void* storage);  ///< The effect's generated factory (fx_object.cpp.in); null is an empty slot.
    opxy::i32 parameters[8];
    opxy::u32 engine() const { return static_cast<opxy::u32>(reinterpret_cast<__UINTPTR_TYPE__>(id)); }
};
const Choice choices[] = {
    {"2/2 empty", nullptr, nullptr, {}},
    {"2/2 ping pong", pingpong_fx_id, pingpong_fx_factory, {1409286143, 1073741824, 1073741824, 2147483647}},
    {"2/2 halo", halo_fx_id, halo_fx_factory,
     {858993459, 1181116006, 257698038, 107374182, 966367641, 1460288880, 0, 2147483647}},
};
const opxy::u32 choice_count = sizeof(choices) / sizeof(choices[0]);
/// Effects in series on a send, stock's first one included.
const opxy::u32 positions = 2;
/// What each send's second slot holds at start-up, on both processors.
const opxy::u32 initial[2] = {1, 2};
}
