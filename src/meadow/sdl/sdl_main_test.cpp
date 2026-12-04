// Tests the SDL callbacks of sdl_main.h without running SDL: SDL_MAIN_HANDLED keeps SDL from providing main(), which
// would clash with gtest's. This must be the only file of the test executable that includes sdl_main.h.
#if MEADOW_HAS_SDL

  #define SDL_MAIN_HANDLED
  #include "meadow/sdl/sdl_main.h"

  #include <gtest/gtest.h>

  #include <string>
  #include <vector>

namespace
{
struct Record {
    bool fail_creation = false;
    std::vector<std::string> args;
    int iterations = 0;
    std::vector<SDL_EventType> events;
    std::vector<SDL_AppResult> quit_results;
    bool destroyed = false;
    bool destroyed_before_quit = false;
};

Record record;

class FakeApp final : public SDLApp
{
public:
    ~FakeApp() override
    {
        record.destroyed = true;
    }
    SDL_AppResult SDL_AppIterate() override
    {
        ++record.iterations;
        return record.iterations < 2 ? SDL_APP_CONTINUE : SDL_APP_SUCCESS;
    }
    SDL_AppResult SDL_AppEvent(SDL_Event* event) override
    {
        record.events.push_back(static_cast<SDL_EventType>(event->type));
        return event->type == SDL_EVENT_QUIT ? SDL_APP_SUCCESS : SDL_APP_CONTINUE;
    }
    void SDL_AppQuit(SDL_AppResult result) override
    {
        record.destroyed_before_quit = record.destroyed;
        record.quit_results.push_back(result);
    }
};
} // namespace

SDLApp* make_sdl_app(int argc, char** argv)
{
    record.args.assign(argv, argv + argc);
    return record.fail_creation ? nullptr : new FakeApp;
}

TEST(sdl_main, init_failure)
{
    record = {};
    record.fail_creation = true;
    std::string arg0 = "app";
    char* argv[] = {arg0.data(), nullptr};
    void* appstate = nullptr;
    EXPECT_EQ(SDL_AppInit(&appstate, 1, argv), SDL_APP_FAILURE);
    EXPECT_EQ(appstate, nullptr);
    EXPECT_EQ(record.args, (std::vector<std::string>{"app"}));
}

TEST(sdl_main, callbacks_forward_to_app)
{
    record = {};
    std::string arg0 = "app";
    std::string arg1 = "--flag";
    char* argv[] = {arg0.data(), arg1.data(), nullptr};
    void* appstate = nullptr;
    ASSERT_EQ(SDL_AppInit(&appstate, 2, argv), SDL_APP_CONTINUE);
    ASSERT_NE(appstate, nullptr);
    EXPECT_EQ(record.args, (std::vector<std::string>{"app", "--flag"}));

    EXPECT_EQ(SDL_AppIterate(appstate), SDL_APP_CONTINUE);
    EXPECT_EQ(SDL_AppIterate(appstate), SDL_APP_SUCCESS);
    EXPECT_EQ(record.iterations, 2);

    SDL_Event event{};
    event.type = SDL_EVENT_KEY_DOWN;
    EXPECT_EQ(SDL_AppEvent(appstate, &event), SDL_APP_CONTINUE);
    event.type = SDL_EVENT_QUIT;
    EXPECT_EQ(SDL_AppEvent(appstate, &event), SDL_APP_SUCCESS);
    EXPECT_EQ(record.events, (std::vector<SDL_EventType>{SDL_EVENT_KEY_DOWN, SDL_EVENT_QUIT}));

    EXPECT_FALSE(record.destroyed);
    // SDL_AppQuit calls the app's SDL_AppQuit, then deletes the app.
    SDL_AppQuit(appstate, SDL_APP_SUCCESS);
    EXPECT_EQ(record.quit_results, (std::vector<SDL_AppResult>{SDL_APP_SUCCESS}));
    EXPECT_FALSE(record.destroyed_before_quit);
    EXPECT_TRUE(record.destroyed);
}

#endif
