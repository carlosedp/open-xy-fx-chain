#pragma once
#include <opxy/types.hpp>

// Controller path only.
namespace opxy { namespace experimental { namespace fx_chain {
/// @brief Reports a press or release of a send's track key: send 0 is key 7 (FX I), 1 is key 8 (FX II).
void send_key(u32 send, bool pressed);
/// @brief Sends what changed since the last call to the audio processor, at most one group of messages per send.
void update();
/// @brief Follows the open project: at a change, both second slots become what it was saved with, or empty, and
/// their tails stop. update() sends it.
/// @param open The open project's identity, or 0 for none.
void project(u32 open);
}}}
