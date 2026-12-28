// Build with cl /EHsc /std:c++17 tests/EditorPlacement.cpp
#include "../src/EditorPlacement.h"
#include <cassert>
#include <climits>

int main()
{
  using EditorPlacement::hasReachableCaption;
  const auto onPrimary = [](int x, int y)
  {
    return hasReachableCaption(x, y, 600, 32, 0, 0, 1920, 1040);
  };

  assert(onPrimary(0, 32));
  assert(!onPrimary(10, 10)); // Caption crosses the seam.
  assert(!onPrimary(200, -600));
  assert(hasReachableCaption(200, -600, 600, 32, 0, -1080, 1920, 0));
  assert(hasReachableCaption(-900, 70, 600, 32, -1280, 0, 0, 1024));
  assert(onPrimary(-200, 80)); // Only part of the window is visible.
  assert(!onPrimary(-580, 80)); // Only the window buttons remain.
  assert(!onPrimary(1900, 80));
  assert(!onPrimary(100, 1060)); // Taskbar.
  assert(!onPrimary(INT_MAX, 80));
  assert(!onPrimary(100, INT_MIN));

  // Gap beside a horizontally offset upper monitor.
  assert(!hasReachableCaption(100, -500, 300, 32, 640, -1080, 1920, 0));
}
