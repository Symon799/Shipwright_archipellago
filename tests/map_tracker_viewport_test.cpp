#include "check.h"
#include "soh/soh/Enhancements/randomizer/map_tracker_viewport.h"

static void CheckCursor(ImVec2 origin) {
    ImGuiViewport viewport;
    viewport.Pos = origin;
    viewport.Size = { 1920, 1080 };
    ImVec2 cursor(-1, -1);
    bool needsCenter = true;
    MapTracker::CenterCursorIfNeeded(cursor, needsCenter, viewport);
    CHECK(!needsCenter && cursor.x == origin.x + 960 && cursor.y == origin.y + 540);

    // Repeated controller input must accumulate across frames on every monitor.
    for (int frame = 0; frame < 5; ++frame) {
        MapTracker::CenterCursorIfNeeded(cursor, needsCenter, viewport);
        cursor.x += 10;
        cursor.y -= 4;
    }
    std::cout << "Origin " << origin.x << ", " << origin.y << " displacement "
              << cursor.x - origin.x - 960 << ", " << cursor.y - origin.y - 540 << '\n';
    CHECK(cursor.x == origin.x + 1010 && cursor.y == origin.y + 520);
    needsCenter = true;
    MapTracker::CenterCursorIfNeeded(cursor, needsCenter, viewport);
    CHECK(!needsCenter && cursor.x == origin.x + 960 && cursor.y == origin.y + 540);
}

int main() {
    CheckCursor({ 0, 0 });
    CheckCursor({ 0, -1080 });
    CheckCursor({ -1920, 0 });
    CheckCursor({ -1920, -1080 });
    MapTracker::MapInteractionViewport proxy;
    ImGuiViewport source;
    source.ID = 17;
    source.DpiScale = 1.5f;
    source.PlatformUserData = reinterpret_cast<void*>(1);
    source.RendererUserData = reinterpret_cast<void*>(2);
    source.PlatformHandle = reinterpret_cast<void*>(3);
    source.PlatformHandleRaw = reinterpret_cast<void*>(4);
    source.PlatformWindowCreated = true;
    const auto* result = proxy.Update(source, { 100, 200 }, { 640, 480 });
    CHECK(result != &source && result->ID == 17 && result->DpiScale == 1.5f);
    CHECK(result->Pos.x == 100 && result->WorkPos.y == 200 && result->Size.x == 640 && result->WorkSize.y == 480);
    CHECK(!result->PlatformUserData && !result->RendererUserData && !result->PlatformHandle &&
          !result->PlatformHandleRaw && !result->PlatformWindowCreated);
    CHECK(source.PlatformUserData && source.RendererUserData);
    CHECK(proxy.Update(source, { 10, 20 }, { 320, 240 }) == result);
    CHECK(result->Pos.x == 10 && result->Size.x == 320);
    // The real backend owns source's data. Emulate its cleanup; proxy destruction
    // must be independent.
    source.PlatformUserData = source.RendererUserData = nullptr;
    source.PlatformHandle = source.PlatformHandleRaw = nullptr;
    source.PlatformWindowCreated = false;
}
