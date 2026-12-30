#pragma once
#include <opxy/types.hpp>

// Controller path only.
namespace opxy { namespace experimental { namespace fx_chain {
/// @brief Reports a press or release of a send's track key: send 0 is key 7 (FX I), 1 is key 8 (FX II).
void send_key(u32 send, bool pressed);
/// @brief Keeps both second slots and the open project's current patterns the same, and sends what changed since the
/// last call to the audio processor, at most one group of messages per send. Does nothing without a project.
void update();
/// @brief Follows the open project: at a change, tails stop and update() takes the new one's second effects.
/// @param open The open project's identity, or 0 for none.
void project(u32 open);
}}}
