// Host check of the FX key gesture and the link's sending side, run by sdk.py test --extension (README.md).
#include "../platform/fx_chain/control.cpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

extern "C" const char pingpong_fx_id[1] = {}, halo_fx_id[1] = {};
void* pingpong_fx_factory(void*) { return nullptr; }
void* halo_fx_factory(void*) { return nullptr; }
static u32 selected = 0, sent = 0;
static const char* popup = "";
struct None { void operator()() const {} };
static fx_chain::Mailbox<None> mailbox;
void fx_chain_send_word(u32 id, i32 value) { ++sent; CHECK(mailbox.receive(id, value)); }
u32 fx_chain_selected() { return selected; }
void fx_chain_popup(const char* text) { popup = text; }

int main() {
    namespace link = opxy::experimental::fx_chain;
    const i32 up[3] = {1 << 24, 1, 0}, down[3] = {-(1 << 24), -1, 0}, still[3] = {0, 0, 0};
    fx_chain::Slot got;
    CHECK(!fx_chain_turn(0, up) && !fx_chain_second(0));                    // no key held
    link::send_key(0, true);
    CHECK(!fx_chain_turn(4, up));                                           // not one of the four encoders
    selected = 2; CHECK(!fx_chain_turn(0, up));                             // key 7 on an instrument track
    selected = 1; CHECK(!fx_chain_turn(0, up));                             // the other send
    selected = 0;
    CHECK(fx_chain_turn(0, still) && !fx_chain_second(0));
    CHECK(fx_chain_turn(0, up) && fx_chain_second(0) && !fx_chain_second(1) && !std::strcmp(popup, "2/2 ping pong"));
    CHECK(fx_chain_turn(0, down) && !fx_chain_second(0) && !std::strcmp(popup, "1/2"));
    link::update(); CHECK(sent == 0);                                       // looking changes nothing
    CHECK(fx_chain_turn(1, up) && fx_chain_turn(3, up) && !fx_chain_second(0));
    // Encoder 3 picks the effect, shows it, and stops at the ends of the list.
    CHECK(fx_chain_turn(2, up) && fx_chain_second(0) && !std::strcmp(popup, "2/2 halo"));
    CHECK(fx_chain_turn(2, up) && !std::strcmp(popup, "2/2 halo"));
    link::update(); CHECK(sent == 10 && mailbox.read(0, got) && got.effect == 2 && !mailbox.read(1, got));
    CHECK(got.values[7] == 0x7fffffff && fx_chain_value(0, 0) == 858993459);
    for (u32 i = 0; i < 3; ++i) fx_chain_turn(2, down);
    CHECK(!std::strcmp(popup, "2/2 empty") && !fx_chain_engine(0));
    link::update(); CHECK(sent == 20 && mailbox.read(0, got) && got.effect == 0);
    // Several edits between updates make one group; a negative value is never sent.
    fx_chain_edit(1, 2, 5); fx_chain_edit(1, 2, 9); fx_chain_edit(1, 3, -4);
    link::update(); link::update();
    CHECK(sent == 30 && mailbox.read(1, got) && got.effect == 2 && got.values[2] == 9 && got.values[3] == 0);
    link::send_key(0, false);
    CHECK(!fx_chain_turn(0, up));
    link::clear_tails(); link::update();
    CHECK(sent == 50 && mailbox.read(0, got) && got.epoch == 1 && mailbox.read(1, got) && got.epoch == 1);
    std::puts("ok");
}
