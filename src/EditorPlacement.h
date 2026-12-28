#pragma once

#include <algorithm>

namespace EditorPlacement
{
  // Coordinates are logical desktop pixels. A monitor can start above or
  // to the left of the primary display, and gaps can exist between displays.
  inline bool hasReachableCaption(int x, int y, int width, int frameTop,
                                  int left, int top, int right, int bottom)
  {
    // Reserve room for the system menu and native window buttons. Use wide
    // arithmetic because the saved position can come from an imported board.
    const auto captionLeft = static_cast<long long>(x) + std::min(32, width / 8);
    const auto captionRight = static_cast<long long>(x) + width - std::min(144, width / 2);
    const auto visibleWidth = std::min<long long>(right, captionRight)
                            - std::max<long long>(left, captionLeft);
    return width > 0 && visibleWidth >= std::min(64LL, captionRight - captionLeft)
        && static_cast<long long>(y) - frameTop >= top && y <= bottom;
  }
}
