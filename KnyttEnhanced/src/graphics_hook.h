#pragma once

#include <cstddef>
#include <cstdint>

namespace GraphicsHook
{
    struct Viewport
    {
        int x;
        int y;
        int width;
        int height;
    };

    Viewport FitViewport(int width, int height, int sourceWidth, int sourceHeight);
    int ScaleMouseCoordinate(int coordinate, int sourceSize, int displayedSize);

    struct SpritePosition
    {
        uintptr_t sprite;
        uintptr_t identity;
        unsigned int layer;
        int x;
        int y;
        unsigned int image;
    };

    struct InterpolatedSprite
    {
        SpritePosition current;
        int previousX;
        int previousY;
        bool interpolate;
    };

    struct Statistics
    {
        unsigned long gameUpdates;
        unsigned long presentations;
        unsigned long interpolatedFrames;
        bool active;
        unsigned long menuStatus;
        unsigned long renderThread;
        unsigned long windowThread;
    };

    class PositionHistory
    {
    public:
        static constexpr size_t Capacity = 4096;

        void Reset();
        void BeginFrame();
        bool Add(const SpritePosition& position);
        void EndFrame();
        size_t Size() const;
        const InterpolatedSprite& At(size_t index) const;
        const InterpolatedSprite* Find(uintptr_t sprite) const;
        static int Interpolate(int previous, int current, double fraction);

    private:
        InterpolatedSprite m_frames[2][Capacity] = {};
        size_t m_sizes[2] = {};
        unsigned int m_current = 0;
    };

    bool Install();
    const wchar_t* TakeFailure();
    void ReadStatistics(Statistics& statistics);
}
