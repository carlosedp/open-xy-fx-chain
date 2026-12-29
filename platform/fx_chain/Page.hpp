// What the patched FX page and the encoder hook ask of control.cpp. GUI processor only; send is 0 or 1.
#pragma once
#include <opxy/types.hpp>

/// @brief Offers an encoder turn before any page sees it. While the selected send's track key is held, encoder 1
/// picks the position shown and encoder 3 the second effect; the other two do nothing.
/// @param event Stock's: the continuous step, the signed detents and the speed.
/// @return Whether the turn was taken.
extern "C" bool fx_chain_turn(opxy::u32 encoder, const opxy::i32* event) __asm__("fx_chain_turn");
/// @brief Display task: draws the send's row of positions over a finished frame of the send's page.
extern "C" void fx_chain_draw(unsigned short* frame, opxy::u32 send) __asm__("fx_chain_draw");
/// @brief Whether the send's page shows its second effect.
extern "C" bool fx_chain_second(opxy::u32 send) __asm__("fx_chain_second");
/// @brief The second effect's engine ID, 0 for an empty slot.
extern "C" opxy::u32 fx_chain_engine(opxy::u32 send) __asm__("fx_chain_engine");
/// @brief A setting of the second effect.
extern "C" opxy::i32 fx_chain_value(opxy::u32 send, opxy::u32 slot) __asm__("fx_chain_value");
/// @brief Changes a setting of the second effect; update() sends it.
extern "C" void fx_chain_edit(opxy::u32 send, opxy::u32 slot, opxy::i32 value) __asm__("fx_chain_edit");
