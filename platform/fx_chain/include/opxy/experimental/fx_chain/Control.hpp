#pragma once
#include <opxy/types.hpp>

// Controller path only.
namespace opxy { namespace experimental { namespace fx_chain {
/// @brief Reports a press or release of a send's track key: send 0 is key 7 (FX I), 1 is key 8 (FX II).
void send_key(u32 send, bool pressed);
/// @brief Sends what changed since the last call to the audio processor, at most one group of messages per send.
void update();
/// @brief Silences both second effects' tails, for a change of project. update() sends it.
void clear_tails();
}}}
