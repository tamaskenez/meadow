#include "meadow/music.h"

#include <gtest/gtest.h>

#include <cctype>
#include <string>
#include <type_traits>

TEST(music, hz2midi)
{
    EXPECT_DOUBLE_EQ(hz2midi(440.0), 69.0);
    EXPECT_DOUBLE_EQ(hz2midi(2 * 440.0), 69.0 + 12.0);
    EXPECT_DOUBLE_EQ(hz2midi(440.0 / pow(2.0, (9.0 / 12.0))), 60.0);
}

TEST(music, midi2hz)
{
    EXPECT_DOUBLE_EQ(440.0, midi2hz(69.0));
    EXPECT_DOUBLE_EQ(2 * 440.0, midi2hz(69.0 + 12.0));
    EXPECT_DOUBLE_EQ(440.0 / pow(2.0, (9.0 / 12.0)), midi2hz(60.0));
}

TEST(music, ratio2semitones)
{
    EXPECT_DOUBLE_EQ(ratio2semitones(0.5), -12.0);
    EXPECT_DOUBLE_EQ(ratio2semitones(1.0), 0.0);
    EXPECT_DOUBLE_EQ(ratio2semitones(pow(2.0, 1.0 / 12.0)), 1.0);
    EXPECT_DOUBLE_EQ(ratio2semitones(2.0), 12.0);
}

TEST(music, semitones2ratio)
{
    EXPECT_DOUBLE_EQ(0.5, semitones2ratio(-12.0));
    EXPECT_DOUBLE_EQ(1.0, semitones2ratio(0.0));
    EXPECT_DOUBLE_EQ(pow(2.0, 1.0 / 12.0), semitones2ratio(1.0));
    EXPECT_DOUBLE_EQ(2.0, semitones2ratio(12.0));
}

TEST(music, musical_note_letter_to_semitones_from_c)
{
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('c', false), 0);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('d', false), 2);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('e', false), 4);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('f', false), 5);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('g', false), 7);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('a', false), 9);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('b', false), 11);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('h', false), std::nullopt);

    EXPECT_EQ(musical_note_letter_to_semitones_from_c('b', true), 10);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('h', true), 11);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('a', true), 9);

    EXPECT_EQ(musical_note_letter_to_semitones_from_c('C', false), 0);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('B', false), 11);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('H', true), 11);

    EXPECT_EQ(musical_note_letter_to_semitones_from_c('x', false), std::nullopt);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('#', true), std::nullopt);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('\0', false), std::nullopt);
}

TEST(music, midi_note_name_to_number)
{
    EXPECT_EQ(midi_note_name_to_number("a4"), 69);
    EXPECT_EQ(midi_note_name_to_number("c4"), 60);
    EXPECT_EQ(midi_note_name_to_number("b3"), 59);
    EXPECT_EQ(midi_note_name_to_number("a0"), 21);
    EXPECT_EQ(midi_note_name_to_number("c8"), 108);
    EXPECT_EQ(midi_note_name_to_number("c-1"), 0);
    EXPECT_EQ(midi_note_name_to_number("A4"), 69);

    EXPECT_EQ(midi_note_name_to_number("c#4"), 61);
    EXPECT_EQ(midi_note_name_to_number("C#4"), 61);
    EXPECT_EQ(midi_note_name_to_number("eb2"), 39);
    EXPECT_EQ(midi_note_name_to_number("bb3"), 58);
    EXPECT_EQ(midi_note_name_to_number("f##4"), 67);
    EXPECT_EQ(midi_note_name_to_number("cb4"), 59);
    EXPECT_EQ(midi_note_name_to_number("b#3"), 60);

    EXPECT_EQ(midi_note_name_to_number(""), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("c"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("c#"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("x4"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("h4"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("c4x"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("c 4"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("c+4"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("4c"), std::nullopt);

    // Consistent with midi2hz.
    EXPECT_DOUBLE_EQ(midi2hz(*midi_note_name_to_number("a4")), 440.0);
    EXPECT_DOUBLE_EQ(midi2hz(*midi_note_name_to_number("a5")), 880.0);
}

TEST(music, conversions_accept_integer_and_float_arguments)
{
    static_assert(std::is_same_v<decltype(hz2midi(440)), double>);
    static_assert(std::is_same_v<decltype(midi2hz(69.0f)), double>);
    EXPECT_DOUBLE_EQ(ratio2semitones(2), 12.0);
    EXPECT_DOUBLE_EQ(semitones2ratio(12), 2.0);
    EXPECT_DOUBLE_EQ(hz2midi(880), 81.0);
    EXPECT_DOUBLE_EQ(midi2hz(57), 220.0);
    EXPECT_DOUBLE_EQ(hz2midi(440.0f), 69.0);
    EXPECT_DOUBLE_EQ(midi2hz(81.0f), 880.0);
}

TEST(music, conversions_round_trip)
{
    for (int midi = 0; midi <= 127; ++midi) {
        EXPECT_NEAR(hz2midi(midi2hz(midi)), midi, 1e-9) << midi;
    }
    for (double r : {0.125, 0.3, 1.0, 1.5, 7.0}) {
        EXPECT_NEAR(semitones2ratio(ratio2semitones(r)), r, 1e-12) << r;
    }
    // MIDI 0 and 127 are the ends of the usual range.
    EXPECT_NEAR(midi2hz(0), 8.1757989156437, 1e-12);
    EXPECT_NEAR(midi2hz(127), 12543.853951415975, 1e-9);
}

TEST(music, musical_note_letter_to_semitones_from_c_all_german_letters)
{
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('c', true), 0);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('d', true), 2);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('e', true), 4);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('f', true), 5);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('g', true), 7);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('B', true), 10);
    // Negative chars (non-ASCII bytes) are rejected, not undefined behaviour.
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('\xE9', false), std::nullopt);
    EXPECT_EQ(musical_note_letter_to_semitones_from_c('\xFF', true), std::nullopt);
}

TEST(music, midi_note_name_to_number_more)
{
    EXPECT_EQ(midi_note_name_to_number("g9"), 127);
    EXPECT_EQ(midi_note_name_to_number("c#-1"), 1);
    EXPECT_EQ(midi_note_name_to_number("Eb2"), 39);
    EXPECT_EQ(midi_note_name_to_number("abb4"), 67);
    // Mixed accidentals add up.
    EXPECT_EQ(midi_note_name_to_number("c#b4"), 60);

    EXPECT_EQ(midi_note_name_to_number("c--1"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("c4.0"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("-1"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("#4"), std::nullopt);
    EXPECT_EQ(
      midi_note_name_to_number(
        "\xE9"
        "4"
      ),
      std::nullopt
    );
    EXPECT_EQ(midi_note_name_to_number(std::string_view("c4\0", 3)), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number(std::string_view("a45").substr(0, 2)), 69);
}

TEST(music, midi_note_name_to_number_case_insensitive)
{
    EXPECT_EQ(midi_note_name_to_number("EB2"), 39);
    EXPECT_EQ(midi_note_name_to_number("eB2"), 39);
    EXPECT_EQ(midi_note_name_to_number("BB3"), 58);
    EXPECT_EQ(midi_note_name_to_number("bB3"), 58);
    EXPECT_EQ(midi_note_name_to_number("ABB4"), 67);
    EXPECT_EQ(midi_note_name_to_number("C#B4"), 60);
    for (const char* name : {"c", "C"}) {
        for (const char* acc : {"", "#", "b", "B"}) {
            const std::string upper = std::string(name) + acc + "4";
            std::string lower = upper;
            for (auto& c : lower) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            EXPECT_EQ(midi_note_name_to_number(upper), midi_note_name_to_number(lower)) << upper;
        }
    }
}

TEST(music, midi_note_name_to_number_rejects_out_of_range)
{
    // Ends of the MIDI range.
    EXPECT_EQ(midi_note_name_to_number("c-1"), 0);
    EXPECT_EQ(midi_note_name_to_number("b#-2"), 0);
    EXPECT_EQ(midi_note_name_to_number("g9"), 127);
    EXPECT_EQ(midi_note_name_to_number("abb9"), 127);

    EXPECT_EQ(midi_note_name_to_number("cb-1"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("b-2"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("g#9"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("a9"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("c10"), std::nullopt);
    // Must not overflow int.
    EXPECT_EQ(midi_note_name_to_number("c2147483647"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("c-2147483648"), std::nullopt);
    EXPECT_EQ(midi_note_name_to_number("c99999999999"), std::nullopt);
}
