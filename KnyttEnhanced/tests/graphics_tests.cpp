#include "../src/graphics_hook.h"
#include <climits>
#include <cstdio>

namespace
{
    GraphicsHook::PositionHistory history;

    bool Check(bool value, const char* message)
    {
        if (!value) std::printf("FAIL: %s\n", message);
        return value;
    }

    GraphicsHook::SpritePosition Sprite(uintptr_t sprite, uintptr_t identity, int x, int y)
    {
        return { sprite, identity, 1, x, y, 42 };
    }
}

int main()
{
    using GraphicsHook::PositionHistory;
    bool ok = true;
    const auto wide = GraphicsHook::FitViewport(2560, 1440, 600, 240);
    ok &= Check(wide.x == 0 && wide.y == 208 && wide.width == 2560 && wide.height == 1024,
                "fit the game into a 1440p display without stretching");
    const auto tall = GraphicsHook::FitViewport(600, 1000, 600, 800);
    ok &= Check(tall.x == 0 && tall.y == 100 && tall.width == 600 && tall.height == 800,
                "center a shorter viewport");
    const auto narrow = GraphicsHook::FitViewport(1000, 600, 600, 800);
    ok &= Check(narrow.x == 275 && narrow.y == 0 && narrow.width == 450 && narrow.height == 600,
                "center a narrower viewport");
    const auto invalid = GraphicsHook::FitViewport(0, 1440, 600, 240);
    ok &= Check(invalid.width == 0 && invalid.height == 0, "reject invalid viewport dimensions");
    ok &= Check(GraphicsHook::ScaleMouseCoordinate(1280, 600, 2560) == 300 &&
                GraphicsHook::ScaleMouseCoordinate(1023, 240, 1024) == 239 &&
                GraphicsHook::ScaleMouseCoordinate(-256, 600, 2560) == -60,
                "map displayed mouse coordinates back to the game");
    history.BeginFrame();
    ok &= Check(history.Add(Sprite(2, 20, -8, 12)), "add first sprite");
    ok &= Check(history.Add(Sprite(1, 10, 4, 8)), "add second sprite");
    history.EndFrame();
    ok &= Check(!history.Find(1)->interpolate, "new sprites start at their current position");

    history.BeginFrame();
    ok &= Check(history.Add(Sprite(1, 10, 8, 6)), "add moving sprite");
    ok &= Check(history.Add(Sprite(2, 20, -10, 16)), "add other moving sprite");
    history.EndFrame();
    const auto* moving = history.Find(1);
    ok &= Check(moving && moving->interpolate && moving->previousX == 4 && moving->previousY == 8,
                "match sprites regardless of enumeration order");
    if (moving) {
        ok &= Check(PositionHistory::Interpolate(moving->previousX, moving->current.x, 0.5) == 6,
                    "interpolate horizontal movement");
        ok &= Check(PositionHistory::Interpolate(moving->previousY, moving->current.y, 0.5) == 7,
                    "interpolate vertical movement");
    }
    ok &= Check(PositionHistory::Interpolate(-8, -10, 0.5) == -9, "interpolate negative coordinates");
    ok &= Check(PositionHistory::Interpolate(4, 8, -1.0) == 4 &&
                PositionHistory::Interpolate(4, 8, 2.0) == 8, "clamp interpolation fraction");

    history.BeginFrame();
    ok &= Check(history.Add(Sprite(1, 99, 9, 6)), "add reused sprite");
    ok &= Check(history.Add(Sprite(2, 20, INT_MAX, INT_MIN)), "add teleported sprite");
    history.EndFrame();
    ok &= Check(!history.Find(1)->interpolate, "do not interpolate reused identities");
    ok &= Check(!history.Find(2)->interpolate, "do not interpolate teleports or overflow coordinates");
    history.Reset();
    ok &= Check(history.Size() == 0 && !history.Find(1), "reset clears both frames");

    history.BeginFrame();
    for (size_t i = 0; i < PositionHistory::Capacity; ++i)
        ok &= Check(history.Add(Sprite(i + 1, i + 1, 0, 0)), "accept sprites within capacity");
    ok &= Check(!history.Add(Sprite(PositionHistory::Capacity + 1, 1, 0, 0)), "reject overflow");
    if (ok) std::puts("Graphics position-history tests passed.");
    return ok ? 0 : 1;
}
