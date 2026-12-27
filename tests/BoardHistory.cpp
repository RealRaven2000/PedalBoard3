// c++ -std=c++14 tests/BoardHistory.cpp -o /tmp/history && /tmp/history
#include "../src/BoardHistory.h"
#include <cassert>
#include <vector>

struct Edit { int id; bool sound; };

int main()
{
    BoardHistory<Edit> history;
    std::vector<int> calls;
    auto apply = [&](Edit& edit, bool redo)
    {
        calls.push_back(redo ? edit.id : -edit.id);
        return true;
    };
    assert(!history.step(false, true, apply));
    for (int i = 1; i <= 6; ++i) history.push({ i, i == 1 || i == 4 });
    for (bool redo : {false, true})
    {
        assert(history.step(redo, true, apply));
        assert(history.step(redo, true, apply));
        assert(!history.available(redo));
    }
    assert((calls == std::vector<int>{-6,-5,-4,-3,-2,-1,1,2,3,4,5,6}));
    calls.clear();
    assert(!history.step(false, true, [&](Edit& e, bool r) { return e.id != 4 && apply(e, r); }));
    assert((calls == std::vector<int>{-6,-5,5,6}));
    assert(!history.available(true));
    assert(history.step(false, false, apply) && calls.back() == -6);
    assert(history.step(false, true, apply) && calls.back() == -4);
    assert(history.step(true, false, apply) && calls.back() == 4);
    assert(history.step(true, true, apply) && calls.back() == 6);
    assert(history.step(false, true, apply));
    history.push({7, true});
    assert(!history.available(true));
    assert(history.step(false, true, apply) && calls.back() == -7);
    history.clear();
    assert(!history.available(true) && !history.available(false));
    for (int i = 0; i < 10000; ++i) history.push({i, false});
    assert(history.step(false, true, apply) && calls.back() == 0);
    assert(history.step(true, true, apply) && calls.back() == 9999);
}
