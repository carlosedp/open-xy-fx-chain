// What the patched FX page, stock's effect list and the encoder hook ask of control.cpp. GUI processor only; send is
// 0 or 1.
#pragma once
#include <opxy/types.hpp>

/// @brief Offers an encoder turn before any page sees it. While the selected send's track key is held, encoder 1
/// picks the position shown; the others do nothing.
/// @param event Stock's: the continuous step, the signed detents and the speed.
/// @return Whether the turn was taken.
extern "C" bool fx_chain_turn(opxy::u32 encoder, const opxy::i32* event) __asm__("fx_chain_turn");
/// @brief Offers an encoder click on the send's page. While its track key is held, encoder 1 empties the second
/// position, or puts its effect back, if the page shows it; the others do nothing.
/// @return Whether the click was taken.
extern "C" bool fx_chain_click(opxy::u32 send, opxy::u32 encoder) __asm__("fx_chain_click");
/// @brief Display task: draws the send's row of positions over a finished frame of its page.
/// @param stock_page Whether the frame shows stock's FX page, not a machine's own screen.
extern "C" void fx_chain_draw(unsigned short* frame, opxy::u32 send, bool stock_page) __asm__("fx_chain_draw");
/// @brief Whether the send's page shows its second effect.
extern "C" bool fx_chain_second(opxy::u32 send) __asm__("fx_chain_second");
/// @brief The second effect's number, or fx_chain::empty.
extern "C" opxy::u32 fx_chain_engine(opxy::u32 send) __asm__("fx_chain_engine");
/// @brief A setting of the second effect.
extern "C" opxy::i32 fx_chain_value(opxy::u32 send, opxy::u32 slot) __asm__("fx_chain_value");
/// @brief Changes a setting of the second effect; update() sends it.
extern "C" void fx_chain_edit(opxy::u32 send, opxy::u32 slot, opxy::i32 value) __asm__("fx_chain_edit");
/// @brief A choice from stock's effect list for the second slot, with the effect's eight default settings. Any task;
/// the next update() takes it.
extern "C" void fx_chain_load(opxy::u32 send, opxy::u32 effect, const opxy::i32* values) __asm__("fx_chain_load");
