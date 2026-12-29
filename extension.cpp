#include <opxy/extension.hpp>
#include <opxy/experimental/fx_chain/Control.hpp>

// Tells the prototype service what it can't see itself: the FX track keys, a change of project, and when to send.
namespace opxy { namespace extensions { namespace fx_chain {
namespace link = opxy::experimental::fx_chain;
namespace {
/// Track keys 1 to 8 are key codes 14 to 21; 7 and 8 select FX I and FX II.
const u32 first_send_key = 20;
u32 project = 0;

void context(const Context& now) {
    const u32 next = now.recording.project;
    if (next && next != project) {
        if (project) link::clear_tails();
        project = next;
    }
    link::update();
}
void control(const Context&, const Control& event, const Actions&) {
    if (event.key - first_send_key < 2) link::send_key(event.key - first_send_key, event.pressed);
}
}
extern constexpr Hooks hooks = Hooks().with_context(context).with_queued_control(control);
}}}
