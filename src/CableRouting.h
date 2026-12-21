#pragma once

#include "../JuceLibraryCode/JuceHeader.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace CableRouting
{
  struct Endpoints
  {
    Point<float> start, end;
  };

  struct Trace
  {
    std::vector<Point<float>> points;
    float length = 0.0f;
  };

  struct Result
  {
    std::vector<Path> paths;
    Trace centre;
    int hidden = 0;
  };

  constexpr float sampleSpacing = 16.0f;
  constexpr float cableRadius = 4.5f;
  constexpr float verticalHalfSpacing = 4.25f;
  constexpr float sideClearance = 14.0f;
  constexpr float wideSideClearance = 26.0f;

  inline Trace sample(const std::vector<Point<float>>& vertices)
  {
    Trace trace;
    if (vertices.empty()) return trace;
    trace.points.push_back(vertices.front());
    float next = sampleSpacing;
    for (size_t i = 1; i < vertices.size(); ++i)
    {
      const auto a = vertices[i - 1], b = vertices[i];
      const auto length = a.getDistanceFrom(b);
      if (length <= 0.0f) continue;
      while (next < trace.length + length)
      {
        trace.points.push_back(a + (b - a) * ((next - trace.length) / length));
        next += sampleSpacing;
      }
      trace.length += length;
    }
    trace.points.push_back(vertices.back());
    return trace;
  }

  inline float cableLead(Endpoints pins)
  {
    return jlimit(26.0f, 115.0f, (pins.end.x - pins.start.x) * 0.48f);
  }

  inline Trace sampleSpline(Endpoints pins)
  {
    const auto a = pins.start, b = pins.end;
    const auto lead = cableLead(pins);
    const Point<float> c1(a.x + lead, a.y), c2(b.x - lead, b.y);
    std::vector<Point<float>> vertices;
    vertices.reserve(25);
    for (auto i = 0; i <= 24; ++i)
    {
      const auto t = i / 24.0f, u = 1.0f - t;
      vertices.push_back(a * (u * u * u) + c1 * (3.0f * u * u * t)
                         + c2 * (3.0f * u * t * t) + b * (t * t * t));
    }
    return sample(vertices);
  }

  inline Path spline(Endpoints pins)
  {
    const auto lead = cableLead(pins);
    Path path;
    path.startNewSubPath(pins.start);
    path.cubicTo(pins.start.x + lead, pins.start.y,
                 pins.end.x - lead, pins.end.y, pins.end.x, pins.end.y);
    return path;
  }

  struct Corner
  {
    Point<float> enter, vertex, exit;
  };

  inline std::vector<Corner> corners(const std::vector<Point<float>>& points)
  {
    std::vector<Corner> result;
    for (size_t i = 1; i + 1 < points.size(); ++i)
    {
      const auto a = points[i - 1], b = points[i], c = points[i + 1];
      const auto before = a.getDistanceFrom(b), after = b.getDistanceFrom(c);
      const auto radius = jmin(25.0f, before * 0.5f, after * 0.5f);
      if (radius > 0.0f)
        result.push_back({ b + (a - b) * (radius / before), b,
                           b + (c - b) * (radius / after) });
    }
    return result;
  }

  inline Path roundedPath(const std::vector<Point<float>>& points)
  {
    Path path;
    path.startNewSubPath(points.front());
    for (const auto& corner : corners(points))
    {
      path.lineTo(corner.enter);
      path.quadraticTo(corner.vertex, corner.exit);
    }
    path.lineTo(points.back());
    return path;
  }

  inline Trace sampleRounded(const std::vector<Point<float>>& points)
  {
    std::vector<Point<float>> vertices { points.front() };
    for (const auto& corner : corners(points))
    {
      vertices.push_back(corner.enter);
      for (auto i = 1; i <= 4; ++i)
      {
        const auto t = i * 0.25f, u = 1.0f - t;
        vertices.push_back(corner.enter * (u * u) + corner.vertex * (2.0f * u * t)
                           + corner.exit * (t * t));
      }
    }
    vertices.push_back(points.back());
    return sample(vertices);
  }

  inline int covered(const Trace& trace, const std::vector<Rectangle<float>>& obstacles)
  {
    int count = 0;
    for (size_t i = 1; i + 1 < trace.points.size(); ++i)
    {
      const auto p = trace.points[i];
      for (const auto& box : obstacles)
      {
        if (box.contains(p))
        {
          ++count;
          break;
        }
        if (!box.expanded(cableRadius).contains(p)) continue;
        // The cable naturally touches its own plugin at the pin.
        if (i == 1 && box.expanded(1.0f).contains(trace.points.front())) continue;
        if (trace.length - i * sampleSpacing <= sampleSpacing
            && box.expanded(1.0f).contains(trace.points.back())) continue;
        ++count;
        break;
      }
    }
    return count;
  }

  enum class Shape { spline, jog, detour };

  struct Candidate
  {
    Shape shape = Shape::spline;
    float right = 0.0f, left = 0.0f, level = 0.0f;
  };

  inline float direction(float value)
  {
    return value > 0.0f ? 1.0f : value < 0.0f ? -1.0f : 0.0f;
  }

  inline std::vector<Point<float>> detourPoints(Endpoints pins, Endpoints centre,
                                                Candidate route)
  {
    const auto a = pins.start, b = pins.end;
    const auto startOffset = a.y - centre.start.y;
    const auto endOffset = b.y - centre.end.y;
    const auto middleOffset = (startOffset + endOffset) * 0.5f;
    // On vertical legs the two cables can touch, just as their original
    // translated splines do on steep sections. The pin spacing still
    // determines the horizontal legs.
    const auto compact = [](float offset)
    {
      return jlimit(-verticalHalfSpacing, verticalHalfSpacing, offset);
    };
    if (route.shape == Shape::jog)
    {
      const auto x = route.right - direction(centre.end.y - centre.start.y) * compact(middleOffset);
      return { a, { x, a.y }, { x, b.y }, b };
    }
    const auto y = route.level + direction(route.left - route.right) * middleOffset;
    const auto right = route.right - direction(route.level - centre.start.y) * compact(startOffset);
    const auto left = route.left - direction(centre.end.y - route.level) * compact(endOffset);
    return { a, { right, a.y }, { right, y }, { left, y }, { left, b.y }, b };
  }

  struct Gap
  {
    float top, bottom;
    float midpoint() const { return (top + bottom) * 0.5f; }
  };

  inline std::vector<Gap> verticalGaps(float x1, float x2,
                                       const std::vector<Rectangle<float>>& obstacles)
  {
    std::vector<Rectangle<float>> boxes;
    for (const auto& box : obstacles)
      if (box.getX() < jmax(x1, x2) && box.getRight() > jmin(x1, x2))
        boxes.push_back(box);
    std::sort(boxes.begin(), boxes.end(), [](const auto& a, const auto& b)
    {
      return a.getY() < b.getY();
    });
    std::vector<Gap> gaps;
    if (boxes.empty()) return gaps;
    auto bottom = boxes.front().getBottom();
    for (const auto& box : boxes)
    {
      if (box.getY() > bottom) gaps.push_back({ bottom, box.getY() });
      bottom = jmax(bottom, box.getBottom());
    }
    return gaps;
  }

  inline void nearestLanes(std::vector<float>& lanes, float origin)
  {
    std::sort(lanes.begin(), lanes.end(), [origin](float a, float b)
    {
      const auto distanceA = std::abs(a - origin), distanceB = std::abs(b - origin);
      return distanceA == distanceB ? a < b : distanceA < distanceB;
    });
    lanes.erase(std::unique(lanes.begin(), lanes.end()), lanes.end());
    // Keep the search bounded even on very large patch fields.
    if (lanes.size() > 8)
    {
      const auto outer = lanes.back();
      lanes.resize(7);
      lanes.push_back(outer);
    }
  }

  inline Result plan(const std::vector<Endpoints>& channels,
                     const std::vector<Rectangle<float>>& obstacles,
                     Rectangle<float> field)
  {
    jassert(!channels.empty());
    Endpoints centre;
    for (const auto& pins : channels)
    {
      centre.start += pins.start;
      centre.end += pins.end;
    }
    const auto count = static_cast<float>(channels.size());
    centre.start = centre.start / count;
    centre.end = centre.end / count;
    const auto a = centre.start, b = centre.end;
    Candidate winner;
    float best = std::numeric_limits<float>::max();
    int mostHidden = 0;

    const auto consider = [&](Candidate option, float length, float alignmentCost = 0.0f)
    {
      const auto bendCost = option.shape == Shape::detour ? 100.0f
                           : option.shape == Shape::jog ? 40.0f : 0.0f;
      const auto baseCost = length + bendCost + alignmentCost;
      if (baseCost >= best) return;
      int total = 0, maximum = 0;
      for (const auto& pins : channels)
      {
        const auto trace = option.shape == Shape::spline ? sampleSpline(pins)
                           : sampleRounded(detourPoints(pins, centre, option));
        const auto hidden = covered(trace, obstacles);
        total += hidden;
        maximum = jmax(maximum, hidden);
      }
      const auto cost = baseCost + total * 60.0f + maximum * 60.0f;
      if (cost < best)
      {
        winner = option;
        best = cost;
        mostHidden = maximum;
      }
    };

    consider({}, sampleSpline(centre).length);
    if (mostHidden > 0)
    {
      std::vector<float> rightLanes { a.x + sideClearance, a.x + wideSideClearance,
                                     jmax(a.x, b.x) + 48.0f };
      std::vector<float> leftLanes { b.x - sideClearance, b.x - wideSideClearance,
                                    jmin(a.x, b.x) - 48.0f };
      std::vector<float> jogLanes { (a.x + b.x) * 0.5f, a.x + sideClearance,
                                    b.x - sideClearance };
      for (const auto& box : obstacles)
      {
        rightLanes.push_back(box.getRight() + sideClearance);
        rightLanes.push_back(box.getRight() + wideSideClearance);
        leftLanes.push_back(box.getX() - sideClearance);
        leftLanes.push_back(box.getX() - wideSideClearance);
        jogLanes.push_back(box.getX() - sideClearance);
        jogLanes.push_back(box.getRight() + sideClearance);
        jogLanes.push_back(box.getX() - wideSideClearance);
        jogLanes.push_back(box.getRight() + wideSideClearance);
      }
      for (const auto x : jogLanes)
        if (x >= a.x + sideClearance && x <= b.x - sideClearance)
          consider({ Shape::jog, x }, std::abs(b.x - a.x) + std::abs(b.y - a.y));

      rightLanes.erase(std::remove_if(rightLanes.begin(), rightLanes.end(), [&](float x)
      {
        return x < a.x + sideClearance || x > field.getRight() - 12.0f;
      }), rightLanes.end());
      leftLanes.erase(std::remove_if(leftLanes.begin(), leftLanes.end(), [&](float x)
      {
        return x > b.x - sideClearance || x < field.getX() + 12.0f;
      }), leftLanes.end());
      nearestLanes(rightLanes, a.x);
      nearestLanes(leftLanes, b.x);
      const auto validLevel = [&](float y)
      {
        return y >= field.getY() + 12.0f && y <= field.getBottom() - 12.0f
          && std::abs(y - a.y) >= 24.0f && std::abs(y - b.y) >= 24.0f;
      };
      for (const auto right : rightLanes)
        for (const auto left : leftLanes)
        {
          if (std::abs(right - left) < 24.0f) continue;
          // Only plugins along this horizontal leg can block its level.
          // Unrelated boxes must not crowd nearby obstacle edges out of
          // the bounded search and force a detour to the field boundary.
          const auto spanLeft = jmin(right, left), spanRight = jmax(right, left);
          std::vector<float> candidates { (a.y + b.y) * 0.5f, field.getY() + 20.0f,
                                          field.getBottom() - 20.0f };
          for (const auto& box : obstacles)
            if (box.getX() < spanRight && box.getRight() > spanLeft)
            {
              candidates.push_back(box.getY() - sideClearance);
              candidates.push_back(box.getBottom() + sideClearance);
              candidates.push_back(box.getY() - 24.0f);
              candidates.push_back(box.getBottom() + 24.0f);
            }
          const auto gaps = verticalGaps(right, left, obstacles);
          for (const auto gap : gaps)
            candidates.push_back(gap.midpoint());
          candidates.erase(std::remove_if(candidates.begin(), candidates.end(), [&](float y)
          {
            return !validLevel(y);
          }), candidates.end());
          nearestLanes(candidates, (a.y + b.y) * 0.5f);
          for (const auto y : candidates)
          {
            const auto length = std::abs(right - a.x) + std::abs(y - a.y)
                                + std::abs(right - left) + std::abs(b.y - y)
                                + std::abs(b.x - left);
            float alignment = 0.0f;
            for (const auto gap : gaps)
              if (y >= gap.top && y <= gap.bottom)
              {
                alignment = std::abs(y - gap.midpoint()) * 0.75f;
                break;
              }
            consider({ Shape::detour, right, left, y }, length, alignment);
          }
        }
    }
    Result result;
    result.hidden = mostHidden;
    result.centre = winner.shape == Shape::spline ? sampleSpline(centre)
                    : sampleRounded(detourPoints(centre, centre, winner));
    for (const auto& pins : channels)
      result.paths.push_back(winner.shape == Shape::spline ? spline(pins)
                             : roundedPath(detourPoints(pins, centre, winner)));
    return result;
  }

  inline bool sustainedOverlap(const Trace& a, const Trace& b,
                               bool sharedStart, bool sharedEnd)
  {
    constexpr float sharedClearance = 112.0f;
    constexpr float minimumOverlap = 96.0f;
    constexpr float separation = 20.0f;
    const auto usable = [&](const Trace& trace, size_t i)
    {
      return (!sharedStart || i * sampleSpacing >= sharedClearance)
          && (!sharedEnd || trace.length - i * sampleSpacing >= sharedClearance);
    };
    int run = 0;
    for (size_t i = 1; i + 1 < a.points.size(); ++i)
    {
      if (!usable(a, i))
      {
        run = 0;
        continue;
      }
      bool close = false;
      for (size_t j = 1; j + 1 < b.points.size(); ++j)
        if (usable(b, j) && a.points[i].getDistanceSquaredFrom(b.points[j]) < separation * separation)
        {
          close = true;
          break;
        }
      run = close ? run + 1 : 0;
      if ((run - 1) * sampleSpacing >= minimumOverlap) return true;
    }
    return false;
  }
}
