#pragma once
#include "Comparison.h"
#include "Type.h"
#include "Option.h"
#include "Tuple.h"

namespace Quasi {
    template <class T, class Super> struct IIterator;

    /// Yields the element item type of a collection. Works for iterators too.
    /// @note This just finds the @p Item type in the class @p C .
    template <class C> using CollectionItem = typename C::Item;

    /// Matches for iterator types, without constraining the item type.
    /// If you want iterators which hold a certain type, use @p Iterator<Item> .
    template <class I> concept IteratorAny = Extends<I, IIterator<CollectionItem<I>, I>>;

    /// Matches for iterator types which yields @p Item s.
    /// If you do not care what type it yields, use @p IteratorAny .
    template <class I, class Item> concept Iterator = IteratorAny<I> && ConvTo<CollectionItem<I>, Item>;

    template <class T, usize N> struct Array;

    /// A dummy value which signals the end of an iterator.
    /// @note To support C++ range-based for loops, iterators secretly
    /// return @a this, @p IteratorEnd, if you call their @p .end() function,
    /// and use their own @p CanNext() condition when the @p (iter!=end) idiom is executed.
    inline struct IteratorEndMarker {} IteratorEnd;

#pragma region Iter Declarations
    namespace Iter {
        template <class It>          struct Enumerate;
        template <class It, class F> struct Map;
        template <class It, class F> struct Filter;
        template <class It, class F> struct FilterMap;
        template <class Vw>          struct Split;
    }
#pragma endregion

    /// The base class for collections. Represents a container for multiple items.
    ///
    /// To implement this interface, one should write the following:
    /// @code
    /// struct MyCollection : ICollection<MyItem, MyCollection> { ... };
    /// @endcode
    /// and implement the following methods:
    /// @code
    /// friend ICollection<MyItem, MyCollection>;
    /// Iterator<const MyItem&> auto IterImpl() const { ... }
    /// Iterator<MyItem&> auto IterMutImpl() { ... }
    /// @endcode
    /// which returns a corresponding iterator for that collection.
    ///
    /// @note A collection is quite a loose category for 'anything whose
    /// values can be read out as an iterator'.
    ///
    /// @tparam T The element type the collection holds.
    /// <b>Use const if the container cannot mutate its own items.</b>
    /// @tparam Super The container class which holds @p T s.
    template <class T, class Super>
    struct ICollection {
        using Item = T;
        friend Super;
    protected:
        Super& super() { return *static_cast<Super*>(this); }
        const Super& super() const { return *static_cast<const Super*>(this); }

        Iterator<const RemRef<T>&> auto IterImpl() const = delete;
        Iterator<T&> auto IterMutImpl() = delete;
    public:
        /// Returns an iterator which can read out the items.
        Iterator<const RemRef<T>&> auto Iter() const { return super().IterImpl(); }
        /// Returns an iterator which can read out the items, mutably.
        Iterator<T&> auto IterMut() { return super().IterMutImpl(); }

        // Legacy methods:
        // CIter<Super> begin();
        // IteratorEndMarker end();
        Iterator<const RemRef<T>&> auto begin()  const { return Iter(); }
        Iterator<const RemRef<T>&> auto cbegin() const { return Iter(); }
        Iterator<T&> auto begin() { return IterMut(); }
        IteratorEndMarker end()  const { return IteratorEnd; }
        IteratorEndMarker cend() const { return IteratorEnd; }
    };

    /// Matches for collection types, without constraining the item type.
    /// If you want collections which hold a certain type, use @p Collection<Item> .
    template <class C> concept CollectionAny = Implements<C, ICollection, CollectionItem<C>>;

    /// Matches for collection types which yields @p Item s.
    /// If you do not care what type it yields, use @p CollectionAny .
    template <class C, class Item> concept Collection = CollectionAny<C> && ConvTo<CollectionItem<C>, Item>;

    /// The base class for iterators. Represents an arbitrary collection of items
    /// which are traversable through an iterator.
    ///
    /// To implement this interface, one should write the following:
    /// @code
    /// struct MyIterator : IIterator<MyItem, MyIterator> { ... };
    /// @endcode
    /// and implement the following methods:
    /// @code
    /// friend IIterator<MyItem, MyIterator>;
    /// MyItem CurrentImpl() const { ... }
    /// void AdvanceImpl() { ... }
    /// bool CanNextImpl() const { ... }
    /// @endcode
    /// where the functions @p CurrentImpl(), @p AdvanceImpl() and @p CanNextImpl()
    /// can be thought of as the analogous functions to that in a for-loop:
    /// @code
    /// for (; <condition, CanNext()>; <increment, Advance()>) {
    ///     auto&& current = <current-value, Current()>;
    /// }
    /// @endcode
    ///
    /// @note All iterators automatically implement the @p Collection interface, as
    /// an iterator can be thought of as a 'view' into an abstract collection of elements.
    /// The reverse is @a not true.
    ///
    /// @tparam T The element the iterator yields. Reference types are allowed.
    /// @tparam Super The iterator class which yields @p T s.
    template <class T, class Super>
    struct IIterator : ICollection<T, Super> {
        using Item = T;
        friend Super;
        friend ICollection<T, Super>;
    protected:
        Super& super() { return *static_cast<Super*>(this); }
        const Super& super() const { return *static_cast<const Super*>(this); }

        Super IterImpl() const { return super(); }
        Super IterMutImpl() { return super(); }

        T CurrentImpl() const = delete;
        void AdvanceImpl() = delete;
        bool CanNextImpl() const = delete;
    public:
        /// Returns the iterator which can return mutable values, if possible.
        Super IterMut() requires IsMutRef<T> { return super(); }

        /// Returns the current item the iterator is pointing at.
        /// @note Implemented with @p CurrentImpl(). This is usually retrieved through the dereference @p (*iter) operator.
        ///
        /// This function @a should be made <i>as cheap as possible</i>,
        /// and other iterator functions may call this multiple times. Cache the current value if needed.
        T Current() const { return super().CurrentImpl(); }

        /// Advanced the iterator to the next element.
        /// @note Implemented with @p AdvanceImpl(). This is usually done with the increment @p (++iter) operator.
        void Advance() { return super().AdvanceImpl(); }

        /// Checks if the iterator has reached its end, returning @p false if it has and @p true
        /// if more elements are still to come.
        /// @note Implemented with @p CanNextImpl(). This is usually done by comparing to end @p (iter!=end).
        bool CanNext() const { return super().CanNextImpl(); }

        /// Same as @p Current().
        T operator*() const { return Current(); }
        /// Same as @p Advance().
        Super& operator++() { Advance(); return super(); }
        /// Same as @p !CanNext().
        friend bool operator==(const Super& it, const IteratorEndMarker&) { return !it.CanNext(); }
        /// Same as @p CanNext().
        friend bool operator!=(const Super& it, const IteratorEndMarker&) { return  it.CanNext(); }

        /// Consumes the iterator and counts the number of item it holds.
        /// @note After calling, the iterator ends and becomes useless.
        ///
        /// @warning This function counts by iterating through each item, making it O(n),
        /// which may not be desirable when faster methods of finding the 'count' exist, like in arrays or vectors.
        usize Count() const {
            usize count = 0;
            for (; CanNext(); Advance()) ++count;
            return count;
        }

        /// Counts the number of values that satisfy the predicate @p pred by iterating and checking on each item.
        usize CountOccurs(Predicate<Item> auto&& pred) {
            usize count = 0;
            for (; CanNext(); Advance()) {
                if (pred(Current())) ++count;
            }
            return count;
        }

        /// Counts the number of times the value @p i shows up in the iterator by iterating and checking each item.
        usize CountNumberOf(const Item& i) { return CountOccurs(Cmp::Equals { i }); }

        /// Advances the iterator by @p n, stopping if it reached the end at that point.
        /// Same as calling @p Advance() @p n times.
        /// @return The number of times the iterator could advance by, which may end up being less
        /// than the input if the iterator ended early.
        usize AdvanceBy(usize n) {
            for (usize i = 0; i < n; ++i) {
                if (!CanNext()) return i;
                Advance();
            }
            return n;
        }

        /// Finds the last item in the iterator by consuming the iterator.
        /// @note After calling, the iterator will end and become useless.
        ///
        /// @warning This function finds the last item by iterating through each item, making it O(n),
        /// which may not be desirable when faster methods exist, like in arrays or vectors.
        OptStrong<T> Last() {
            OptStrong<T> last = nullptr;
            while (CanNext()) {
                last = Current();
                Advance();
            }
            return last;
        }

        /// Finds the nth item in the iterator by skipping the first @p n items.
        /// @note After calling, the first @p n items will have been skipped.
        ///
        /// @warning This function finds the last item by iteration, making it O(n),
        /// which may not be desirable when faster methods exist, like in arrays or vectors.
        OptStrong<T> Nth(usize n) {
            if (AdvanceBy(n) < n || !CanNext()) return nullptr;
            return Current();
        }

        /// Performs some operation @p fn on each item in the iterator.
        /// Identical to a standard for-loop.
        void ForEach(Fn<void, const Item&> auto&& fn) {
            for (Item i : super())
                fn(i);
        }

        /// Reduces the iterator into a single value by applying an operation
        /// @p reducer onto the first item repeatedly and accumulating all subsequent items.
        ///
        /// @p Reduce() passes the value being accumulated as the first argument to @p reducer, and
        /// subsequent values into the second argument.
        ///
        /// @b Example: @code
        /// Vec<int> nums = Vecs::New({ 1, 2, 5, 10, -1 });
        /// nums.Iter().Reduce<float>(0.0f, [] (float a, int b) { return a + (float)(b * b); }); // Some(131.0f)
        /// @endcode
        ///
        /// @tparam R The type to reduce into. Usually just the item type itself, and if that
        /// is the case, considering using @p Sum(...) instead. The type @b must be explicitly provided.
        /// @return The accumulated value, @p None if the iterator was empty.
        template <class R> Option<R> Reduce(Fn<R, R, const Item&> auto&& reducer) {
            if (!CanNext()) return nullptr;
            R starting = R(Current()); Advance();
            return Reduce((R&&)starting, (decltype(reducer))reducer);
        }

        /// Reduces the iterator into a single value by applying an operation
        /// @p reducer onto the starting value @p init repeatedly and accumulating all the items.
        ///
        /// @p Reduce() passes the value being accumulated as the first argument to @p reducer, and
        /// subsequent values into the second argument.
        ///
        /// @b Example: @code
        /// Vec<int> nums = Vecs::New({ 1, 2, 5, 10, -1 });
        /// nums.Iter().Reduce<float>(0.0f, [] (float a, int b) { return a + (float)(b * b); }); // Some(131.0f)
        /// @endcode
        ///
        /// @tparam R The type to reduce into. Usually just the item type itself, and if that
        /// is the case, considering using @p Sum(...) instead. The type @b must be explicitly provided.
        template <class R> R Reduce(R init, Fn<R, R, const Item&> auto&& reducer) {
            for (; CanNext(); Advance()) {
                init = reducer(std::move(init), Current());
            }
            return init;
        }

        /// Sums the items in the iterator into a single value by applying an operation
        /// @p reducer onto the first item repeatedly and accumulating all subsequent items.
        /// See @p Reduce(...) for more info.
        ///
        /// @b Example: @code
        /// Vec<int> nums = Vecs::New({ 1, 2, 5, 10, -1 });
        /// nums.Iter().Sum(); // Some(17)
        /// nums.Iter().Sum(Operator::Mul {}); // Some(-100)
        /// @endcode
        ///
        /// @note @p Sum(...) always returns a value with the same type as the elements. Use @p Reduce(...) instead
        /// if you want to accumulate onto a different type.
        /// @return The accumulated value, @p None if the iterator was empty.
        template <Fn<RemCRef<Item>, const Item&, const Item&> R = Operators::Add>
        Option<RemCRef<Item>> Sum(R&& reducer = {}) { return Reduce<RemCRef<Item>>((R&&)reducer); }

        /// Sums the items in the iterator into a single value by applying an operation
        /// @p reducer onto the starting value @p init repeatedly and accumulating all the items.
        /// See @p Reduce(...) for more info.
        ///
        /// @b Example: @code
        /// Vec<int> nums = Vecs::New({ 1, 2, 5, 10, -1 });
        /// nums.Iter().Sum(100); // Some(117)
        /// nums.Iter().Sum(-1, Operator::Mul {}); // Some(100)
        /// @endcode
        ///
        /// @note @p Sum(...) always returns a value with the same type as the elements. Use @p Reduce(...) instead
        /// if you want to accumulate onto a different type.
        template <Fn<RemCRef<Item>, const Item&, const Item&> R = Operators::Add>
        RemCRef<Item> Sum(RemCRef<Item> starting, R&& reducer = {}) { return Reduce<RemCRef<Item>>(std::move(starting), (R&&)reducer); }

        /// Finds the smallest item according to @p cmp in the iterator.
        /// @note If one needs the @a index instead of the value, use @p MinIndex(...) instead.
        /// @param cmp The function which compares if some item is smaller than the current minimum.
        /// Uses the less-than operator (@p Cmp::LessThan) by default.
        /// @param min The initial value to compare against, may be @p None .
        /// @return The smallest value found, @p None if the iterator was empty @a and no default was provided.
        template <Fn<bool, const T&, const T&> F = Cmp::LessThan<void>>
        OptStrong<T> Min(const F& cmp = {}, OptStrong<T> min = nullptr) {
            for (; CanNext(); Advance()) {
                Item curr = Current();
                if (!min || cmp(curr, *min)) min = (Item&&)curr;
            }
            return min;
        }

        /// Finds the smallest item according to @p cmp in the iterator, and returns its index.
        /// @note If one needs the @a value instead of the index, use @p Min(...) instead.
        /// @param cmp The function which compares if some item is smaller than the current minimum.
        /// Uses the less-than operator (@p Cmp::LessThan) by default.
        /// @return The smallest value found, @p None if the iterator was empty.
        template <Fn<bool, const T&, const T&> F = Cmp::LessThan<void>>
        OptionUsize MinIndex(const F& cmp = {}) {
            usize i = 0;
            OptionUsize minIdx = 0;
            OptStrong<T> min = nullptr;
            for (; CanNext(); Advance(), ++i) {
                Item curr = Current();
                if (!min || cmp(curr, *min)) {
                    min = (Item&&)curr;
                    minIdx = i;
                }
            }
            return minIdx;
        }

        /// Returns the maximum item in the iterator.
        /// Identical to @code Min(Cmp::GreaterThan {})@endcode.
        OptStrong<T> Max() { return Min(Cmp::GreaterThan {}); }

        /// Returns the index of the maximum item in the iterator.
        /// Identical to @code MinIndex(Cmp::GreaterThan {})@endcode.
        OptionUsize MaxIndex() { return MinIndex(Cmp::GreaterThan {}); }

        /// Finds the minimum @a maximum items in the iterator at once.
        /// @return Returns the min and max in a tuple, @p None if the iterator is empty.
        Option<Tuple<Strong<T>, Strong<T>>> MinMax() {
            if (!CanNext()) return nullptr;
            Strong<T> min = Current(), max = min;
            for (; CanNext(); Advance()) {
                Item curr = Current();
                if (curr < min) min = (Item&&)curr;
                if (curr > max) max = (Item&&)curr;
            }
            return Tuple<Strong<T>, Strong<T>> { min, max };
        }

        /// Checks if @a all the items in the iterator satisfy some predicate,
        /// short-circuiting if any item found @p false.
        /// @note This is better than @code Reduce(Operators::And {})@endcode.
        bool All(Predicate<Item> auto&& pred = Identity {}) {
            for (; CanNext(); Advance())
                if (!pred(Current())) return false;
            return true;
        }

        /// Checks if @a any the items in the iterator satisfy some predicate,
        /// short-circuiting if any item found @p true.
        /// @note This is better than @code Reduce(Operators::Or {})@endcode.
        bool Any(Predicate<Item> auto&& pred = Identity {}) {
            for (; CanNext(); Advance())
                if (pred(Current())) return true;
            return false;
        }

        /// Finds the first item in the iterator that satisfies some predicate,
        /// returning @p None if none were found.
        /// @note If one needs the @a index instead of the value, use @p FindIndex(...) instead.
        Option<Item> Find(Predicate<Item> auto&& pred) {
            for (; CanNext(); Advance()) {
                const Item x = Current();
                if (pred(x)) return x;
            }
            return nullptr;
        }

        /// Finds the index of the first item in the iterator that satisfies some predicate,
        /// returning @p None if none were found.
        /// @note If one needs the @a value instead of the index, use @p Find(...) instead.
        OptionUsize FindIndex(Predicate<Item> auto&& pred) {
            for (usize i = 0; CanNext(); Advance(), ++i) {
                const Item x = Current();
                if (pred(x)) return i;
            }
            return nullptr;
        }

        /// Takes the items in iterator and collects them into a physical collection @p C.
        ///
        /// @b Example: @code
        /// Math::Range(1, 6).Iter().Collect<Vec<int>>(); // { 1, 2, 3, 4, 5 }
        /// @endcode
        template <Collection<RemQual<T>> C> C Collect() {
            C collection;
            for (; CanNext(); Advance()) {
                collection.Push(Current());
            }
            return collection;
        }

        /// Collects the first @p N elements in the iterator into a statically sized array.
        ///
        /// Similar to @p Collect(), but with a constant-time number of items.
        template <usize N> Array<RemQual<T>, N> CollectFirstN() {
            Array<RemQual<T>, N> firstN;
            for (usize i = 0; i < N && CanNext(); ++i, Advance()) {
                firstN[i] = Current();
            }
            return firstN;
        }

        /// Enumerates the items in the iterator by attaching an index to each element.
        /// The returning iterator yields a tuple with the first being the index and the second being the value.
        ///
        /// @b Example: @code
        /// Vec<Str> names = Vecs::New({ "Alice"_str, "Bob"_str, "Charlie"_str });
        /// for (const auto [i, name] : names.Iter().Enumerate()) {
        ///     Text::PrintLn("{}: {}", i + 1, name);
        /// }
        /// // prints:
        /// // 1: Alice
        /// // 2: Bob
        /// // 3: Charlie
        /// @endcode
        Iter::Enumerate<Super> Enumerate() const;

        /// Maps the iterator into a new one where each item first gets transformed by some function @p fn.
        ///
        /// @b Example: @code
        /// Vec<Str> names = Vecs::New({ "Alice"_str, "Bob"_str, "Charlie"_str });
        /// for (const auto upperName : names.Iter().Map(Qfn$((Str x) x.ToUpper()))) {
        ///     Text::PrintLn("{}", upperName);
        /// }
        /// // prints:
        /// // ALICE
        /// // BOB
        /// // CHARLIE
        /// @endcode
        /// @note If you're planning on filtering immediately @a after the map,
        /// consider using @p FilterMap(...) instead.
        template <FnArgs<T> F> Iter::Map<Super, F> Map(F&& fn) const;

        /// Filters the iterator into a new one where only items which pass some predicate @p pred get yielded.
        ///
        /// @b Example: @code
        /// Vec<int> names = Vecs::New({ 2, -1, -7, -4, 9, 6, 0 });
        /// for (const int x : names.Iter().Map(Qfn$((int x) x % 2 == 0))) {
        ///     Text::PrintLn("{}", x);
        /// }
        /// // prints:
        /// // 2
        /// // -4
        /// // 6
        /// // 0
        /// @endcode
        /// @note If you're planning on mapping immediately @a after the filter,
        /// consider using @p FilterMap(...) instead.
        template <Predicate<T> F> Iter::Filter<Super, F> Filter(F&& pred) const;

        /// Maps the iterator into a new one where each item first gets transformed
        /// by some function @p fn, and if the return value is @p None, it gets filtered out.
        ///
        /// @b Example: @code
        /// Vec<int> names = Vecs::New({ 2, -1, -7, -4, 9, 6, 0 });
        /// // only yields elements that are even, and yields the values squared.
        /// for (const int x : names.Iter().FilterMap(Qfn$((int x) x % 2 == 0 ? Options::Some(x * x) : nullptr))) {
        ///     Text::PrintLn("{}", x);
        /// }
        /// // prints:
        /// // 4
        /// // 16
        /// // 36
        /// // 0
        /// @endcode
        template <FnArgs<T> F> Iter::FilterMap<Super, F> FilterMap(F&& fmap) const;

        // TODO: not needed but would like to have
        // StepBy
        // Chain
        // SkipWhile
        // TakeWhile
        // MapWhile
        // Take
        // Scan
        // FlatMap
        // Flatten
        // MapWindows
        // CollectPartitioned
    };

    /// A dummy value that, when used alongside the modulo operator, %, marks the index to 'should be wrapped'.
    /// See @p WrappingIndex for more info.
    static constexpr enum WrapMarker {} Wrap = {};

    /// Represents an index that expects to wrap around if out of bounds when accessing a container.
    /// @b Example:
    /// @code
    /// Array<u32, 6> array = {{ 2, 5, 6, 0, -1, -3 }};
    /// array[-1],        array[8];        // UB
    /// array[-1 % Wrap], array[8 % Wrap]; // -3, 5
    /// @endcode
    /// @note Under the hood, this is just an integer; it's the type and the APIs that accept that give it its behavior.
    struct WrappingIndex { isize index; usize operator()(usize len) const { return (index % (isize)len + (isize)len) % (isize)len; } };

    /// The operator which converts normal indices to @a wrapping indices. The right hand side @a must be @p Wrap .
    /// See @p WrappingIndex for more info.
    WrappingIndex operator%(Integer auto i, WrapMarker) { return { (isize)i }; }
}
