#if MEADOW_HAS_SDL

  #include "meadow/sdl/sdl.h"

  #include <gtest/gtest.h>

  #include <SDL3/SDL_events.h>
  #include <SDL3/SDL_init.h>
  #include <SDL3/SDL_properties.h>

  #include <algorithm>
  #include <any>
  #include <chrono>
  #include <cstdint>
  #include <memory>
  #include <string>
  #include <type_traits>
  #include <utility>
  #include <vector>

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

// sdl_unique_ptr: explicit construction from a pointer, deduction guide, unique_ptr semantics, no size overhead.
template<class T>
constexpr bool sdl_unique_ptr_traits()
{
    using P = sdl_unique_ptr<T>;
    static_assert(std::is_base_of_v<std::unique_ptr<T, typename P::deleter_type>, P>);
    static_assert(std::is_same_v<decltype(sdl_unique_ptr(static_cast<T*>(nullptr))), P>);
    static_assert(std::is_nothrow_default_constructible_v<P>);
    static_assert(std::is_constructible_v<P, T*>);
    static_assert(!std::is_convertible_v<T*, P>);
    static_assert(!std::is_copy_constructible_v<P> && !std::is_copy_assignable_v<P>);
    static_assert(std::is_nothrow_move_constructible_v<P> && std::is_nothrow_move_assignable_v<P>);
    static_assert(sizeof(P) == sizeof(T*));
    return true;
}
static_assert(sdl_unique_ptr_traits<SDL_Window>());
static_assert(sdl_unique_ptr_traits<SDL_Renderer>());
static_assert(sdl_unique_ptr_traits<SDL_Texture>());
static_assert(sdl_unique_ptr_traits<SDL_Surface>());
static_assert(sdl_unique_ptr_traits<SDL_Palette>());
static_assert(sdl_unique_ptr_traits<SDL_GPUDevice>());
static_assert(sdl_unique_ptr_traits<SDL_AudioStream>());
  #if MEADOW_HAS_SDL_MIXER == 1
static_assert(sdl_unique_ptr_traits<MIX_Mixer>());
static_assert(sdl_unique_ptr_traits<MIX_Audio>());
static_assert(sdl_unique_ptr_traits<MIX_Track>());
static_assert(sdl_unique_ptr_traits<MIX_AudioDecoder>());
  #endif

TEST(sdl_unique_ptr, default_is_empty)
{
    const sdl_unique_ptr<SDL_Window> w;
    EXPECT_FALSE(w);
    EXPECT_EQ(w.get(), nullptr);
    // Destroying empty pointers of every type is a no-op.
    const sdl_unique_ptr<SDL_Renderer> r;
    const sdl_unique_ptr<SDL_Texture> t;
    const sdl_unique_ptr<SDL_GPUDevice> g;
    sdl_unique_ptr<SDL_Surface> s(nullptr);
    EXPECT_FALSE(s);
}

// SDL_Surface and SDL_Palette are reference counted, so the deleter call can be observed: with an extra reference,
// the destroy function only decrements the count.
TEST(sdl_unique_ptr, destroys_surface_and_palette)
{
    SDL_Surface* raw_surface = SDL_CreateSurface(4, 4, SDL_PIXELFORMAT_RGBA32);
    ASSERT_NE(raw_surface, nullptr) << SDL_GetError();
    ++raw_surface->refcount;
    {
        const sdl_unique_ptr surface(raw_surface);
        EXPECT_EQ(surface.get(), raw_surface);
        EXPECT_EQ(raw_surface->refcount, 2);
    }
    EXPECT_EQ(raw_surface->refcount, 1);

    SDL_Palette* raw_palette = SDL_CreatePalette(16);
    ASSERT_NE(raw_palette, nullptr) << SDL_GetError();
    ++raw_palette->refcount;
    {
        sdl_unique_ptr palette(raw_palette);
        // Moving transfers the ownership, the moved-from pointer doesn't destroy.
        sdl_unique_ptr<SDL_Palette> other = std::move(palette);
        EXPECT_FALSE(palette); // NOLINT(bugprone-use-after-move)
        EXPECT_EQ(other.get(), raw_palette);
        EXPECT_EQ(raw_palette->refcount, 2);
    }
    EXPECT_EQ(raw_palette->refcount, 1);

    // reset() destroys the old object.
    sdl_unique_ptr<SDL_Surface> surface(raw_surface);
    ++raw_surface->refcount;
    surface.reset();
    EXPECT_EQ(raw_surface->refcount, 1);
    // release() gives up the ownership without destroying.
    surface.reset(raw_surface);
    EXPECT_EQ(surface.release(), raw_surface);
    EXPECT_EQ(raw_surface->refcount, 1);

    SDL_DestroySurface(raw_surface);
    SDL_DestroyPalette(raw_palette);
}

TEST(sdl_unique_ptr, renderer_texture_audio_stream)
{
    // Objects which don't need an initialized video or audio subsystem. The texture must be destroyed before its
    // renderer: declaration order.
    const sdl_unique_ptr surface(SDL_CreateSurface(16, 16, SDL_PIXELFORMAT_RGBA32));
    ASSERT_TRUE(surface) << SDL_GetError();
    const sdl_unique_ptr renderer(SDL_CreateSoftwareRenderer(surface.get()));
    ASSERT_TRUE(renderer) << SDL_GetError();
    const sdl_unique_ptr texture(
      SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, 8, 8)
    );
    ASSERT_TRUE(texture) << SDL_GetError();
    EXPECT_EQ(SDL_GetRendererFromTexture(texture.get()), renderer.get());

    const SDL_AudioSpec spec{.format = SDL_AUDIO_F32, .channels = 2, .freq = 48000};
    const sdl_unique_ptr stream(SDL_CreateAudioStream(&spec, &spec));
    ASSERT_TRUE(stream) << SDL_GetError();
    EXPECT_EQ(SDL_GetAudioStreamAvailable(stream.get()), 0);
}

namespace
{
int g_int = 0;
bool return_bool(bool b)
{
    return b;
}
} // namespace

TEST(sdl, check_sdl_success_returns_the_result)
{
    EXPECT_EQ(CHECK_SDL(return_bool(true)), true);
    EXPECT_EQ(EXPECT_SDL(return_bool(true)), true);
    EXPECT_EQ(CHECK_SDL(&g_int), &g_int);
    EXPECT_EQ(CHECK_SDL(42), 42);
    EXPECT_EQ(CHECK_SDL(-1), -1);
    EXPECT_EQ(CHECK_SDL(uint32_t(7)), uint32_t(7));
    EXPECT_EQ(EXPECT_SDL(0.5f), 0.5f);
}

  #if GTEST_HAS_DEATH_TEST
TEST(sdlDeathTest, check_sdl_failure_terminates)
{
    // Failure: false, nullptr, zero. The location and SDL_GetError() are logged.
    EXPECT_DEATH(
      {
          SDL_SetError("test error 1");
          std::ignore = CHECK_SDL(return_bool(false));
      },
      "test error 1"
    );
    EXPECT_DEATH(
      {
          SDL_SetError("test error 2");
          std::ignore = CHECK_SDL(static_cast<int*>(nullptr));
      },
      "sdl_test.cpp:.*test error 2"
    );
    EXPECT_DEATH(std::ignore = CHECK_SDL(0), "");
    EXPECT_DEATH(std::ignore = CHECK_SDL(0.0), "");
}
  #endif

  #if defined(NDEBUG)
TEST(sdl, expect_sdl_failure_returns_the_result_in_release)
{
    EXPECT_EQ(EXPECT_SDL(return_bool(false)), false);
    EXPECT_EQ(EXPECT_SDL(static_cast<int*>(nullptr)), nullptr);
    EXPECT_EQ(EXPECT_SDL(0), 0);
}
  #elif GTEST_HAS_DEATH_TEST
TEST(sdlDeathTest, expect_sdl_failure_asserts_in_debug)
{
    EXPECT_DEATH(std::ignore = EXPECT_SDL(return_bool(false)), "");
}
  #endif

TEST(sdl, get_user_event_type_any)
{
    const auto t = get_user_event_type_any();
    EXPECT_GE(t, uint32_t(SDL_EVENT_USER));
    EXPECT_LE(t, uint32_t(SDL_EVENT_LAST));
    // Registered once.
    EXPECT_EQ(get_user_event_type_any(), t);
}

TEST(sdl, sdl_user_event_cast)
{
    SDL_Event event;
    SDL_zero(event);
    event.type = get_user_event_type_any();
    EXPECT_EQ(sdl_user_event_cast(&event, get_user_event_type_any()), &event.user);
    EXPECT_EQ(sdl_user_event_cast(&event, get_user_event_type_any() + 1), nullptr);
    event.type = SDL_EVENT_QUIT;
    EXPECT_EQ(sdl_user_event_cast(&event, get_user_event_type_any()), nullptr);
}

TEST(sdl, push_sdl_user_event_any)
{
    ASSERT_TRUE(SDL_Init(SDL_INIT_EVENTS)) << SDL_GetError();
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);

    push_sdl_user_event_any(42);
    push_sdl_user_event_any(std::string("hello"));
    const std::vector<int> v = {1, 2, 3};
    push_sdl_user_event_any(v); // Copied.

    vector<std::any*> payloads;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (const auto* ue = sdl_user_event_cast(&event, get_user_event_type_any())) {
            EXPECT_GT(ue->timestamp, 0u);
            payloads.push_back(static_cast<std::any*>(ue->data1));
        }
    }
    ASSERT_EQ(payloads.size(), 3);
    EXPECT_EQ(std::any_cast<int>(*payloads[0]), 42);
    EXPECT_EQ(std::any_cast<std::string>(*payloads[1]), "hello");
    EXPECT_EQ(std::any_cast<std::vector<int>>(*payloads[2]), v);
    for (auto* p : payloads) {
        delete p; // The receiver owns the payload.
    }
    SDL_QuitSubSystem(SDL_INIT_EVENTS);
}

TEST(sdl, sdl_event_cast)
{
    SDL_Event event;
    SDL_zero(event);
    const auto check =
      [&](SDL_EventType type, bool quit, bool motion, bool key, bool button, bool finger, bool window) {
          event.type = type;
          SCOPED_TRACE(format("type = {}", uint32_t(type)));
          EXPECT_EQ(sdl_event_cast<SDL_QuitEvent>(&event) != nullptr, quit);
          EXPECT_EQ(sdl_event_cast<SDL_MouseMotionEvent>(&event) != nullptr, motion);
          EXPECT_EQ(sdl_event_cast<SDL_KeyboardEvent>(&event) != nullptr, key);
          EXPECT_EQ(sdl_event_cast<SDL_MouseButtonEvent>(&event) != nullptr, button);
          EXPECT_EQ(sdl_event_cast<SDL_TouchFingerEvent>(&event) != nullptr, finger);
          EXPECT_EQ(sdl_event_cast<SDL_WindowEvent>(&event) != nullptr, window);
      };
    check(SDL_EVENT_QUIT, true, false, false, false, false, false);
    check(SDL_EVENT_MOUSE_MOTION, false, true, false, false, false, false);
    check(SDL_EVENT_KEY_DOWN, false, false, true, false, false, false);
    check(SDL_EVENT_KEY_UP, false, false, true, false, false, false);
    check(SDL_EVENT_MOUSE_BUTTON_DOWN, false, false, false, true, false, false);
    check(SDL_EVENT_MOUSE_BUTTON_UP, false, false, false, true, false, false);
    check(SDL_EVENT_FINGER_DOWN, false, false, false, false, true, false);
    check(SDL_EVENT_FINGER_MOTION, false, false, false, false, true, false);
    check(SDL_EVENT_FINGER_CANCELED, false, false, false, false, true, false);
    check(SDL_EVENT_WINDOW_FIRST, false, false, false, false, false, true);
    check(SDL_EVENT_WINDOW_RESIZED, false, false, false, false, false, true);
    check(SDL_EVENT_WINDOW_LAST, false, false, false, false, false, true);
    check(SDL_EVENT_MOUSE_WHEEL, false, false, false, false, false, false);
    check(SDL_EVENT_USER, false, false, false, false, false, false);

    event.type = SDL_EVENT_KEY_DOWN;
    event.key.key = SDLK_A;
    EXPECT_EQ(sdl_event_cast<SDL_KeyboardEvent>(&event), &event.key);
    EXPECT_EQ(sdl_event_cast<SDL_KeyboardEvent>(&event)->key, SDLK_A);
}

TEST(sdl, sdl_get_event_description)
{
    SDL_Event event;
    SDL_zero(event);
    event.type = SDL_EVENT_QUIT;
    char buf[1000];
    const int n = SDL_GetEventDescription(&event, buf, sizeof(buf));
    ASSERT_GT(n, 0);
    const auto d = sdl_get_event_description(&event);
    EXPECT_EQ(d, std::string(buf));
    EXPECT_EQ(d.size(), size_t(n));
    EXPECT_NE(d.find("SDL_EVENT_QUIT"), std::string::npos) << d;
}

TEST(sdl, sdl_get_render_drivers)
{
    const auto drivers = sdl_get_render_drivers();
    EXPECT_EQ(drivers.size(), size_t(SDL_GetNumRenderDrivers()));
    EXPECT_TRUE(std::ranges::contains(drivers, std::string_view("software")));
}

TEST(sdl, properties)
{
    const SDL_PropertiesID props = SDL_CreateProperties();
    ASSERT_NE(props, 0u) << SDL_GetError();
    EXPECT_TRUE(sdl_enumerate_properties(props).empty());

    int x = 0;
    ASSERT_TRUE(SDL_SetPointerProperty(props, "pointer", &x));
    ASSERT_TRUE(SDL_SetStringProperty(props, "string", "hello"));
    ASSERT_TRUE(SDL_SetNumberProperty(props, "number", -12345678901));
    ASSERT_TRUE(SDL_SetFloatProperty(props, "float", 1.5f));
    ASSERT_TRUE(SDL_SetBooleanProperty(props, "bool_true", true));
    ASSERT_TRUE(SDL_SetBooleanProperty(props, "bool_false", false));

    auto names = sdl_enumerate_properties(props);
    std::ranges::sort(names);
    EXPECT_EQ(names, (vector<string>{"bool_false", "bool_true", "float", "number", "pointer", "string"}));

    EXPECT_EQ(sdl_get_property_as_string(props, "pointer"), format("{}", static_cast<void*>(&x)));
    EXPECT_EQ(sdl_get_property_as_string(props, "string"), "hello");
    EXPECT_EQ(sdl_get_property_as_string(props, "number"), "-12345678901");
    EXPECT_EQ(sdl_get_property_as_string(props, "float"), "1.5"); // Shortest representation.
    EXPECT_EQ(sdl_get_property_as_string(props, "bool_true"), "true");
    EXPECT_EQ(sdl_get_property_as_string(props, "bool_false"), "false");
  #if GTEST_HAS_DEATH_TEST
    EXPECT_DEATH(std::ignore = sdl_get_property_as_string(props, "missing"), "pt != SDL_PROPERTY_TYPE_INVALID");
  #endif
    SDL_DestroyProperties(props);
}

TEST(sdl, get_sdl_renderer_info_software)
{
    const sdl_unique_ptr surface(SDL_CreateSurface(16, 16, SDL_PIXELFORMAT_RGBA32));
    ASSERT_TRUE(surface) << SDL_GetError();
    const sdl_unique_ptr renderer(SDL_CreateSoftwareRenderer(surface.get()));
    ASSERT_TRUE(renderer) << SDL_GetError();

    const auto ri = get_sdl_renderer_info(renderer.get());
    EXPECT_EQ(ri.name, "software");
    EXPECT_FALSE(ri.vsync.empty());
    EXPECT_FALSE(ri.vsync.starts_with("<ERROR")) << ri.vsync;
    EXPECT_FALSE(ri.gpu_device_info.has_value());
    const auto find_prop = [&](std::string_view name) -> const std::string* {
        for (const auto& [k, v] : ri.props) {
            if (k == name) {
                return &v;
            }
        }
        return nullptr;
    };
    const auto* name = find_prop(SDL_PROP_RENDERER_NAME_STRING);
    ASSERT_NE(name, nullptr);
    EXPECT_EQ(*name, "software");
    // Colorspaces and texture formats are listed by name.
    const auto* colorspace = find_prop(SDL_PROP_RENDERER_OUTPUT_COLORSPACE_NUMBER);
    ASSERT_NE(colorspace, nullptr);
    EXPECT_TRUE(colorspace->starts_with("SDL_COLORSPACE_")) << *colorspace;
    const auto* formats = find_prop(SDL_PROP_RENDERER_TEXTURE_FORMATS_POINTER);
    ASSERT_NE(formats, nullptr);
    EXPECT_NE(formats->find("SDL_PIXELFORMAT_"), std::string::npos) << *formats;
}

  #if MEADOW_HAS_SDL_MIXER == 1
TEST(sdl, get_extensions_for_mix_decoders)
{
    ASSERT_TRUE(MIX_Init()) << SDL_GetError();
    const auto extensions = get_extensions_for_mix_decoders();
    // WAV is always built in.
    EXPECT_TRUE(std::ranges::contains(extensions, std::string_view("wav")));
    for (const auto& e : extensions) {
        EXPECT_FALSE(e.empty());
        EXPECT_FALSE(e.starts_with('.')) << e;
    }
    MIX_Quit();
}
  #endif

#endif
