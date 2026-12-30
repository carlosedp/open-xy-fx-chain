// Host check of the FX key gesture and the link's sending side, run by sdk.py test --extension (README.md).
#include "../platform/fx_chain/control.cpp"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

/// Two sends with three patterns each: the first effect and the track's 58 words.
struct Pattern { u32 effect; i32 words[58]; };
static Pattern patterns[2][3];
static u32 pattern = 0, stores = 0;
static i32 live[2][58];
static u32 playing[2];
i32* fx_chain_words(u32 send) { return patterns[send][pattern].words; }
void fx_chain_store(i32* words, u32 index, i32 value) { ++stores; words[index] = value; }
void fx_chain_play(u32 send, u32 index, i32 value) { live[send][index] = value; }
u32 fx_chain_first(const i32* words) { return words[-1]; }
void fx_chain_set_first(u32 send, i32* words, u32 effect) { words[-1] = static_cast<i32>(effect); playing[send] = effect; }
static u32 selected = 0, sent = 0;
struct None { void operator()() const {} };
static fx_chain::Mailbox<None> mailbox;
void fx_chain_send_word(u32 id, i32 value) { ++sent; CHECK(mailbox.receive(id, value)); }
u32 fx_chain_selected() { return selected; }

int main() {
    namespace link = opxy::experimental::fx_chain;
    const i32 up[3] = {1 << 24, 1, 0}, down[3] = {-(1 << 24), -1, 0}, still[3] = {0, 0, 0};
    fx_chain::Slot got;
    fx_chain_edit(0, 0, 5); link::update(); CHECK(sent == 0 && stores == 0);   // no project is open
    link::project(100); link::update();
    CHECK(sent == 20 && stores == 0 && mailbox.read(0, got) && mailbox.read(1, got) && got.effect == fx_chain::empty);
    sent = 0;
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
    // The pattern keeps the effect, and settings come back to 15 bits.
    const auto full = opxy::i32(0x7fffffff);
    patterns[0][0] = patterns[1][0] = {}; pattern = 0;
    link::update(); CHECK(fx_chain_engine(0) == fx_chain::empty && fx_chain_engine(1) == fx_chain::empty);  // cleared
    const i32 set[8] = {full, 0, 0x12345678, 1 << 30, 5, 6 << 16, 7 << 24, 0x7ffe0000};
    fx_chain_load(0, 0, set); link::update();
    const i32* words = patterns[0][0].words;
    CHECK(static_cast<u32>(words[42]) == 0x46580000u && words[43] == 0x7fff && words[44] == 0x40001234 && !words[47]);
    for (u32 i = 0; i < 58; ++i) CHECK((i >= 42 && i < 48) || !words[i]);
    stores = 0; link::update(); CHECK(stores == 0);
    // Another pattern: its own effect, or none. An edit that had not been written is not given to it.
    fx_chain_edit(0, 0, 9 << 16); sent = 0;
    pattern = 1; link::update();
    CHECK(sent == 10 && stores == 0 && mailbox.read(0, got) && got.effect == fx_chain::empty && !patterns[0][1].words[42]);
    link::update(); CHECK(sent == 10);
    fx_chain_load(0, 62, set); link::update(); CHECK(patterns[0][1].words[42] == 0x4658003e);
    const u32 epoch = positions[0].slot.epoch;
    pattern = 0; link::update();
    CHECK(fx_chain_engine(0) == 0 && fx_chain_value(0, 0) == full && fx_chain_value(0, 1) == 0);
    CHECK(fx_chain_value(0, 2) >> 16 == 0x1234 && positions[0].slot.epoch == epoch);
    // An emptied slot is one in its pattern, and its effect still comes back.
    link::send_key(0, true); CHECK(fx_chain_turn(0, up) && fx_chain_click(0, 0));
    link::update(); CHECK(words[42] == 0x46580100);
    pattern = 1; link::update(); CHECK(fx_chain_engine(0) == 62);
    pattern = 0; link::update(); CHECK(fx_chain_engine(0) == fx_chain::empty);
    CHECK(fx_chain_click(0, 0)); link::update(); CHECK(words[42] == 0x46580000 && fx_chain_value(0, 0) == full);
    // A paste over the open pattern, and words that are not the link's.
    patterns[0][0] = patterns[0][1]; link::update(); CHECK(fx_chain_engine(0) == 62);
    patterns[0][0].words[42] = 0x4658003f; link::update(); CHECK(fx_chain_engine(0) == fx_chain::empty);
    patterns[0][0].words[42] = 62; link::update(); CHECK(fx_chain_engine(0) == fx_chain::empty && words[42] == 62);
    // Encoder 2 moves the effect shown, with its settings and shift row; the page goes along.
    Pattern& p = patterns[0][0];
    p = {5, {}}; for (u32 i = 0; i < 8; ++i) p.words[i] = static_cast<i32>(i + 1) << 24;
    p.words[36] = 77; p.words[40] = 40;
    CHECK(fx_chain_turn(0, down)); link::update();
    CHECK(fx_chain_turn(1, up)); link::update(); CHECK(p.effect == 5 && !fx_chain_second(0));  // nothing to change with
    fx_chain_load(0, 62, set); link::update(); p.words[47] = 88; link::update();
    CHECK(fx_chain_turn(1, down)); link::update(); CHECK(p.effect == 5);                      // already the first
    sent = 0;
    CHECK(fx_chain_turn(1, up) && fx_chain_turn(1, up)); link::update(); link::update();
    CHECK(p.effect == 62 && playing[0] == 62 && fx_chain_second(0) && fx_chain_engine(0) == 5 && sent == 10);
    CHECK(p.words[0] >> 16 == 0x7fff && live[0][0] == p.words[0] && live[0][36] == 88 && p.words[36] == 88);
    CHECK(p.words[42] == 0x46580005 && p.words[47] == 77 && p.words[40] == 40 && fx_chain_value(0, 7) == 8 << 24);
    CHECK(fx_chain_turn(1, up)); link::update(); CHECK(p.effect == 62);                       // already the last
    CHECK(fx_chain_turn(1, down)); link::update();
    CHECK(p.effect == 5 && p.words[7] == 8 << 24 && p.words[36] == 77 && !fx_chain_second(0) && fx_chain_engine(0) == 62);
    CHECK(fx_chain_turn(1, up)); pattern = 1; link::update(); pattern = 0; link::update(); CHECK(p.effect == 5);
    // The second effect's shift row: its own, kept with the pattern and sent to the audio side.
    sent = 0; fx_chain_edit_row(0, 99); link::update();
    CHECK(p.words[47] == 99 && live[0][47] == 99 && p.words[36] == 77 && fx_chain_row(0) == 99 && sent == 0);
    p.words[47] = 98; link::update(); CHECK(fx_chain_row(0) == 98 && live[0][47] == 98);
    fx_chain_load(0, 62, set); link::update(); CHECK(p.words[47] == 0 && live[0][47] == 0);  // another starts at its first choices
    // A change of project stops the tails and takes the new one's effects.
    fx_chain_load(1, 3, set);                                               // chosen for the project being left
    patterns[1][0].words[42] = 0x46580005; link::update(); fx_chain_load(1, 3, set);
    CHECK(fx_chain_turn(0, up)); sent = 0;
    link::project(0); link::update(); CHECK(sent == 0);
    link::project(100); link::update(); CHECK(positions[0].slot.epoch == epoch);  // the same one
    link::update(); fx_chain_load(1, 9, set);
    link::project(200); link::update();
    CHECK(mailbox.read(0, got) && got.effect == 62 && got.epoch == epoch + 1 && !fx_chain_second(0));
    CHECK(fx_chain_engine(1) == 3);
    std::puts("ok");
}
