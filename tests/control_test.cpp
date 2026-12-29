// Host check of the FX key gesture and the link's sending side, run by sdk.py test --extension (README.md).
#include "../platform/fx_chain/control.cpp"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

opxy::platform::SendChain sdk_send_chain, sdk_send_chain_loaded;
u32 sdk_send_chain_live = 0, sdk_send_chain_project = 0;
static u32 selected = 0, sent = 0;
struct None { void operator()() const {} };
static fx_chain::Mailbox<None> mailbox;
void fx_chain_send_word(u32 id, i32 value) { ++sent; CHECK(mailbox.receive(id, value)); }
u32 fx_chain_selected() { return selected; }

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
    CHECK(fx_chain_turn(0, up) && fx_chain_second(0) && !fx_chain_second(1));
    CHECK(fx_chain_turn(0, down) && !fx_chain_second(0));
    CHECK(fx_chain_turn(1, up) && fx_chain_turn(3, up) && !fx_chain_second(0));
    link::update(); CHECK(sent == 0 && fx_chain_engine(0) == fx_chain::empty);  // looking changes nothing
    // A choice from stock's list waits for the next update; the last one wins, and a negative setting is never sent.
    i32 defaults[8] = {1, 2, 3, 4, 5, 6, 7, -8};
    fx_chain_load(0, 62, defaults); defaults[0] = 9; fx_chain_load(0, 0, defaults);
    fx_chain_load(2, 1, defaults); fx_chain_load(1, fx_chain::effect_limit, defaults);
    CHECK(fx_chain_engine(0) == fx_chain::empty);
    link::update(); link::update();
    CHECK(sent == 10 && mailbox.read(0, got) && got.effect == 0 && !mailbox.read(1, got));
    CHECK(got.values[0] == 9 && got.values[6] == 7 && got.values[7] == 0 && fx_chain_value(0, 1) == 2);
    choices[1].count = 1; choices[1].effect = 5;                            // half written: left for later
    link::update(); CHECK(sent == 10 && fx_chain_engine(1) == fx_chain::empty);
    choices[1].count = 2; link::update(); CHECK(sent == 20 && fx_chain_engine(1) == 5);
    // A click of encoder 1 empties the slot shown, the next puts the same effect back, settings included.
    fx_chain_edit(0, 1, 77);
    link::update(); sent = 0;
    CHECK(fx_chain_click(0, 0) && fx_chain_engine(0) == 0);                 // the first position is shown
    CHECK(fx_chain_turn(0, up) && fx_chain_turn(2, down) && fx_chain_click(0, 2) && fx_chain_engine(0) == 0);
    CHECK(!fx_chain_click(1, 0) && !fx_chain_click(2, 0));                  // key 8 is up; not a send
    CHECK(fx_chain_click(0, 0));
    link::update(); CHECK(sent == 10 && mailbox.read(0, got) && got.effect == fx_chain::empty);
    CHECK(fx_chain_click(0, 0));
    link::update(); CHECK(sent == 20 && mailbox.read(0, got) && got.effect == 0 && got.values[1] == 77);
    // One that never held an effect stays as it is, and a new choice replaces an emptied one.
    positions[1].slot = fx_chain::initial_slot(); positions[1].shown = true;
    link::send_key(1, true); CHECK(fx_chain_click(1, 0) && fx_chain_engine(1) == fx_chain::empty && !positions[1].unsent);
    link::send_key(1, false); positions[1].slot.effect = 5; positions[1].shown = false;
    CHECK(fx_chain_click(0, 0)); fx_chain_load(0, 62, defaults); link::update(); CHECK(fx_chain_engine(0) == 62);
    CHECK(fx_chain_click(0, 0) && fx_chain_engine(0) == fx_chain::empty);
    // Several edits between updates make one group.
    link::update(); sent = 0;
    fx_chain_edit(1, 2, 5); fx_chain_edit(1, 2, 9); fx_chain_edit(1, 3, -4);
    link::update(); link::update();
    CHECK(sent == 10 && mailbox.read(1, got) && got.effect == 5 && got.values[2] == 9 && got.values[3] == 0);
    // The row, on a grey frame: nothing outside its black box, and one square per position.
    using namespace fx_chain::marks;
    static Pixel frame[width * column];
    const auto pixel = [](u32 x, u32 y) { return frame[(width - 1 - x) * column + y]; };
    const auto paint = [](u32 shown, u32 used, u32 count) {
        for (u32 i = 0; i < width * column; ++i) frame[i] = 0x1234;
        draw(frame, shown, used, count);
    };
    for (u32 count = 1; count <= 4; ++count) {
        paint(count - 1, 1, count);
        const u32 total = row_width(count);
        for (u32 x = 0; x < width; ++x) for (u32 y = 0; y < column; ++y) {
            const bool row = x - (left - border) < total + 2 * border && y - (top - border) < square + 2 * border;
            CHECK((pixel(x, y) != 0x1234) == row);
            CHECK(!row || pixel(x, y) == pixel(x, 2 * top + square - 1 - y));  // the same upside down
        }
        for (u32 i = 0; i < count; ++i) {
            const u32 x = left + letter + wire + i * (square + wire);
            CHECK(pixel(x, top) == (i == count - 1 ? white : grey));
            CHECK((pixel(x + 7, top + 7) == black) == (i != 0));
            CHECK(pixel(x - 1, top + 7) == black && pixel(x + square, top + 7) == black);  // dots stop short
        }
    }
    fx_chain_draw(frame, 2, true);                                                // not a send
    CHECK(fx_chain_turn(0, down));
    fx_chain_draw(frame, 0, true);                                                // 1/2, second position empty
    CHECK(pixel(38, 33) == white && pixel(45, 40) == white && pixel(70, 33) == grey && pixel(77, 40) == black);
    // On a machine's own screen the row shows only while the key is held.
    frame[(width - 1 - 38) * column + 33] = 0x1234; fx_chain_draw(frame, 0, false); CHECK(pixel(38, 33) == white);
    link::send_key(0, false);
    frame[(width - 1 - 38) * column + 33] = 0x1234; fx_chain_draw(frame, 0, false); CHECK(pixel(38, 33) == 0x1234);
    CHECK(!fx_chain_turn(0, up) && !fx_chain_click(0, 0));
    // A project's change empties both slots, or gives them what it was saved with, and stops their tails.
    CHECK(!sdk_send_chain_live);
    link::project(0); link::update(); CHECK(sent == 0 || !sdk_send_chain_live);
    sent = 0;
    link::project(100); link::update();
    CHECK(sent == 20 && sdk_send_chain_live && mailbox.read(0, got) && got.effect == fx_chain::empty && got.epoch == 1);
    CHECK(mailbox.read(1, got) && got.effect == fx_chain::empty && !sdk_send_chain.slots[0][0].used);
    link::project(100); link::update(); CHECK(sent == 20);                  // the same one
    fx_chain_load(1, 0, defaults); link::update(); fx_chain_edit(1, 2, 44); link::update();
    const auto& kept = sdk_send_chain.slots[1][0];
    CHECK(sent == 40 && kept.used && kept.effect == 0 && kept.values[0] == 9 && kept.values[2] == 44);
    sdk_send_chain_loaded.slots[0][0] = {1, 62, {5, 6, 7, 8, 9, 10, 11, 12}};
    sdk_send_chain_project = 200;                                           // loaded, not open yet
    link::project(100); link::update(); CHECK(sent == 40 && sdk_send_chain_project == 200);
    fx_chain_load(1, 3, defaults);                                          // chosen for the project being left
    link::project(200); link::update();
    CHECK(sent == 60 && !sdk_send_chain_project && fx_chain_engine(0) == 62 && fx_chain_value(0, 7) == 12);
    CHECK(fx_chain_engine(1) == fx_chain::empty && !kept.used && sdk_send_chain.slots[0][0].values[1] == 6);
    CHECK(mailbox.read(0, got) && got.effect == 62 && got.epoch == 2 && !fx_chain_second(0));
    sdk_send_chain_loaded.slots[0][0].values[1] = 60; sdk_send_chain_project = 200;  // opened again
    link::project(200); link::update(); CHECK(fx_chain_value(0, 1) == 60);
    link::project(300); link::update(); CHECK(fx_chain_engine(0) == fx_chain::empty);  // nothing saved with it
    std::puts("ok");
}
