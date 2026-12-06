#pragma once
#include "Utils/Iterator.h"

namespace Quasi::Iter {
    template <class It, class F>
    struct FilterMap : IIterator<decltype(*F{} (CollectionItem<It> {})), FilterMap<It, F>> {
        using Item = decltype(*F{} (CollectionItem<It> {}));
        friend IIterator<Item, FilterMap>;
    private:
        It iter;
        F filterMap;
    protected:
        Item CurrentImpl() const { return *filterMap(iter.Current()); }
        void AdvanceImpl() { while (!filterMap(iter.Current()) && iter.CanNext()) iter.Advance(); }
        bool CanNextImpl() const { return iter.CanNext(); }
    public:
        explicit FilterMap(It it, F filterMap) : iter(std::move(it)), filterMap(std::move(filterMap)) {}
    };
}

namespace Quasi {
    template <class T, class Super>
    template <FnArgs<T> F> Iter::FilterMap<Super, F> IIterator<T, Super>::FilterMap(F&& fmap) const {
        return Iter::FilterMap<Super, F> { super(), std::forward<F>(fmap) };
    }
}