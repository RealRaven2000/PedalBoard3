#pragma once

namespace ExchangeRouting
{
  struct Bus
  {
    int left = -1, right = -1;

    int side(int channel) const
    {
      if (channel < 0) return -1;
      return channel == left ? 0 : channel == right ? 1 : -1;
    }

    int channel(int sideIndex) const { return sideIndex == 0 ? left : right; }
  };

  struct Ports
  {
    Bus input, output;
    bool valid() const { return input.left >= 0 && output.left >= 0; }
  };

  // Match each occupied main input with the corresponding output, even
  // when the two sides of a stereo processor have different neighbours.
  template <typename Id, typename Route, typename Edit, typename Connected>
  bool unpatch(Id id, Ports ports, const Route& cables, Edit& edit, Connected connected)
  {
    if (!ports.valid()) return false;
    using Edge = typename Route::value_type;
    for (int side = 0; side < 2; ++side)
    {
      const Edge* incoming = nullptr;
      const Edge* outgoing = nullptr;
      for (const auto& cable : cables)
      {
        if (cable.destination.nodeID == id && ports.input.side(cable.destination.channelIndex) == side)
        {
          if (incoming != nullptr) return false;
          incoming = &cable;
        }
        if (cable.source.nodeID == id && ports.output.side(cable.source.channelIndex) == side)
        {
          if (outgoing != nullptr) return false;
          outgoing = &cable;
        }
      }
      if (!incoming && !outgoing) continue;
      if (!incoming || !outgoing) return false;
      edit.removed.push_back(*incoming);
      edit.removed.push_back(*outgoing);
      const Edge direct { incoming->source, outgoing->destination };
      if (!connected(direct)) edit.added.push_back(direct);
    }
    return !edit.removed.empty();
  }

  // Build a proposed edit only. The graph still checks duplicates and cycles.
  template <typename Id, typename Route, typename Edit>
  bool plan(Id a, Ports first, Id b, Ports second, const Route& connections, Edit& edit)
  {
    if (!first.valid() || !second.valid() || a == b) return false;

    // Keep each mono branch on its own side of a split or merge.
    const bool stereo = first.input.right >= 0;
    if ((first.output.right >= 0) != stereo || (second.input.right >= 0) != stereo
        || (second.output.right >= 0) != stereo)
      return false;

    int sources = 0, destinations = 0;
    for (const auto& edge : connections)
    {
      if (edge.source.nodeID != a || edge.destination.nodeID != b) continue;
      const int src = first.output.side(edge.source.channelIndex);
      const int dst = second.input.side(edge.destination.channelIndex);
      if (src < 0 || dst < 0) continue;
      if ((sources & (1 << src)) || (destinations & (1 << dst))) return false;
      sources |= 1 << src;
      destinations |= 1 << dst;
    }
    if (!sources) return false;

    // For a single cable, follow the active channel on each processor.
    // A mono bus always uses its sole channel, even opposite a right pin.
    const bool mono = sources != 3;
    const int firstSide = sources == 2 ? 1 : 0;
    const int secondSide = destinations == 2 ? 1 : 0;
    const auto active = [](Bus bus, int side) { return bus.right < 0 ? 0 : side; };
    const int newInput = active(first.input, firstSide);
    const int newOutput = active(second.output, secondSide);

    // Map the active pin to the active pin and the opposite pin to its
    // counterpart. A missing counterpart must never become a downmix.
    const auto remap = [](int side, int oldActive, int newActive)
    {
      return side == oldActive ? newActive : 1 - newActive;
    };
    const auto portsFor = [&](Id id) { return id == a ? first : id == b ? second : Ports{}; };

    for (const auto& edge : connections)
    {
      auto replacement = edge;
      const auto from = edge.source.nodeID;
      const auto to = edge.destination.nodeID;
      const int src = portsFor(from).output.side(edge.source.channelIndex);
      const int dst = portsFor(to).input.side(edge.destination.channelIndex);
      if (src >= 0 && dst >= 0)
      {
        if (from != a || to != b) return false;
        replacement.source = { b, second.output.channel(mono ? newOutput : src) };
        replacement.destination = { a, first.input.channel(mono ? newInput : dst) };
      }
      else
      {
        // Move only endpoints changing processors. Keep branches already
        // on the new last processor and merges already on the new first.
        if (from == b && src >= 0)
          replacement.source = { a, first.output.channel(remap(src, newOutput, firstSide)) };
        if (to == a && dst >= 0)
          replacement.destination = { b, second.input.channel(remap(dst, newInput, secondSide)) };
      }
      if (replacement.source.channelIndex < 0 || replacement.destination.channelIndex < 0)
        return false;
      if (!(replacement == edge))
      {
        edit.removed.push_back(edge);
        edit.added.push_back(replacement);
      }
    }
    return true;
  }
}
