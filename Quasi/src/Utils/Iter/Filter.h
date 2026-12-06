#pragma once
#include "Utils/Iterator.h"

namespace Quasi::Iter {
    template <class It, class F>
    struct Filter : IIterator<CollectionItem<It>, Filter<It, F>> {
        using Item = CollectionItem<It>;
        friend IIterator<Item, Filter>;
    private:
        It iter;
        F filter;
    protected:
        Item CurrentImpl() const { return iter.Current(); }
        void AdvanceImpl() { while (!filter(iter.Current()) && iter.CanNext()) iter.Advance(); }
        bool CanNextImpl() const { return iter.CanNext(); }
    public:
        explicit Filter(It it, F filter) : iter(std::move(it)), filter(std::move(filter)) {}
    };
}

namespace Quasi {
    template <class T, class Super>
    template <Predicate<T> F> Iter::Filter<Super, F> IIterator<T, Super>::Filter(F&& pred) const {
        return Iter::Filter<Super, F> { super(), std::forward<F>(pred) };
    }
}