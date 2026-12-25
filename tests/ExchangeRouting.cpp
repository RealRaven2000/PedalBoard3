// Run with c++ -std=c++14 tests/ExchangeRouting.cpp -o /tmp/exchange && /tmp/exchange
#include "../src/ExchangeRouting.h"
#include <cassert>
#include <vector>

struct Pin
{
  int nodeID, channelIndex;
  bool operator==(Pin p) const { return nodeID == p.nodeID && channelIndex == p.channelIndex; }
};

struct Cable
{
  Pin source, destination;
  bool operator==(Cable c) const { return source == c.source && destination == c.destination; }
};

using Route = std::vector<Cable>;
struct Edit { Route removed, added; };

int main()
{
  using namespace ExchangeRouting;
  const Ports mono { {0, -1}, {0, -1} }, stereo { {0, 1}, {0, 1} };
  for (auto a : {mono, stereo})
    for (auto b : {mono, stereo})
      for (int x = 0; x <= (a.output.right >= 0); ++x)
        for (int y = 0; y <= (b.input.right >= 0); ++y)
        {
          Route before { {{0, 1}, {1, x}}, {{1, x}, {2, y}}, {{2, y}, {3, 0}} };
          Route after  { {{0, 1}, {2, y}}, {{2, y}, {1, x}}, {{1, x}, {3, 0}} };
          Edit forward, reverse;
          assert(plan(1, a, 2, b, before, forward));
          assert(forward.removed == before && forward.added == after);
          assert(plan(2, b, 1, a, after, reverse));
          assert(reverse.removed == after && reverse.added == before);
        }

  // Branch and merge move, while sidechain and MIDI stay untouched.
  Route edges { {{1,0},{2,0}}, {{1,1},{2,1}}, {{2,1},{4,0}}, {{5,0},{1,1}},
                {{6,0},{1,2}}, {{2,4096},{7,4096}} };
  Edit edit;
  assert(plan(1, stereo, 2, stereo, edges, edit));
  assert(edit.added == Route({ {{2,0},{1,0}}, {{2,1},{1,1}}, {{1,1},{4,0}}, {{5,0},{2,1}} }));
  assert(edit.removed == Route(edges.begin(), edges.begin() + 4));

  Edit rejected;
  assert(!plan(1, stereo, 2, mono, Route{ {{1,1},{2,0}}, {{0,0},{1,0}} }, rejected));
  assert(!plan(1, mono, 2, stereo, Route{ {{1,0},{2,0}}, {{2,1},{3,0}} }, rejected));
  assert(!plan(1, stereo, 2, stereo, Route{ {{1,0},{2,0}}, {{1,0},{2,1}} }, rejected));
  assert(!plan(1, stereo, 2, mono, Route{ {{1,0},{2,1}} }, rejected));
  assert(!plan(1, Ports{}, 2, mono, Route{ {{1,0},{2,0}} }, rejected));
}
