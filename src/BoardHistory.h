#pragma once

#include <cstddef>
#include <utility>
#include <vector>

// The cursor points at the first undone edit. A sound group starts with
// a routing change and includes the layout edits up to the next change.
template<class Edit>
class BoardHistory
{
public:
    using Index = std::size_t;
    struct Range { Index first, end; };

    void clear() { edits.clear(); cursor = 0; }

    void push(Edit edit)
    {
        edits.erase(edits.begin() + cursor, edits.end());
        edits.push_back(std::move(edit));
        ++cursor;
    }

    bool available(bool redo) const { return redo ? cursor < edits.size() : cursor > 0; }
    const Edit& operator[](Index i) const { return edits[i]; }

    Range next(bool redo, bool soundSteps) const
    {
        Range range { cursor, cursor };
        if (!available(redo)) return range;
        if (redo)
        {
            ++range.end;
            while (soundSteps && range.end < edits.size() && !edits[range.end].sound)
                ++range.end;
        }
        else
        {
            --range.first;
            while (soundSteps && range.first > 0 && !edits[range.first].sound)
                --range.first;
        }
        return range;
    }

    // Only advance after a successful edit. If e.g. a missing plugin
    // prevents restoration, reverse any preceding moves in this group.
    template<class Apply>
    bool step(bool redo, bool soundSteps, Apply apply)
    {
        if (!available(redo)) return false;
        const auto range = next(redo, soundSteps);
        const auto start = cursor;
        const auto target = redo ? range.end : range.first;
        auto moveOne = [&](bool forward)
        {
            const auto index = forward ? cursor : cursor - 1;
            if (!apply(edits[index], forward)) return false;
            cursor = forward ? index + 1 : index;
            return true;
        };
        while (cursor != target)
            if (!moveOne(redo))
            {
                while (cursor != start && moveOne(!redo)) {}
                return false;
            }
        return true;
    }

private:
    std::vector<Edit> edits;
    Index cursor = 0;
};
