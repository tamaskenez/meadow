#if MEADOW_HAS_SDL

  #include "meadow/sdl/sdl.h"

  #include <gtest/gtest.h>

  #include <chrono>
  #include <cstdint>
  #include <type_traits>

static_assert(sdl_clock::is_steady());
static_assert(std::is_same_v<sdl_clock::duration, std::chrono::nanoseconds>);

TEST(sdl_clock, from_ticks_ns)
{
    EXPECT_EQ(sdl_clock::from_ticks_ns(0).time_since_epoch().count(), 0);
    EXPECT_EQ(sdl_clock::from_ticks_ns(1'500'000'000).time_since_epoch(), std::chrono::milliseconds(1500));
    EXPECT_EQ(sdl_clock::from_ticks_ns(1) - sdl_clock::from_ticks_ns(0), std::chrono::nanoseconds(1));
}

TEST(sdl_clock, duration_from_seconds)
{
    EXPECT_EQ(sdl_clock::duration_from_seconds(0.0), sdl_clock::duration::zero());
    EXPECT_EQ(sdl_clock::duration_from_seconds(1.5), std::chrono::milliseconds(1500));
    EXPECT_EQ(sdl_clock::duration_from_seconds(0.25), std::chrono::milliseconds(250));
    EXPECT_EQ(sdl_clock::duration_from_seconds(-2.0), std::chrono::seconds(-2));
    EXPECT_EQ(sdl_clock::duration_from_seconds(3600.0), std::chrono::hours(1));
}

TEST(sdl_clock, now_uses_sdl_ticks)
{
    // SDL_GetTicksNS works without SDL_Init.
    const auto before = sdl_clock::from_ticks_ns(SDL_GetTicksNS());
    const auto t1 = sdl_clock::now();
    const auto t2 = sdl_clock::now();
    const auto after = sdl_clock::from_ticks_ns(SDL_GetTicksNS());
    EXPECT_LE(before, t1);
    EXPECT_LE(t1, t2);
    EXPECT_LE(t2, after);
}

#endif
