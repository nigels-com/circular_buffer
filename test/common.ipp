// Common tests for the circular buffer and its adaptor.

// Copyright (c) 2003-2008 Jan Gaspar
// Copyright (c) 2013 Antony Polukhin

// Copyright 2014,2018 Glen Joseph Fernandes
// (glenjofe@gmail.com)

// Use, modification, and distribution is subject to the Boost Software
// License, Version 1.0. (See accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)

#include <algorithm>
#include <deque>
#include <string>
#include <type_traits>
#include <utility>

template <class Alloc>
void generic_test(CB_CONTAINER<MyInteger, Alloc>& cb) {

    vector<int> v;
    v.push_back(11);
    v.push_back(12);
    v.push_back(13);
    v.push_back(14);
    v.push_back(15);
    v.push_back(16);
    v.push_back(17);

    if (cb.capacity() == 0) {

        cb.insert(cb.begin(), 1);
        cb.insert(cb.begin(), v.begin(), v.end());
        cb.rinsert(cb.end(), 2);
        cb.rinsert(cb.end(), v.begin(), v.end());
        cb.push_back(3);
        cb.push_front(4);
        cb.linearize();

        BOOST_TEST(cb.empty());
        BOOST_TEST(cb.full());

    } else {

        cb.insert(cb.end(), 1);
        BOOST_TEST(!cb.empty());
        BOOST_TEST(cb[cb.size() - 1] == 1);

        size_t size = cb.size();
        cb.rerase(cb.end() - 1, cb.end());
        BOOST_TEST(size == cb.size() + 1);

        cb.insert(cb.end(), v.begin(), v.end());
        BOOST_TEST(!cb.empty());
        BOOST_TEST(cb[cb.size() - 1] == 17);

        size = cb.size();
        cb.erase(cb.end() - 1, cb.end());
        BOOST_TEST(size == cb.size() + 1);

        size = cb.size();
        cb.rinsert(cb.begin(), 2);
        BOOST_TEST(size + 1 == cb.size());
        BOOST_TEST(cb[0] == 2);

        size = cb.size();
        cb.erase(cb.begin());
        BOOST_TEST(size == cb.size() + 1);

        cb.rinsert(cb.begin(), v.begin(), v.end());
        BOOST_TEST(!cb.empty());
        BOOST_TEST(cb[0] == 11);

        size = cb.size();
        cb.pop_front();
        BOOST_TEST(size == cb.size() + 1);

        cb.push_back(3);
        BOOST_TEST(!cb.empty());
        BOOST_TEST(cb[cb.size() - 1] == 3);

        size = cb.size();
        cb.pop_back();
        BOOST_TEST(size == cb.size() + 1);

        cb.push_front(4);
        BOOST_TEST(!cb.empty());
        BOOST_TEST(cb[0] == 4);

        cb.linearize();
        BOOST_TEST(!cb.empty());
        BOOST_TEST(cb[0] == 4);

        size = cb.size();
        cb.rerase(cb.begin());
        BOOST_TEST(size == cb.size() + 1);
    }
}

void basic_test() {

    vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    v.push_back(4);
    v.push_back(5);
    v.push_back(6);
    v.push_back(7);
    CB_CONTAINER<MyInteger> cb1(3, v.begin(), v.end());
    CB_CONTAINER<MyInteger> cb2(10, v.begin(), v.end());
    CB_CONTAINER<MyInteger> cb3(7, v.begin(), v.end());

    BOOST_TEST(cb1.full());
    BOOST_TEST(cb1.capacity() == 3);
    BOOST_TEST(cb1.size() == 3);
    BOOST_TEST(cb1[0] == 5);
    BOOST_TEST(cb1[2] == 7);
    BOOST_TEST(!cb2.full());
    BOOST_TEST(cb2[2] == 3);
    BOOST_TEST(cb3.full());
    BOOST_TEST(cb3[0] == 1);
    BOOST_TEST(cb3[6] == 7);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
}

void constructor_and_element_access_test() {

    CB_CONTAINER<int> cb(5, 3);
    cb[1] = 10;

    BOOST_TEST(cb.full());
    BOOST_TEST(cb[1] == 10);
    BOOST_TEST(cb[4] == 3);
}

void size_test() {

    CB_CONTAINER<MyInteger> cb1(3);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.push_back(4);
    CB_CONTAINER<MyInteger> cb2(5);

    BOOST_TEST(cb1.size() == 3);
    BOOST_TEST(cb2.size() == 0);
    BOOST_TEST(cb1.max_size() == cb2.max_size());

    generic_test(cb1);
    generic_test(cb2);
}

template<class T>
class my_allocator {
public:
   using value_type = T;


   using size_type = std::size_t;
   using difference_type = std::ptrdiff_t;

private:
   template<class U>
   struct const_pointer_;

   template<class U>
   struct pointer_ {
       pointer_() : hidden_ptr_(nullptr) {}
       pointer_(void* p) : hidden_ptr_(static_cast<U*>(p)) {}
       difference_type operator-(const const_pointer_<U>& rhs) const { return hidden_ptr_ - rhs.hidden_ptr_; }
       difference_type operator-(pointer_ rhs) const { return hidden_ptr_ - rhs.hidden_ptr_; }
       pointer_ operator-(size_type rhs) const { return hidden_ptr_ - rhs; }
       bool operator == (pointer_ rhs) const { return hidden_ptr_ == rhs.hidden_ptr_; }
       bool operator != (pointer_ rhs) const { return hidden_ptr_ != rhs.hidden_ptr_; }
       bool operator < (pointer_ rhs) const { return hidden_ptr_ < rhs.hidden_ptr_; }
       bool operator >= (pointer_ rhs) const { return hidden_ptr_ >= rhs.hidden_ptr_; }
       pointer_& operator++() { ++hidden_ptr_; return *this; }
       pointer_& operator--() { --hidden_ptr_; return *this; }
       pointer_& operator+=(size_type s) { hidden_ptr_ += s; return *this; }
       pointer_ operator+(size_type s) const { return hidden_ptr_ + s; }
       pointer_ operator++(int) { pointer_ p = *this; ++hidden_ptr_; return p; }
       pointer_ operator--(int) { pointer_ p = *this; --hidden_ptr_; return p; }
       U& operator*() const { return *hidden_ptr_; }
       U* operator->() const { return hidden_ptr_; }

       U* hidden_ptr_;
   };

   template<class U>
   struct const_pointer_ {
       const_pointer_() : hidden_ptr_(nullptr) {}
       const_pointer_(pointer_<U> p) : hidden_ptr_(p.hidden_ptr_) {}
       const_pointer_(const void* p) : hidden_ptr_(static_cast<const U*>(p)) {}
       difference_type operator-(pointer_<U> rhs) const { return hidden_ptr_ - rhs.hidden_ptr_; }
       difference_type operator-(const_pointer_ rhs) const { return hidden_ptr_ - rhs.hidden_ptr_; }
       const_pointer_ operator-(size_type rhs) const { return hidden_ptr_ - rhs; }
       bool operator == (const_pointer_ rhs) const { return hidden_ptr_ == rhs.hidden_ptr_; }
       bool operator != (const_pointer_ rhs) const { return hidden_ptr_ != rhs.hidden_ptr_; }
       bool operator < (const_pointer_ rhs) const { return hidden_ptr_ < rhs.hidden_ptr_; }
       bool operator >= (const_pointer_ rhs) const { return hidden_ptr_ >= rhs.hidden_ptr_; }
       const_pointer_& operator++() { ++hidden_ptr_; return *this; }
       const_pointer_& operator--() { --hidden_ptr_; return *this; }
       const_pointer_& operator+=(size_type s) { hidden_ptr_ += s; return hidden_ptr_; }
       const_pointer_ operator+(size_type s) const { return hidden_ptr_ + s; }
       const_pointer_ operator++(int) { const_pointer_ p = *this; ++hidden_ptr_; return p; }
       const_pointer_ operator--(int) { const_pointer_ p = *this; --hidden_ptr_; return p; }
       const U& operator*() const { return *hidden_ptr_; }

       const U* hidden_ptr_;
   };

public:
   using pointer = pointer_<T>;
   using const_pointer = const_pointer_<T>;

   template<class T2>
   struct rebind
   {
      using other = my_allocator<T2>;
   };

   pointer allocate(size_type count) {
      return pointer(::operator new(count * sizeof(value_type)));
   }

   void deallocate(const pointer& ptr, size_type)
   {  ::operator delete(ptr.hidden_ptr_);  }

   template<class P>
   void construct(value_type* ptr, P&& p)
   {  ::new((void*)ptr) value_type(std::forward<P>(p));  }

   void destroy(value_type* ptr)
   {  ptr->~value_type();  }

   size_type max_size() const {
      return ~static_cast<size_type>(0) / sizeof(size_type);
   }
};

void allocator_test() {

    CB_CONTAINER<MyInteger> cb1(10, 0);
    const CB_CONTAINER<MyInteger> cb2(10, 0);
    CB_CONTAINER<MyInteger>::allocator_type& alloc_ref = cb1.get_allocator();
    (void)alloc_ref;
    CB_CONTAINER<MyInteger>::allocator_type alloc = cb2.get_allocator();
    (void)alloc;

    generic_test(cb1);

    
    CB_CONTAINER<MyInteger, my_allocator<MyInteger> > cb_a(10, 0);
    generic_test(cb_a);
}

template<class T>
class cxx11_allocator {
public:
    using value_type = T;

    cxx11_allocator() {
    }

    template<class U>
    cxx11_allocator(const cxx11_allocator<U> &) {
    }

    T* allocate(std::size_t n) {
        return static_cast<T*>(::operator new(n * sizeof(T)));
    }

    void deallocate(T * p, std::size_t n) {
        ::operator delete( p );
    }
};

void cxx11_allocator_test() {
    CB_CONTAINER<MyInteger, cxx11_allocator<MyInteger> > cb(10, 0);
    generic_test(cb);
}

void begin_and_end_test() {

    vector<int> v;
    v.push_back(11);
    v.push_back(12);
    v.push_back(13);

    CB_CONTAINER<MyInteger> cb1(10, v.begin(), v.end());
    const CB_CONTAINER<MyInteger> cb2(10, v.begin(), v.end());

    CB_CONTAINER<MyInteger> cb3(10);
    cb3.push_back(1);
    cb3.push_back(2);
    cb3.insert(cb3.begin(), 3);
    int i = 0;
    CB_CONTAINER<MyInteger>::const_iterator it = cb3.begin();
    for (; it != cb3.end(); it++) {
        i += *it;
    }
    CB_CONTAINER<MyInteger> cb4(20);
    const CB_CONTAINER<MyInteger> cb5(20);

    BOOST_TEST(*cb1.begin() == 11);
    BOOST_TEST(*cb2.begin() == 11);
    BOOST_TEST(i == 6);
    BOOST_TEST(cb4.begin() == cb4.end());
    BOOST_TEST(cb5.begin() == cb5.end());

    generic_test(cb1);
    generic_test(cb3);
    generic_test(cb4);
}

void rbegin_and_rend_test() {

    vector<int> v;
    v.push_back(11);
    v.push_back(12);
    v.push_back(13);

    CB_CONTAINER<MyInteger> cb1(10, v.begin(), v.end());
    const CB_CONTAINER<MyInteger> cb2(10, v.begin(), v.end());

    CB_CONTAINER<MyInteger> cb3(3);
    cb3.push_back(1);
    cb3.push_back(2);
    cb3.insert(cb3.begin(), 3);
    cb3.push_back(1);
    int i = 0;
    CB_CONTAINER<MyInteger>::reverse_iterator it = cb3.rbegin();
    for (; it != cb3.rend(); it++) {
        i += *it;
    }
    CB_CONTAINER<MyInteger> cb4(20);
    const CB_CONTAINER<MyInteger> cb5(20);

    BOOST_TEST(*cb1.rbegin() == 13);
    BOOST_TEST(*cb2.rbegin() == 13);
    BOOST_TEST(i == 4);
    BOOST_TEST(cb4.rbegin() == cb4.rend());
    BOOST_TEST(cb5.rbegin() == cb5.rend());

    generic_test(cb1);
    generic_test(cb3);
    generic_test(cb4);
}

void element_access_and_insert_test() {

    CB_CONTAINER<MyInteger> cb(3);
    cb.push_back(1);
    cb.push_back(2);
    cb.insert(cb.begin(), 3);
    cb.push_back(4);
    const CB_CONTAINER<MyInteger> ccb = cb;

    BOOST_TEST(cb[0] == 1);
    BOOST_TEST(cb[1] == 2);
    BOOST_TEST(cb[2] == 4);
    BOOST_TEST(ccb[2] == 4);

    generic_test(cb);
}

void at_test() {

#if !defined(BOOST_NO_EXCEPTIONS)

    CB_CONTAINER<MyInteger> cb(3);
    cb.push_back(1);

    try {
        BOOST_TEST(cb.at(0) == 1);
    }
    catch (out_of_range&) {
        BOOST_ERROR("An unexpected exception has been thrown!");
    }

    BOOST_TEST_THROWS(cb.at(2), out_of_range);

    generic_test(cb);

#endif // #if !defined(BOOST_NO_EXCEPTIONS)
}

void front_and_back_test() {

    CB_CONTAINER<MyInteger> cb(1);
    cb.push_back(2);
    cb.push_back(3);

    BOOST_TEST(cb.front() == cb.back());
    BOOST_TEST(cb.back() == 3);

    generic_test(cb);
}

void linearize_test() {

    vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    v.push_back(4);
    v.push_back(5);
    v.push_back(6);
    v.push_back(7);
    v.push_back(8);
    v.push_back(9);
    v.push_back(10);
    v.push_back(11);
    v.push_back(12);
    CB_CONTAINER<MyInteger> cb1(10, v.begin(), v.begin() + 10);
    cb1.push_back(11);
    cb1.push_back(12);
    cb1.push_back(13);
    CB_CONTAINER<MyInteger> cb2(10, v.begin(), v.begin() + 10);
    cb2.push_back(11);
    cb2.push_back(12);
    cb2.push_back(13);
    cb2.push_back(14);
    cb2.push_back(15);
    cb2.push_back(16);
    cb2.push_back(17);
    CB_CONTAINER<MyInteger> cb3(10, v.begin(), v.begin() + 10);
    cb3.push_back(11);
    cb3.push_back(12);
    cb3.push_back(13);
    cb3.pop_front();
    cb3.pop_front();
    CB_CONTAINER<MyInteger> cb4(5);
    CB_CONTAINER<MyInteger> cb5(12, v.begin(), v.end());
    cb5.push_back(13);
    cb5.push_back(14);
    cb5.push_back(15);
    cb5.pop_front();
    cb5.pop_front();
    cb5.pop_front();
    cb5.pop_front();
    cb5.pop_front();
    cb5.pop_front();
    CB_CONTAINER<MyInteger> cb6(6);
    cb6.push_back(-2);
    cb6.push_back(-1);
    cb6.push_back(0);
    cb6.push_back(1);
    cb6.push_back(2);
    cb6.push_back(3);
    cb6.push_back(4);
    cb6.push_back(5);
    cb6.push_back(6);
    cb6.pop_back();
    CB_CONTAINER<MyInteger> cb7(6);
    cb7.push_back(0);
    cb7.push_back(1);
    cb7.push_back(2);
    cb7.push_back(3);
    cb7.push_back(4);

    BOOST_TEST(!cb1.is_linearized());
    BOOST_TEST(*cb1.linearize() == 4);
    BOOST_TEST(cb1.is_linearized());
    BOOST_TEST(cb1.linearize() == cb1.array_one().first);
    BOOST_TEST(&cb1[0] < &cb1[1]
        && &cb1[1] < &cb1[2]
        && &cb1[2] < &cb1[3]
        && &cb1[3] < &cb1[4]
        && &cb1[4] < &cb1[5]
        && &cb1[5] < &cb1[6]
        && &cb1[6] < &cb1[7]
        && &cb1[7] < &cb1[8]
        && &cb1[8] < &cb1[9]);
    BOOST_TEST(*(cb1.linearize() + 1) == 5);
    BOOST_TEST(*(cb1.linearize() + 2) == 6);
    BOOST_TEST(*(cb1.linearize() + 3) == 7);
    BOOST_TEST(*(cb1.linearize() + 4) == 8);
    BOOST_TEST(*(cb1.linearize() + 5) == 9);
    BOOST_TEST(*(cb1.linearize() + 6) == 10);
    BOOST_TEST(*(cb1.linearize() + 7) == 11);
    BOOST_TEST(*(cb1.linearize() + 8) == 12);
    BOOST_TEST(*(cb1.linearize() + 9) == 13);
    BOOST_TEST(!cb2.is_linearized());
    BOOST_TEST(*cb2.linearize() == 8);
    BOOST_TEST(cb2.is_linearized());
    BOOST_TEST(&cb2[0] < &cb2[1]
        && &cb2[1] < &cb2[2]
        && &cb2[2] < &cb2[3]
        && &cb2[3] < &cb2[4]
        && &cb2[4] < &cb2[5]
        && &cb2[5] < &cb2[6]
        && &cb2[6] < &cb2[7]
        && &cb2[7] < &cb2[8]
        && &cb2[8] < &cb2[9]);
    BOOST_TEST(*(cb2.linearize() + 1) == 9);
    BOOST_TEST(*(cb2.linearize() + 2) == 10);
    BOOST_TEST(*(cb2.linearize() + 3) == 11);
    BOOST_TEST(*(cb2.linearize() + 4) == 12);
    BOOST_TEST(*(cb2.linearize() + 5) == 13);
    BOOST_TEST(*(cb2.linearize() + 6) == 14);
    BOOST_TEST(*(cb2.linearize() + 7) == 15);
    BOOST_TEST(*(cb2.linearize() + 8) == 16);
    BOOST_TEST(*(cb2.linearize() + 9) == 17);
    BOOST_TEST(cb2.is_linearized());
    BOOST_TEST(*cb3.linearize() == 6);
    BOOST_TEST(cb3.is_linearized());
    BOOST_TEST(&cb3[0] < &cb3[1]
        && &cb3[1] < &cb3[2]
        && &cb3[2] < &cb3[3]
        && &cb3[3] < &cb3[4]
        && &cb3[4] < &cb3[5]
        && &cb3[5] < &cb3[6]
        && &cb3[6] < &cb3[7]);
    BOOST_TEST(*(cb3.linearize() + 1) == 7);
    BOOST_TEST(*(cb3.linearize() + 2) == 8);
    BOOST_TEST(*(cb3.linearize() + 3) == 9);
    BOOST_TEST(*(cb3.linearize() + 4) == 10);
    BOOST_TEST(*(cb3.linearize() + 5) == 11);
    BOOST_TEST(*(cb3.linearize() + 6) == 12);
    BOOST_TEST(*(cb3.linearize() + 7) == 13);
    BOOST_TEST(cb4.linearize() == nullptr);
    BOOST_TEST(cb4.is_linearized());
    BOOST_TEST(*cb5.linearize() == 10);
    BOOST_TEST(cb5.is_linearized());
    BOOST_TEST(&cb5[0] < &cb5[1]
        && &cb5[1] < &cb5[2]
        && &cb5[2] < &cb5[3]
        && &cb5[3] < &cb5[4]
        && &cb5[4] < &cb5[5]);
    BOOST_TEST(*(cb5.linearize() + 1) == 11);
    BOOST_TEST(*(cb5.linearize() + 2) == 12);
    BOOST_TEST(*(cb5.linearize() + 3) == 13);
    BOOST_TEST(*(cb5.linearize() + 4) == 14);
    BOOST_TEST(*(cb5.linearize() + 5) == 15);
    BOOST_TEST(*cb6.linearize() == 1);
    BOOST_TEST(cb6.is_linearized());
    BOOST_TEST(&cb6[0] < &cb6[1]
        && &cb6[1] < &cb6[2]
        && &cb6[2] < &cb6[3]
        && &cb6[3] < &cb6[4]);
    BOOST_TEST(*(cb6.linearize() + 1) == 2);
    BOOST_TEST(*(cb6.linearize() + 2) == 3);
    BOOST_TEST(*(cb6.linearize() + 3) == 4);
    BOOST_TEST(*(cb6.linearize() + 4) == 5);
    BOOST_TEST(cb7.is_linearized());

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
    generic_test(cb5);
    generic_test(cb6);
    generic_test(cb7);
}

void array_range_test() {

    CB_CONTAINER<MyInteger> cb(7);
    CB_CONTAINER<MyInteger>::array_range a1 = cb.array_one();
    CB_CONTAINER<MyInteger>::array_range a2 = cb.array_two();
    CB_CONTAINER<MyInteger>::const_array_range ca1 = cb.array_one();
    CB_CONTAINER<MyInteger>::const_array_range ca2 = cb.array_two();

    BOOST_TEST(a1.second == 0);
    BOOST_TEST(a2.second == 0);
    BOOST_TEST(ca1.second == 0);
    BOOST_TEST(ca2.second == 0);

    cb.push_back(1);
    cb.push_back(2);
    cb.push_back(3);
    a1 = cb.array_one();
    a2 = cb.array_two();
    ca1 = cb.array_one();
    ca2 = cb.array_two();

    BOOST_TEST(a1.first[0] == 1);
    BOOST_TEST(a1.first[2] == 3);
    BOOST_TEST(ca1.first[0] == 1);
    BOOST_TEST(ca1.first[2] == 3);
    BOOST_TEST(a1.second == 3);
    BOOST_TEST(a2.second == 0);
    BOOST_TEST(ca1.second == 3);
    BOOST_TEST(ca2.second == 0);

    cb.push_back(4);
    cb.push_back(5);
    cb.push_back(6);
    cb.push_back(7);
    cb.push_back(8);
    cb.push_back(9);
    cb.push_back(10);
    a1 = cb.array_one();
    a2 = cb.array_two();
    ca1 = cb.array_one();
    ca2 = cb.array_two();

    BOOST_TEST(a1.first[0] == 4);
    BOOST_TEST(a1.first[3] == 7);
    BOOST_TEST(a2.first[0] == 8);
    BOOST_TEST(a2.first[2] == 10);
    BOOST_TEST(ca1.first[0] == 4);
    BOOST_TEST(ca1.first[3] == 7);
    BOOST_TEST(ca2.first[0] == 8);
    BOOST_TEST(ca2.first[2] == 10);
    BOOST_TEST(a1.second == 4);
    BOOST_TEST(a2.second == 3);
    BOOST_TEST(ca1.second == 4);
    BOOST_TEST(ca2.second == 3);

    cb.pop_front();
    cb.pop_back();
    a1 = cb.array_one();
    a2 = cb.array_two();
    ca1 = cb.array_one();
    ca2 = cb.array_two();

    BOOST_TEST(a1.first[0] == 5);
    BOOST_TEST(a1.first[2] == 7);
    BOOST_TEST(a2.first[0] == 8);
    BOOST_TEST(a2.first[1] == 9);
    BOOST_TEST(ca1.first[0] == 5);
    BOOST_TEST(ca1.first[2] == 7);
    BOOST_TEST(ca2.first[0] == 8);
    BOOST_TEST(ca2.first[1] == 9);
    BOOST_TEST(a1.second == 3);
    BOOST_TEST(a2.second == 2);
    BOOST_TEST(ca1.second == 3);
    BOOST_TEST(ca2.second == 2);

    cb.pop_back();
    cb.pop_back();
    cb.pop_back();
    a1 = cb.array_one();
    a2 = cb.array_two();
    ca1 = cb.array_one();
    ca2 = cb.array_two();

    BOOST_TEST(a1.first[0] == 5);
    BOOST_TEST(a1.first[1] == 6);
    BOOST_TEST(ca1.first[0] == 5);
    BOOST_TEST(ca1.first[1] == 6);
    BOOST_TEST(a1.second == 2);
    BOOST_TEST(a2.second == 0);
    BOOST_TEST(ca1.second == 2);
    BOOST_TEST(ca2.second == 0);

    CB_CONTAINER<MyInteger> cb0(0);
    a1 = cb0.array_one();
    a2 = cb0.array_two();

    BOOST_TEST(a1.second == 0);
    BOOST_TEST(a2.second == 0);

    const CB_CONTAINER<MyInteger> ccb(10, 1);
    ca1 = ccb.array_one();
    ca2 = ccb.array_two();

    BOOST_TEST(ca1.second == 10);
    BOOST_TEST(*(ca1.first) == 1);
    BOOST_TEST(ca2.second == 0);

    generic_test(cb);
    generic_test(cb0);
}

void capacity_and_reserve_test() {

    CB_CONTAINER<MyInteger> cb1(0);
    CB_CONTAINER<MyInteger> cb2(10);

    BOOST_TEST(cb1.capacity() == 0);
    BOOST_TEST(cb1.size() == 0);
    BOOST_TEST(cb1.reserve() == 0);
    BOOST_TEST(cb1.full());
    BOOST_TEST(cb1.empty());
    BOOST_TEST(cb1.reserve() == cb1.capacity() - cb1.size());
    BOOST_TEST(cb2.capacity() == 10);
    BOOST_TEST(cb2.size() == 0);
    BOOST_TEST(cb2.reserve() == 10);
    BOOST_TEST(cb2.reserve() == cb2.capacity() - cb2.size());

    cb1.push_back(1);
    cb2.push_back(2);
    cb2.push_back(2);
    cb2.push_back(2);

    BOOST_TEST(cb1.capacity() == 0);
    BOOST_TEST(cb1.size() == 0);
    BOOST_TEST(cb1.reserve() == 0);
    BOOST_TEST(cb1.full());
    BOOST_TEST(cb1.empty());
    BOOST_TEST(cb1.reserve() == cb1.capacity() - cb1.size());
    BOOST_TEST(cb2.capacity() == 10);
    BOOST_TEST(cb2.size() == 3);
    BOOST_TEST(cb2.reserve() == 7);
    BOOST_TEST(cb2.reserve() == cb2.capacity() - cb2.size());

    generic_test(cb1);
    generic_test(cb2);
}

void full_and_empty_test() {

    CB_CONTAINER<MyInteger> cb1(10);
    CB_CONTAINER<MyInteger> cb2(3);
    CB_CONTAINER<MyInteger> cb3(2);
    CB_CONTAINER<MyInteger> cb4(2);
    cb2.push_back(1);
    cb2.push_back(3);
    cb2.push_back(1);
    cb2.push_back(1);
    cb2.push_back(1);
    cb3.push_back(3);
    cb3.push_back(1);
    cb4.push_back(1);

    BOOST_TEST(cb1.empty());
    BOOST_TEST(cb2.full());
    BOOST_TEST(cb3.full());
    BOOST_TEST(!cb4.empty());
    BOOST_TEST(!cb4.full());

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
}

void set_capacity_test() {

    CB_CONTAINER<MyInteger> cb1(10);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.push_back(1);
    cb1.set_capacity(5);
    CB_CONTAINER<MyInteger> cb2(3);
    cb2.push_back(2);
    cb2.push_back(3);
    cb2.push_back(1);
    cb2.set_capacity(10);
    CB_CONTAINER<MyInteger> cb3(5);
    cb3.push_back(2);
    cb3.push_back(3);
    cb3.push_back(1);
    cb3.set_capacity(2);

    BOOST_TEST(cb1.size() == 3);
    BOOST_TEST(cb1[0] == 2);
    BOOST_TEST(cb1[2] == 1);
    BOOST_TEST(cb1.capacity() == 5);
    BOOST_TEST(cb2.size() == 3);
    BOOST_TEST(cb2[0] == 2);
    BOOST_TEST(cb2[2] == 1);
    BOOST_TEST(cb2.capacity() == 10);
    BOOST_TEST(cb3.size() == 2);
    BOOST_TEST(cb3[0] == 2);
    BOOST_TEST(cb3[1] == 3);
    BOOST_TEST(cb3.capacity() == 2);

    cb3.set_capacity(2);

    BOOST_TEST(cb3.size() == 2);
    BOOST_TEST(cb3[0] == 2);
    BOOST_TEST(cb3[1] == 3);
    BOOST_TEST(cb3.capacity() == 2);

    cb3.set_capacity(0);

    BOOST_TEST(cb3.size() == 0);
    BOOST_TEST(cb3.capacity() == 0);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
}

void rset_capacity_test() {

    CB_CONTAINER<MyInteger> cb1(10);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.push_back(1);
    cb1.rset_capacity(5);
    CB_CONTAINER<MyInteger> cb2(3);
    cb2.push_back(2);
    cb2.push_back(3);
    cb2.push_back(1);
    cb2.rset_capacity(10);
    CB_CONTAINER<MyInteger> cb3(5);
    cb3.push_back(2);
    cb3.push_back(3);
    cb3.push_back(1);
    cb3.rset_capacity(2);

    BOOST_TEST(cb1.size() == 3);
    BOOST_TEST(cb1[0] == 2);
    BOOST_TEST(cb1[2] == 1);
    BOOST_TEST(cb1.capacity() == 5);
    BOOST_TEST(cb2.size() == 3);
    BOOST_TEST(cb2[0] == 2);
    BOOST_TEST(cb2[2] == 1);
    BOOST_TEST(cb2.capacity() == 10);
    BOOST_TEST(cb3.size() == 2);
    BOOST_TEST(cb3[0] == 3);
    BOOST_TEST(cb3[1] == 1);
    BOOST_TEST(cb3.capacity() == 2);

    cb3.rset_capacity(2);

    BOOST_TEST(cb3.size() == 2);
    BOOST_TEST(cb3[0] == 3);
    BOOST_TEST(cb3[1] == 1);
    BOOST_TEST(cb3.capacity() == 2);

    cb3.rset_capacity(0);

    BOOST_TEST(cb3.size() == 0);
    BOOST_TEST(cb3.capacity() == 0);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
}

void resize_test() {

    CB_CONTAINER<MyInteger> cb1(10);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.push_back(4);
    cb1.resize(20, 5);
    CB_CONTAINER<MyInteger> cb2(10);
    cb2.push_back(1);
    cb2.push_back(2);
    cb2.push_back(3);
    cb2.push_back(4);
    cb2.resize(2);
    CB_CONTAINER<MyInteger> cb3(10, 1);
    cb3.resize(0);
    CB_CONTAINER<MyInteger> cb4(10, 1);
    cb4.resize(10);

    BOOST_TEST(cb1.size() == 20);
    BOOST_TEST(cb1.capacity() == 20);
    BOOST_TEST(cb1[0] == 1);
    BOOST_TEST(cb1[3] == 4);
    BOOST_TEST(cb1[4] == 5);
    BOOST_TEST(cb1[19] == 5);
    BOOST_TEST(cb2.size() == 2);
    BOOST_TEST(cb2.capacity() == 10);
    BOOST_TEST(cb2[0] == 1);
    BOOST_TEST(cb2[1] == 2);
    BOOST_TEST(cb3.size() == 0);
    BOOST_TEST(cb3.capacity() == 10);
    BOOST_TEST(cb4.size() == 10);
    BOOST_TEST(cb4.capacity() == 10);
    BOOST_TEST(cb4[0] == 1);
    BOOST_TEST(cb4[9] == 1);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
}

void rresize_test() {

    CB_CONTAINER<MyInteger> cb1(10);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.push_back(4);
    cb1.rresize(20, 5);
    CB_CONTAINER<MyInteger> cb2(10);
    cb2.push_back(1);
    cb2.push_back(2);
    cb2.push_back(3);
    cb2.push_back(4);
    cb2.rresize(2);
    CB_CONTAINER<MyInteger> cb3(10, 1);
    cb3.rresize(0);
    CB_CONTAINER<MyInteger> cb4(10, 1);
    cb4.rresize(10);

    BOOST_TEST(cb1.size() == 20);
    BOOST_TEST(cb1.capacity() == 20);
    BOOST_TEST(cb1[0] == 5);
    BOOST_TEST(cb1[15] == 5);
    BOOST_TEST(cb1[16] == 1);
    BOOST_TEST(cb1[19] == 4);
    BOOST_TEST(cb2.size() == 2);
    BOOST_TEST(cb2.capacity() == 10);
    BOOST_TEST(cb2[0] == 3);
    BOOST_TEST(cb2[1] == 4);
    BOOST_TEST(cb3.size() == 0);
    BOOST_TEST(cb3.capacity() == 10);
    BOOST_TEST(cb4.size() == 10);
    BOOST_TEST(cb4.capacity() == 10);
    BOOST_TEST(cb4[0] == 1);
    BOOST_TEST(cb4[9] == 1);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
}

void constructor_test() {

    CB_CONTAINER<MyInteger> cb0;
    BOOST_TEST(cb0.capacity() == 0);
    BOOST_TEST(cb0.size() == 0);

    cb0.push_back(1);
    cb0.push_back(2);
    cb0.push_back(3);

    BOOST_TEST(cb0.size() == 0);
    BOOST_TEST(cb0.capacity() == 0);

    CB_CONTAINER<MyInteger> cb1(3);
    CB_CONTAINER<MyInteger> cb2(3, 2);
    vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    v.push_back(4);
    v.push_back(5);
    CB_CONTAINER<MyInteger> cb3(v.begin(), v.end());
    CB_CONTAINER<MyInteger> cb4(3, v.begin(), v.end());
    CB_CONTAINER<MyInteger> cb5(10, v.begin(), v.end());
    CB_CONTAINER<MyInteger> cb6(10, 3, MyInteger(2));

    BOOST_TEST(cb1.size() == 0);
    BOOST_TEST(cb1.capacity() == 3);
    BOOST_TEST(cb2[0] == 2);
    BOOST_TEST(cb2.full());
    BOOST_TEST(cb2[0] == 2);
    BOOST_TEST(cb2[1] == 2);
    BOOST_TEST(cb2[2] == 2);
    BOOST_TEST(cb3.size() == 5);
    BOOST_TEST(cb3.capacity() == 5);
    BOOST_TEST(cb3.full());
    BOOST_TEST(cb3[0] == 1);
    BOOST_TEST(cb3[4] == 5);
    BOOST_TEST(cb4.size() == 3);
    BOOST_TEST(cb4.capacity() == 3);
    BOOST_TEST(cb4.full());
    BOOST_TEST(cb4[0] == 3);
    BOOST_TEST(cb4[2] == 5);
    BOOST_TEST(cb5.size() == 5);
    BOOST_TEST(cb5.capacity() == 10);
    BOOST_TEST(!cb5.full());
    BOOST_TEST(cb5[0] == 1);
    BOOST_TEST(cb5[4] == 5);
    BOOST_TEST(cb6.size() == 3);
    BOOST_TEST(cb6.capacity() == 10);
    BOOST_TEST(!cb6.full());
    BOOST_TEST(cb6[0] == 2);
    BOOST_TEST(cb6[2] == 2);

    cb5.push_back(6);
    cb6.push_back(6);

    BOOST_TEST(cb5[5] == 6);
    BOOST_TEST(cb5[0] == 1);
    BOOST_TEST(cb5.size() == 6);
    BOOST_TEST(cb6[3] == 6);
    BOOST_TEST(cb6.size() == 4);
    BOOST_TEST(cb6[0] == 2);


    CB_CONTAINER<int> cb7(MyInputIterator(v.begin()), MyInputIterator(v.end()));
    CB_CONTAINER<int> cb8(3, MyInputIterator(v.begin()), MyInputIterator(v.end()));

    BOOST_TEST(cb7.capacity() == 5);
    BOOST_TEST(cb8.capacity() == 3);


    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
    generic_test(cb5);
    generic_test(cb6);
}

void assign_test() {

    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.push_back(4);
    cb1.push_back(5);
    cb1.assign(3, 8);
    BOOST_TEST(cb1.size() == 3);
    BOOST_TEST(cb1.capacity() == 3);
    BOOST_TEST(cb1[0] == 8);
    BOOST_TEST(cb1[2] == 8);

    cb1.assign(6, 7);
    BOOST_TEST(cb1.size() == 6);
    BOOST_TEST(cb1.capacity() == 6);
    BOOST_TEST(cb1[0] == 7);
    BOOST_TEST(cb1[5] == 7);

    CB_CONTAINER<float> cb2(4);
    cb2.assign(3, 1.25f);
    BOOST_TEST(cb2[0] == 1.25f);

    CB_CONTAINER<MyInteger> cb3(5);
    cb3.push_back(1);
    cb3.push_back(2);
    cb3.push_back(3);
    cb3.assign((size_t)10, 1); // The size_t cast is not needed. It is present here just because of testing purposes.
    BOOST_TEST(cb3[0] == 1);
    BOOST_TEST(cb3[9] == 1);
    BOOST_TEST(cb3.size() == 10);
    BOOST_TEST(cb3.capacity() == 10);


    vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    v.push_back(4);
    v.push_back(5);

    CB_CONTAINER<int> cb4(3);
    cb4.assign(MyInputIterator(v.begin()), MyInputIterator(v.end()));
    CB_CONTAINER<int> cb5(3);
    cb5.assign(4, MyInputIterator(v.begin()), MyInputIterator(v.end()));

    BOOST_TEST(cb4.capacity() == 5);
    BOOST_TEST(cb5.capacity() == 4);


    generic_test(cb1);
    generic_test(cb3);
}

void copy_constructor_and_assign_test() {

    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.push_back(4);
    cb1.push_back(5);
    CB_CONTAINER<MyInteger> cb2 = cb1;

    BOOST_TEST(cb1 == cb2);
    BOOST_TEST(cb2.capacity() == 4);
    BOOST_TEST(cb2[0] == 2);
    BOOST_TEST(cb2[3] == 5);

    CB_CONTAINER<MyInteger> cb3(20);
    cb1.pop_back();
    CB_CONTAINER<MyInteger> cb4(3);
    cb3 = cb2;
    cb3 = cb3;
    cb4 = cb1;
    CB_CONTAINER<MyInteger> cb5 = cb1;

    BOOST_TEST(cb3 == cb2);
    BOOST_TEST(cb4 == cb1);
    BOOST_TEST(cb2.full());
    BOOST_TEST(cb2[0] == 2);
    BOOST_TEST(cb3.full());
    BOOST_TEST(cb3.capacity() == 4);
    BOOST_TEST(cb4.capacity() == 4);
    BOOST_TEST(!cb4.full());
    BOOST_TEST(*(cb4.end() - 1) == 4);
    BOOST_TEST(cb1 == cb5);
    BOOST_TEST(cb5.capacity() == 4);
    BOOST_TEST(cb2[0] == 2);
    BOOST_TEST(cb2[2] == 4);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
    generic_test(cb5);
}

void swap_test() {

    CB_CONTAINER<MyInteger> cb1(2);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    CB_CONTAINER<MyInteger> cb2(5);
    cb2.push_back(8);
    cb2.swap(cb1);
    cb2.swap(cb2);

    BOOST_TEST(cb2.capacity() == 2);
    BOOST_TEST(cb2[0] == 2);
    BOOST_TEST(cb2.full());
    BOOST_TEST(cb1.capacity() == 5);
    BOOST_TEST(cb1[0] == 8);
    BOOST_TEST(cb1.size() == 1);

    generic_test(cb1);
    generic_test(cb2);
}

void push_back_test() {

    CB_CONTAINER<MyDefaultConstructible> cb1(5);
    cb1.push_back();
    cb1.push_back(MyDefaultConstructible(2));
    BOOST_TEST(cb1[0].m_n == 1);
    BOOST_TEST(cb1[1].m_n == 2);

    CB_CONTAINER<MyInteger> cb2(5);
    cb2.push_back();
    BOOST_TEST(cb2.back() == CB_CONTAINER<MyInteger>::value_type());

    cb2.push_back(1);
    BOOST_TEST(cb2.back() == 1);

    generic_test(cb2);
}

void pop_back_test() {

    CB_CONTAINER<MyInteger> cb(4);
    cb.push_back(1);
    cb.push_back(2);
    cb.push_back(3);
    cb.push_back(4);
    cb.push_back(5);
    cb.pop_back();

    BOOST_TEST(cb.size() == 3);
    BOOST_TEST(!cb.full());
    BOOST_TEST(cb[0] == 2);

    generic_test(cb);
}

void emplace_test() {
    CB_CONTAINER<MyInteger> cb(4);
    cb.emplace_back(4);
    cb.emplace_back(5);
    cb.emplace_back(6);
    cb.emplace_back(7);

    BOOST_TEST(cb.size() == 4);
    BOOST_TEST(cb.front() == 4);
    BOOST_TEST(cb.back() == 7);

    cb.emplace_front(3);
    cb.emplace_front(2);

    BOOST_TEST(cb.front() == 2);
    BOOST_TEST(cb.back() == 5);

    cb.emplace_front(1);
    cb.emplace_front(0);

    BOOST_TEST(cb.size() == 4);
    BOOST_TEST(*cb.begin() == 0);
    BOOST_TEST(cb.front() == 0);
    BOOST_TEST(cb.back() == 3);

    // Multiple constructor arguments, in an empty, partly filled and full buffer.
    CB_CONTAINER<std::pair<int, int> > cb2(2);
    cb2.emplace_back(1, 2);
    cb2.emplace_front(3, 4);
    cb2.emplace_back(5, 6);
    BOOST_TEST(cb2.size() == 2);
    BOOST_TEST(cb2.front() == std::make_pair(1, 2));
    BOOST_TEST(cb2.back() == std::make_pair(5, 6));
    cb2.emplace_front(7, 8);
    BOOST_TEST(cb2.front() == std::make_pair(7, 8));
    BOOST_TEST(cb2.back() == std::make_pair(1, 2));

    // Zero capacity: nothing is inserted.
    CB_CONTAINER<MyInteger> cb3(0);
    cb3.emplace_back(1);
    cb3.emplace_front(2);
    BOOST_TEST(cb3.empty());

    generic_test(cb);
}

#if !defined(BOOST_NO_EXCEPTIONS)
void emplace_exception_test() {
    // A throwing constructor must leave a full buffer unchanged.
    CB_CONTAINER<MyInteger> cb(3);
    cb.push_back(1);
    cb.push_back(2);
    cb.push_back(3);

    MyInteger::set_exception_trigger(1);
    BOOST_TEST_THROWS(cb.emplace_back(4), std::exception);
    BOOST_TEST(cb.size() == 3);
    BOOST_TEST(cb[0] == 1 && cb[1] == 2 && cb[2] == 3);

    MyInteger::set_exception_trigger(1);
    BOOST_TEST_THROWS(cb.emplace_front(0), std::exception);
    BOOST_TEST(cb.size() == 3);
    BOOST_TEST(cb[0] == 1 && cb[1] == 2 && cb[2] == 3);

    // ...and a buffer that is not full.
    cb.pop_back();
    MyInteger::set_exception_trigger(1);
    BOOST_TEST_THROWS(cb.emplace_back(4), std::exception);
    BOOST_TEST(cb.size() == 2);
    MyInteger::set_exception_trigger(1);
    BOOST_TEST_THROWS(cb.emplace_front(0), std::exception);
    BOOST_TEST(cb.size() == 2);
    BOOST_TEST(cb[0] == 1 && cb[1] == 2);
    MyInteger::set_exception_trigger(0);
}
#endif // #if !defined(BOOST_NO_EXCEPTIONS)

void insert_test() {

    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    CB_CONTAINER<MyInteger>::iterator it1 = cb1.begin() + 1;
    it1 = cb1.insert(it1, 10);
    CB_CONTAINER<MyInteger> cb2(4);
    cb2.push_back(1);
    cb2.insert(cb2.begin());
    cb2.insert(cb2.begin(), -1);
    CB_CONTAINER<MyInteger>::iterator it2 = cb2.begin() + 1;
    it2 = cb2.insert(it2, 5);
    CB_CONTAINER<MyInteger> cb3(2);
    cb3.insert(cb3.end(), 10);
    cb3.insert(cb3.end(), 20);
    cb3.insert(cb3.begin(), 30);
    cb3.insert(cb3.end(), 40);

    BOOST_TEST(cb1[1] == 10);
    BOOST_TEST(*it1 == 10);
    BOOST_TEST(cb1.full());
    BOOST_TEST(cb2[1] == 5);
    BOOST_TEST(*it2 == 5);
    BOOST_TEST(cb2.full());
    BOOST_TEST(cb3[0] == 20);
    BOOST_TEST(cb3[1] == 40);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
}

void insert_n_test() {

    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.insert(cb1.begin() + 1, 2, 10);
    CB_CONTAINER<MyInteger> cb2(2, 3);
    cb2.insert(cb2.begin(), 10, 5);
    CB_CONTAINER<MyInteger> cb3(4);
    cb3.insert(cb3.end(), 1, 6);
    CB_CONTAINER<MyInteger> cb4(6);
    cb4.push_back(1);
    cb4.push_back(2);
    cb4.push_back(3);
    cb4.push_back(4);
    cb4.insert(cb4.begin() + 2, 5, 6);
    cb4.insert(cb4.begin() + 2, 0, 7);
    CB_CONTAINER<MyInteger> cb5(3);
    cb5.push_back(1);
    cb5.push_back(2);
    cb5.pop_front();
    cb5.insert(cb5.begin(), 2, 3);

    BOOST_TEST(cb1.full());
    BOOST_TEST(cb1[0] == 10);
    BOOST_TEST(cb1[1] == 10);
    BOOST_TEST(cb1[2] == 2);
    BOOST_TEST(cb1[3] == 3);
    BOOST_TEST(cb2[0] == 3);
    BOOST_TEST(cb2[1] == 3);
    BOOST_TEST(cb3[0] == 6);
    BOOST_TEST(cb3.size() == 1);
    BOOST_TEST(cb4.size() == 6);
    BOOST_TEST(cb4[0] == 6);
    BOOST_TEST(cb4[1] == 6);
    BOOST_TEST(cb4[2] == 6);
    BOOST_TEST(cb4[3] == 6);
    BOOST_TEST(cb4[4] == 3);
    BOOST_TEST(cb4[5] == 4);
    BOOST_TEST(cb5.size() == 3);
    BOOST_TEST(cb5[0] == 3);
    BOOST_TEST(cb5[1] == 3);
    BOOST_TEST(cb5[2] == 2);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
    generic_test(cb5);
}

void insert_range_test() {

    vector<int> v;
    v.push_back(11);
    v.push_back(12);
    v.push_back(13);
    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.insert(cb1.begin() + 1, v.begin(), v.end());
    CB_CONTAINER<MyInteger> cb2(2, 2);
    cb2.insert(cb2.end(), v.begin(), v.end());
    CB_CONTAINER<MyInteger> cb3(5);
    cb3.insert(cb3.end(), v.end(), v.end());
    CB_CONTAINER<MyInteger> cb4(5);
    cb4.insert(cb4.end(), v.begin(), v.begin() + 1);
    MyInteger array[] = { 5, 6, 7, 8, 9 };
    CB_CONTAINER<MyInteger> cb5(6);
    cb5.push_back(1);
    cb5.push_back(2);
    cb5.push_back(3);
    cb5.push_back(4);
    cb5.insert(cb5.begin() + 2, array, array + 5);
    cb5.insert(cb5.begin(), array, array + 5);

    BOOST_TEST(cb1.full());
    BOOST_TEST(cb1[0] == 12);
    BOOST_TEST(cb1[1] == 13);
    BOOST_TEST(cb1[2] == 2);
    BOOST_TEST(cb1[3] == 3);
    BOOST_TEST(cb2[0] == 12);
    BOOST_TEST(cb2[1] == 13);
    BOOST_TEST(cb3.empty());
    BOOST_TEST(cb4[0] == 11);
    BOOST_TEST(cb4.size() == 1);
    BOOST_TEST(cb5.size() == 6);
    BOOST_TEST(cb5[0] == 6);
    BOOST_TEST(cb5[1] == 7);
    BOOST_TEST(cb5[2] == 8);
    BOOST_TEST(cb5[3] == 9);
    BOOST_TEST(cb5[4] == 3);
    BOOST_TEST(cb5[5] == 4);


    v.clear();
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    v.push_back(4);
    v.push_back(5);

    CB_CONTAINER<int> cb6(4);
    cb6.push_back(0);
    cb6.push_back(-1);
    cb6.push_back(-2);
    cb6.insert(cb6.begin() + 1, MyInputIterator(v.begin()), MyInputIterator(v.end()));
    v.clear();
    v.push_back(11);
    v.push_back(12);
    v.push_back(13);
    CB_CONTAINER<int> cb7(4);
    cb7.push_back(1);
    cb7.push_back(2);
    cb7.push_back(3);
    cb7.insert(cb7.begin() + 1, MyInputIterator(v.begin()), MyInputIterator(v.end()));
    CB_CONTAINER<int> cb8(2, 2);
    cb8.insert(cb8.end(), MyInputIterator(v.begin()), MyInputIterator(v.end()));
    CB_CONTAINER<int> cb9(5);
    cb9.insert(cb9.end(), MyInputIterator(v.end()), MyInputIterator(v.end()));
    CB_CONTAINER<int> cb10(5);
    cb10.insert(cb10.end(), MyInputIterator(v.begin()), MyInputIterator(v.begin() + 1));
    v.clear();
    v.push_back(5);
    v.push_back(6);
    v.push_back(7);
    v.push_back(8);
    v.push_back(9);
    CB_CONTAINER<int> cb11(6);
    cb11.push_back(1);
    cb11.push_back(2);
    cb11.push_back(3);
    cb11.push_back(4);
    cb11.insert(cb11.begin() + 2, MyInputIterator(v.begin()), MyInputIterator(v.begin() + 5));
    cb11.insert(cb11.begin(), MyInputIterator(v.begin()), MyInputIterator(v.begin() + 5));

    BOOST_TEST(cb6.capacity() == 4);
    BOOST_TEST(cb6[0] == 4);
    BOOST_TEST(cb6[3] == -2);
    BOOST_TEST(cb7.full());
    BOOST_TEST(cb7[0] == 12);
    BOOST_TEST(cb7[1] == 13);
    BOOST_TEST(cb7[2] == 2);
    BOOST_TEST(cb7[3] == 3);
    BOOST_TEST(cb8[0] == 12);
    BOOST_TEST(cb8[1] == 13);
    BOOST_TEST(cb9.empty());
    BOOST_TEST(cb10[0] == 11);
    BOOST_TEST(cb10.size() == 1);
    BOOST_TEST(cb11.size() == 6);
    BOOST_TEST(cb11[0] == 6);
    BOOST_TEST(cb11[1] == 7);
    BOOST_TEST(cb11[2] == 8);
    BOOST_TEST(cb11[3] == 9);
    BOOST_TEST(cb11[4] == 3);
    BOOST_TEST(cb11[5] == 4);


    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
    generic_test(cb5);
}

void push_front_test() {

    CB_CONTAINER<MyDefaultConstructible> cb1(5);
    cb1.push_front();
    cb1.push_front(MyDefaultConstructible(2));
    BOOST_TEST(cb1[0].m_n == 2);
    BOOST_TEST(cb1[1].m_n == 1);

    CB_CONTAINER<MyInteger> cb2(5);
    cb2.push_front();
    BOOST_TEST(cb2.front() == CB_CONTAINER<MyInteger>::value_type());

    cb2.push_front(1);
    BOOST_TEST(cb2.front() == 1);

    CB_CONTAINER<MyInteger> cb3(0);
    cb3.push_front(10);
    BOOST_TEST(cb3.empty());

    generic_test(cb2);
    generic_test(cb3);
}

void pop_front_test() {

    CB_CONTAINER<MyInteger> cb(4);
    cb.push_front(1);
    cb.push_front(2);
    cb.push_front(3);
    cb.push_front(4);
    cb.push_front(5);
    cb.pop_front();

    BOOST_TEST(cb.size() == 3);
    BOOST_TEST(!cb.full());
    BOOST_TEST(cb[0] == 4);

    generic_test(cb);
}

void rinsert_test() {

    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_front(1);
    cb1.push_front(2);
    cb1.push_front(3);
    CB_CONTAINER<MyInteger>::iterator it1 = cb1.begin() + 1;
    it1 = cb1.rinsert(it1, 10);
    CB_CONTAINER<MyInteger> cb2(4);
    cb2.push_front(1);
    cb2.rinsert(cb2.begin());
    cb2.rinsert(cb2.begin(), -1);
    CB_CONTAINER<MyInteger>::iterator it2 = cb2.end() - 2;
    it2 = cb2.rinsert(it2, 5);
    CB_CONTAINER<MyInteger> cb3(2);
    cb3.rinsert(cb3.begin(), 10);
    cb3.rinsert(cb3.begin(), 20);
    cb3.rinsert(cb3.end(), 30);
    cb3.rinsert(cb3.begin(), 40);
    CB_CONTAINER<MyInteger> cb4(4);
    cb4.push_back(1);
    cb4.push_back(2);
    cb4.push_back(3);
    CB_CONTAINER<MyInteger>::iterator it3 = cb4.begin() + 1;
    it3 = cb4.rinsert(it3, 10);
    CB_CONTAINER<MyInteger> cb5(4);
    cb5.push_back(1);
    cb5.rinsert(cb5.begin(), 0);
    cb5.rinsert(cb5.begin(), -1);
    CB_CONTAINER<MyInteger>::iterator it4 = cb5.begin() + 1;
    it4 = cb5.rinsert(it4, 5);
    CB_CONTAINER<MyInteger> cb6(2);
    cb6.rinsert(cb6.end(), 10);
    cb6.rinsert(cb6.end(), 20);
    cb6.rinsert(cb6.begin(), 30);
    cb6.rinsert(cb6.end(), 40);
    CB_CONTAINER<MyInteger> cb7(6);
    cb7.push_back(1);
    cb7.push_back(2);
    cb7.push_back(3);
    cb7.push_back(4);
    cb7.rinsert(cb7.begin() + 2, 5, 6);

    BOOST_TEST(cb1[1] == 10);
    BOOST_TEST(*it1 == 10);
    BOOST_TEST(cb1.full());
    BOOST_TEST(cb2[1] == 5);
    BOOST_TEST(*it2 == 5);
    BOOST_TEST(cb2.full());
    BOOST_TEST(cb2[3] == 1);
    BOOST_TEST(cb3[0] == 40);
    BOOST_TEST(cb3[1] == 20);
    BOOST_TEST(cb4[1] == 10);
    BOOST_TEST(*it3 == 10);
    BOOST_TEST(cb4.full());
    BOOST_TEST(cb5[1] == 5);
    BOOST_TEST(*it4 == 5);
    BOOST_TEST(cb5.full());
    BOOST_TEST(cb6[0] == 30);
    BOOST_TEST(cb6[1] == 10);
    BOOST_TEST(cb7.size() == 6);
    BOOST_TEST(cb7[0] == 1);
    BOOST_TEST(cb7[1] == 2);
    BOOST_TEST(cb7[2] == 6);
    BOOST_TEST(cb7[3] == 6);
    BOOST_TEST(cb7[4] == 6);
    BOOST_TEST(cb7[5] == 6);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
    generic_test(cb5);
    generic_test(cb6);
    generic_test(cb7);
}

void rinsert_n_test() {

    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_front(1);
    cb1.push_front(2);
    cb1.push_front(3);
    cb1.rinsert(cb1.begin() + 1, 2, 10);
    CB_CONTAINER<MyInteger> cb2(2, 3);
    cb2.rinsert(cb2.begin(), 10, 5);
    CB_CONTAINER<MyInteger> cb3(4);
    cb3.rinsert(cb3.end(), 1, 6);
    CB_CONTAINER<MyInteger> cb4(4);
    cb4.push_back(1);
    cb4.push_back(2);
    cb4.push_back(3);
    cb4.rinsert(cb4.begin() + 1, 2, 10);
    MyInteger array[] = { 5, 6, 7, 8, 9 };
    CB_CONTAINER<MyInteger> cb5(6);
    cb5.push_back(1);
    cb5.push_back(2);
    cb5.push_back(3);
    cb5.push_back(4);
    cb5.rinsert(cb5.begin() + 2, array, array + 5);
    cb5.rinsert(cb5.end(), array, array + 5);

    BOOST_TEST(cb1.full());
    BOOST_TEST(cb1[0] == 3);
    BOOST_TEST(cb1[1] == 10);
    BOOST_TEST(cb1[2] == 10);
    BOOST_TEST(cb1[3] == 2);
    BOOST_TEST(cb2[0] == 5);
    BOOST_TEST(cb2[1] == 5);
    BOOST_TEST(cb3[0] == 6);
    BOOST_TEST(cb3.size() == 1);
    BOOST_TEST(cb4.full());
    BOOST_TEST(cb4[0] == 1);
    BOOST_TEST(cb4[1] == 10);
    BOOST_TEST(cb4[2] == 10);
    BOOST_TEST(cb4[3] == 2);
    BOOST_TEST(cb5.size() == 6);
    BOOST_TEST(cb5[0] == 1);
    BOOST_TEST(cb5[1] == 2);
    BOOST_TEST(cb5[2] == 5);
    BOOST_TEST(cb5[3] == 6);
    BOOST_TEST(cb5[4] == 7);
    BOOST_TEST(cb5[5] == 8);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
    generic_test(cb5);
}

void rinsert_range_test() {

    vector<int> v;
    v.push_back(11);
    v.push_back(12);
    v.push_back(13);
    v.push_back(14);
    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.rinsert(cb1.begin() + 1, v.begin(), v.end());
    CB_CONTAINER<MyInteger> cb2(2, 2);
    cb2.rinsert(cb2.begin(), v.begin(), v.end());
    CB_CONTAINER<MyInteger> cb3(5);
    cb3.rinsert(cb3.begin(), v.end(), v.end());
    CB_CONTAINER<MyInteger> cb4(5);
    cb4.rinsert(cb4.begin(), v.begin(), v.begin() + 1);

    BOOST_TEST(cb1.full());
    BOOST_TEST(cb1[0] == 1);
    BOOST_TEST(cb1[1] == 11);
    BOOST_TEST(cb1[2] == 12);
    BOOST_TEST(cb1[3] == 13);
    BOOST_TEST(cb2[0] == 11);
    BOOST_TEST(cb2[1] == 12);
    BOOST_TEST(cb3.empty());
    BOOST_TEST(cb4[0] == 11);
    BOOST_TEST(cb4.size() == 1);


    v.clear();
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    v.push_back(4);
    v.push_back(5);

    CB_CONTAINER<int> cb10(4);
    cb10.push_back(0);
    cb10.push_back(-1);
    cb10.push_back(-2);
    cb10.rinsert(cb10.begin() + 1, MyInputIterator(v.begin()), MyInputIterator(v.end()));
    v.clear();
    v.push_back(11);
    v.push_back(12);
    v.push_back(13);
    v.push_back(14);
    CB_CONTAINER<int> cb11(4);
    cb11.push_back(1);
    cb11.push_back(2);
    cb11.push_back(3);
    cb11.rinsert(cb11.begin() + 1, MyInputIterator(v.begin()), MyInputIterator(v.end()));
    CB_CONTAINER<int> cb12(2, 2);
    cb12.rinsert(cb12.begin(), MyInputIterator(v.begin()), MyInputIterator(v.end()));
    CB_CONTAINER<int> cb13(5);
    cb13.rinsert(cb13.begin(), MyInputIterator(v.end()), MyInputIterator(v.end()));
    CB_CONTAINER<int> cb14(5);
    cb14.rinsert(cb14.begin(), MyInputIterator(v.begin()), MyInputIterator(v.begin() + 1));

    BOOST_TEST(cb10.capacity() == 4);
    BOOST_TEST(cb10[0] == 0);
    BOOST_TEST(cb10[3] == 3);
    BOOST_TEST(cb11.full());
    BOOST_TEST(cb11[0] == 1);
    BOOST_TEST(cb11[1] == 11);
    BOOST_TEST(cb11[2] == 12);
    BOOST_TEST(cb11[3] == 13);
    BOOST_TEST(cb12[0] == 11);
    BOOST_TEST(cb12[1] == 12);
    BOOST_TEST(cb13.empty());
    BOOST_TEST(cb14[0] == 11);
    BOOST_TEST(cb14.size() == 1);


    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
}

void erase_test() {

    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    CB_CONTAINER<MyInteger>::iterator it1 = cb1.erase(cb1.begin() + 1);

    CB_CONTAINER<MyInteger> cb2(1, 1);
    CB_CONTAINER<MyInteger>::iterator it2 = cb2.erase(cb2.begin());

    CB_CONTAINER<MyInteger> cb3(4);
    cb3.push_back(1);
    cb3.push_back(2);
    cb3.push_back(3);
    CB_CONTAINER<MyInteger>::iterator it3 = cb3.erase(cb3.begin() + 2);

    BOOST_TEST(cb1.size() == 2);
    BOOST_TEST(cb1.capacity() == 4);
    BOOST_TEST(*it1 == 3);
    BOOST_TEST(cb1[0] == 1);
    BOOST_TEST(cb1[1] == 3);
    BOOST_TEST(cb2.size() == 0);
    BOOST_TEST(cb2.capacity() == 1);
    BOOST_TEST(it2 == cb2.end());
    BOOST_TEST(cb3.size() == 2);
    BOOST_TEST(cb3.capacity() == 4);
    BOOST_TEST(it3 == cb3.end());
    BOOST_TEST(cb3[0] == 1);
    BOOST_TEST(cb3[1] == 2);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
}

void erase_range_test() {

    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.push_back(4);
    CB_CONTAINER<MyInteger>::iterator it1 = cb1.erase(cb1.begin() + 1, cb1.begin() + 3);

    CB_CONTAINER<MyInteger> cb2(4);
    cb2.push_back(1);
    cb2.push_back(2);
    cb2.push_back(3);
    cb2.push_back(4);
    CB_CONTAINER<MyInteger>::iterator it2 = cb2.erase(cb2.begin(), cb2.begin());

    CB_CONTAINER<MyInteger> cb3(4);
    cb3.push_back(1);
    cb3.push_back(2);
    cb3.push_back(3);
    cb3.push_back(4);
    CB_CONTAINER<MyInteger>::iterator it3 = cb3.erase(cb3.begin() + 2, cb3.end());

    CB_CONTAINER<MyInteger> cb4(10, 1);
    CB_CONTAINER<MyInteger>::iterator it4 = cb4.erase(cb4.begin(), cb4.end());

    BOOST_TEST(cb1.size() == 2);
    BOOST_TEST(cb1.capacity() == 4);
    BOOST_TEST(cb1[0] == 1);
    BOOST_TEST(cb1[1] == 4);
    BOOST_TEST(*it1 == 4);
    BOOST_TEST(cb2.size() == 4);
    BOOST_TEST(cb2[0] == 1);
    BOOST_TEST(cb2[3] == 4);
    BOOST_TEST(*it2 == 1);
    BOOST_TEST(cb3.size() == 2);
    BOOST_TEST(cb3.capacity() == 4);
    BOOST_TEST(cb3[0] == 1);
    BOOST_TEST(cb3[1] == 2);
    BOOST_TEST(it3 == cb3.end());
    BOOST_TEST(cb4.size() == 0);
    BOOST_TEST(cb4.capacity() == 10);
    BOOST_TEST(it4 == cb4.end());

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
}

void rerase_test() {

    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    CB_CONTAINER<MyInteger>::iterator it1 = cb1.rerase(cb1.begin() + 1);

    CB_CONTAINER<MyInteger> cb2(1, 1);
    CB_CONTAINER<MyInteger>::iterator it2 = cb2.rerase(cb2.begin());

    CB_CONTAINER<MyInteger> cb3(4);
    cb3.push_back(1);
    cb3.push_back(2);
    cb3.push_back(3);
    CB_CONTAINER<MyInteger>::iterator it3 = cb3.rerase(cb3.begin());

    BOOST_TEST(cb1.size() == 2);
    BOOST_TEST(cb1.capacity() == 4);
    BOOST_TEST(*it1 == 1);
    BOOST_TEST(cb1[0] == 1);
    BOOST_TEST(cb1[1] == 3);
    BOOST_TEST(cb2.size() == 0);
    BOOST_TEST(cb2.capacity() == 1);
    BOOST_TEST(it2 == cb2.begin());
    BOOST_TEST(cb3.size() == 2);
    BOOST_TEST(cb3.capacity() == 4);
    BOOST_TEST(it3 == cb3.begin());
    BOOST_TEST(*it3 == 2);
    BOOST_TEST(cb3[0] == 2);
    BOOST_TEST(cb3[1] == 3);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
}

void rerase_range_test() {

    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.push_back(4);
    CB_CONTAINER<MyInteger>::iterator it1 = cb1.rerase(cb1.begin() + 1, cb1.begin() + 3);

    CB_CONTAINER<MyInteger> cb2(4);
    cb2.push_back(1);
    cb2.push_back(2);
    cb2.push_back(3);
    cb2.push_back(4);
    CB_CONTAINER<MyInteger>::iterator it2 = cb2.rerase(cb2.begin(), cb2.begin());

    CB_CONTAINER<MyInteger> cb3(4);
    cb3.push_back(1);
    cb3.push_back(2);
    cb3.push_back(3);
    cb3.push_back(4);
    CB_CONTAINER<MyInteger>::iterator it3 = cb3.rerase(cb3.begin(), cb3.begin() + 2);

    CB_CONTAINER<MyInteger> cb4(10, 1);
    CB_CONTAINER<MyInteger>::iterator it4 = cb4.rerase(cb4.begin(), cb4.end());

    BOOST_TEST(cb1.size() == 2);
    BOOST_TEST(cb1.capacity() == 4);
    BOOST_TEST(cb1[0] == 1);
    BOOST_TEST(cb1[1] == 4);
    BOOST_TEST(*it1 == 1);
    BOOST_TEST(cb2.size() == 4);
    BOOST_TEST(cb2[0] == 1);
    BOOST_TEST(cb2[3] == 4);
    BOOST_TEST(*it2 == 1);
    BOOST_TEST(cb3.size() == 2);
    BOOST_TEST(cb3.capacity() == 4);
    BOOST_TEST(cb3[0] == 3);
    BOOST_TEST(cb3[1] == 4);
    BOOST_TEST(it3 == cb3.begin());
    BOOST_TEST(cb4.size() == 0);
    BOOST_TEST(cb4.capacity() == 10);
    BOOST_TEST(it4 == cb4.begin());

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
}

void clear_test() {

    CB_CONTAINER<MyInteger> cb(4);
    cb.push_back(1);
    cb.push_back(2);
    cb.push_back(3);
    cb.push_back(4);
    cb.clear();

    BOOST_TEST(cb.empty());

    generic_test(cb);
}

void equality_test() {

    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.push_back(4);
    CB_CONTAINER<MyInteger> cb2(10);
    cb2.push_back(1);
    cb2.push_back(2);
    cb2.push_back(3);
    cb2.push_back(4);

    BOOST_TEST(cb1 == cb2);
    BOOST_TEST(!(cb2 != cb1));

    generic_test(cb1);
    generic_test(cb2);
}

void lexicographical_comparison_test() {

    CB_CONTAINER<char> cb1(10);
    cb1.push_back('a');
    cb1.push_back('d');
    cb1.push_back('a');
    cb1.push_back('m');
    CB_CONTAINER<char> cb2(5);
    cb2.push_back('j');
    cb2.push_back('o');
    cb2.push_back('h');
    cb2.push_back('n');

    BOOST_TEST(cb2 > cb1);
    BOOST_TEST(cb1 < cb2);
}

void assign_range_test() {

    vector<int> v;
    v.push_back(11);
    v.push_back(12);
    v.push_back(13);
    CB_CONTAINER<MyInteger> cb1(4);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.assign(v.begin() + 1, v.end());
    CB_CONTAINER<MyInteger> cb2(2);
    cb2.push_back(1);
    cb2.push_back(2);
    cb2.assign(v.begin(), v.end());

    BOOST_TEST(cb1.capacity() == 2);
    BOOST_TEST(cb1[0] == 12);
    BOOST_TEST(cb1[1] == 13);
    BOOST_TEST(cb2.full());
    BOOST_TEST(cb2.capacity() == 3);
    BOOST_TEST(cb2[0] == 11);
    BOOST_TEST(cb2[1] == 12);
    BOOST_TEST(cb2[2] == 13);
    BOOST_TEST(cb2.size() == (size_t)distance(v.begin(), v.end()));

    generic_test(cb1);
    generic_test(cb2);
}

// test of the example (introduced in the documentation)
void example_test() {

    CB_CONTAINER<int> cb1(3);
    cb1.push_back(1);
    cb1.push_back(2);

    BOOST_TEST(cb1[0] == 1);
    BOOST_TEST(cb1[1] == 2);
    BOOST_TEST(!cb1.full());
    BOOST_TEST(cb1.size() == 2);
    BOOST_TEST(cb1.capacity() == 3);

    cb1.push_back(3);
    cb1.push_back(4);
    int sum = accumulate(cb1.begin(), cb1.end(), 0);

    BOOST_TEST(cb1[0] == 2);
    BOOST_TEST(cb1[1] == 3);
    BOOST_TEST(cb1[2] == 4);
    BOOST_TEST(*cb1.begin() == 2);
    BOOST_TEST(cb1.front() == 2);
    BOOST_TEST(cb1.back() == 4);
    BOOST_TEST(sum == 9);
    BOOST_TEST(cb1.full());
    BOOST_TEST(cb1.size() == 3);
    BOOST_TEST(cb1.capacity() == 3);

    CB_CONTAINER<int> cb2(5, 1);
    cb2.insert(cb2.begin(), 2);

    BOOST_TEST(cb2[0] == 1);
    BOOST_TEST(cb2[1] == 1);
    BOOST_TEST(cb2[2] == 1);
    BOOST_TEST(cb2[3] == 1);
    BOOST_TEST(cb2[4] == 1);

    vector<int> v;
    v.push_back(100);
    v.push_back(200);
    v.push_back(300);
    cb2.insert(cb2.begin() + 1, v.begin(), v.end());

    BOOST_TEST(cb2[0] == 300);
    BOOST_TEST(cb2[1] == 1);
    BOOST_TEST(cb2[2] == 1);
    BOOST_TEST(cb2[3] == 1);
    BOOST_TEST(cb2[4] == 1);

    CB_CONTAINER<int> cb3(3);
    cb3.push_back(1);
    cb3.push_back(2);
    cb3.push_back(3);

    BOOST_TEST(cb3[0] == 1);
    BOOST_TEST(cb3[1] == 2);
    BOOST_TEST(cb3[2] == 3);

    cb3.push_back(4);
    cb3.push_back(5);

    BOOST_TEST(cb3[0] == 3);
    BOOST_TEST(cb3[1] == 4);
    BOOST_TEST(cb3[2] == 5);

    cb3.pop_back();
    cb3.pop_front();

    BOOST_TEST(cb3[0] == 4);
}

void element_destruction_test() {

    CB_CONTAINER<InstanceCounter> cb(5);
    cb.push_back(InstanceCounter());
    cb.push_back(InstanceCounter());
    cb.push_back(InstanceCounter());
    int prevCount = InstanceCounter::count();
    cb.clear();

    BOOST_TEST(cb.empty());
    BOOST_TEST(prevCount == 3);
    BOOST_TEST(InstanceCounter::count() == 0);
}

void const_methods_test() {

    vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    v.push_back(4);
    v.push_back(5);
    const CB_CONTAINER<MyInteger> cb(5, v.begin(), v.end());

    BOOST_TEST(*cb.begin() == 1);
    BOOST_TEST(*(cb.end() - 1) == 5);
    BOOST_TEST(*cb.rbegin() == 5);
    BOOST_TEST(*(cb.rend() - 1) == 1);
    BOOST_TEST(cb[0] == 1);
    BOOST_TEST(cb.at(1) == 2);
    BOOST_TEST(cb.front() == 1);
    BOOST_TEST(cb.back() == 5);
}

void rotate_test() {

    CB_CONTAINER<MyInteger> cb1(10);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.push_back(4);
    cb1.push_back(5);
    cb1.push_back(6);
    cb1.push_back(7);
    CB_CONTAINER<MyInteger> cb2 = cb1;
    CB_CONTAINER<MyInteger>::iterator it1 = cb1.begin() + 2;
    int v1_0 = *it1;
    int v1_1 = *(it1 + 1);
    int v1_2 = *(it1 + 2);
    int v1_3 = *(it1 + 3);
    int v1_4 = *(it1 + 4);
    int v1_r1 = *(it1 - 1);
    int v1_r2 = *(it1 - 2);
    cb1.rotate(it1);
    rotate(cb2.begin(), cb2.begin() + 2, cb2.end());

    CB_CONTAINER<MyInteger> cb3(7);
    cb3.push_back(1);
    cb3.push_back(2);
    cb3.push_back(3);
    cb3.push_back(4);
    cb3.push_back(5);
    cb3.push_back(6);
    cb3.push_back(7);
    cb3.push_back(8);
    cb3.push_back(9);
    CB_CONTAINER<MyInteger> cb4 = cb3;
    CB_CONTAINER<MyInteger>::iterator it2 = cb3.begin() + 1;
    int v2_0 = *it2;
    int v2_1 = *(it2 + 1);
    int v2_2 = *(it2 + 2);
    int v2_3 = *(it2 + 3);
    int v2_4 = *(it2 + 4);
    int v2_5 = *(it2 + 5);
    int v2_r1 = *(it2 - 1);
    cb3.rotate(it2);
    rotate(cb4.begin(), cb4.begin() + 1, cb4.end());

    CB_CONTAINER<MyInteger> cb5(10);
    cb5.push_back(1);
    cb5.push_back(2);
    cb5.push_back(3);
    cb5.push_back(4);
    cb5.push_back(5);
    cb5.push_back(6);
    cb5.push_back(7);
    CB_CONTAINER<MyInteger> cb6 = cb5;
    CB_CONTAINER<MyInteger>::iterator it3 = cb5.begin() + 5;
    int v3_0 = *it3;
    int v3_1 = *(it3 + 1);
    int v3_r1 = *(it3 - 1);
    int v3_r2 = *(it3 - 2);
    int v3_r3 = *(it3 - 3);
    int v3_r4 = *(it3 - 4);
    int v3_r5 = *(it3 - 5);
    cb5.rotate(it3);
    rotate(cb6.begin(), cb6.begin() + 5, cb6.end());

    BOOST_TEST(!cb1.full());
    BOOST_TEST(cb1 == cb2);
    BOOST_TEST(v1_0 == *it1);
    BOOST_TEST(v1_1 == *(it1 + 1));
    BOOST_TEST(v1_2 == *(it1 + 2));
    BOOST_TEST(v1_3 == *(it1 + 3));
    BOOST_TEST(v1_4 == *(it1 + 4));
    BOOST_TEST(v1_r1 == *(it1 + 6));
    BOOST_TEST(v1_r2 == *(it1 + 5));
    BOOST_TEST(cb1.begin() == it1);
    BOOST_TEST(v1_0 == cb1[0]);
    BOOST_TEST(v1_1 == cb1[1]);
    BOOST_TEST(v1_2 == cb1[2]);
    BOOST_TEST(v1_3 == cb1[3]);
    BOOST_TEST(v1_4 == cb1[4]);
    BOOST_TEST(v1_r1 == cb1[6]);
    BOOST_TEST(v1_r2 == cb1[5]);
    BOOST_TEST(cb3.full());
    BOOST_TEST(cb3 == cb4);
    BOOST_TEST(v2_0 == *it2);
    BOOST_TEST(v2_1 == *(it2 + 1));
    BOOST_TEST(v2_2 == *(it2 + 2));
    BOOST_TEST(v2_3 == *(it2 + 3));
    BOOST_TEST(v2_4 == *(it2 + 4));
    BOOST_TEST(v2_5 == *(it2 + 5));
    BOOST_TEST(v2_r1 == *(it2 + 6));
    BOOST_TEST(cb3.begin() == it2);
    BOOST_TEST(v2_0 == cb3[0]);
    BOOST_TEST(v2_1 == cb3[1]);
    BOOST_TEST(v2_2 == cb3[2]);
    BOOST_TEST(v2_3 == cb3[3]);
    BOOST_TEST(v2_4 == cb3[4]);
    BOOST_TEST(v2_5 == cb3[5]);
    BOOST_TEST(v2_r1 == cb3[6]);
    BOOST_TEST(!cb5.full());
    BOOST_TEST(cb5 == cb6);
    BOOST_TEST(v3_0 == cb5[0]);
    BOOST_TEST(v3_1 == cb5[1]);
    BOOST_TEST(v3_r1 == cb5[6]);
    BOOST_TEST(v3_r2 == cb5[5]);
    BOOST_TEST(v3_r3 == cb5[4]);
    BOOST_TEST(v3_r4 == cb5[3]);
    BOOST_TEST(v3_r5 == cb5[2]);

    generic_test(cb1);
    generic_test(cb2);
    generic_test(cb3);
    generic_test(cb4);
    generic_test(cb5);
    generic_test(cb6);
}

int MyInteger::ms_exception_trigger = 0;
int InstanceCounter::ms_count = 0;

void move_container_on_cpp11() {
    CB_CONTAINER<MyInteger> cb1(10);
    cb1.push_back(1);
    cb1.push_back(2);
    cb1.push_back(3);
    cb1.push_back(4);
    cb1.push_back(5);
    cb1.push_back(6);
    
    // Checking move constructor
    CB_CONTAINER<MyInteger> cb2(static_cast<CB_CONTAINER<MyInteger>&& >(cb1));
    CB_CONTAINER<MyInteger>::iterator it2 = cb2.begin() + 1;

    BOOST_TEST(cb1.empty());
    BOOST_TEST(!cb2.empty());
    BOOST_TEST(it2[0] == 2);
    BOOST_TEST(it2[-1] == 1);
    BOOST_TEST(it2[2] == 4);

    // Checking move assignment
    cb1 = static_cast<CB_CONTAINER<MyInteger>&& >(cb2);
    CB_CONTAINER<MyInteger>::iterator it1 = cb1.begin() + 1;

    BOOST_TEST(!cb1.empty());
    BOOST_TEST(cb2.empty());
    BOOST_TEST(it1[0] == 2);
    BOOST_TEST(it1[-1] == 1);
    BOOST_TEST(it1[2] == 4);
}


struct noncopyable_movable_except_t
{
    noncopyable_movable_except_t(const noncopyable_movable_except_t&) = delete;
    noncopyable_movable_except_t& operator=(const noncopyable_movable_except_t&) = delete;

private:
    bool is_moved_;
    int value_;
public:
    static int next_value;

    explicit noncopyable_movable_except_t()
        : is_moved_(false)
        , value_(next_value ++)
    {}

    noncopyable_movable_except_t(noncopyable_movable_except_t&& x) {
        is_moved_ = x.is_moved_;
        value_ = x.value_;
        x.is_moved_ = true;
    }

    noncopyable_movable_except_t& operator=(noncopyable_movable_except_t&& x) {
        is_moved_ = x.is_moved_;
        value_ = x.value_;
        x.is_moved_ = true;
        return *this;
    }

    bool is_moved() const {
        return is_moved_;
    }

    int value() const {
        return value_;
    }

    void reinit() { is_moved_ = false; value_ = next_value ++; }
};

struct noncopyable_movable_noexcept_t
{
    noncopyable_movable_noexcept_t(const noncopyable_movable_noexcept_t&) = delete;
    noncopyable_movable_noexcept_t& operator=(const noncopyable_movable_noexcept_t&) = delete;

private:
    bool is_moved_;
    int value_;
public:
    static int next_value;

    explicit noncopyable_movable_noexcept_t()
        : is_moved_(false)
        , value_(next_value ++)
    {}

    noncopyable_movable_noexcept_t(noncopyable_movable_noexcept_t&& x) noexcept {
        is_moved_ = x.is_moved_;
        value_ = x.value_;
        x.is_moved_ = true;
    }

    noncopyable_movable_noexcept_t& operator=(noncopyable_movable_noexcept_t&& x) noexcept {
        is_moved_ = x.is_moved_;
        value_ = x.value_;
        x.is_moved_ = true;
        return *this;
    }

    bool is_moved() const {
        return is_moved_;
    }

    int value() const {
        return value_;
    }

    void reinit() { is_moved_ = false; value_ = next_value ++; }
};

int noncopyable_movable_noexcept_t::next_value = 1;
int noncopyable_movable_except_t::next_value = 1;

template <class T>
void move_container_values_impl() {
    using noncopyable_movable_test_t = T;
    noncopyable_movable_test_t::next_value = 1;

    CB_CONTAINER<noncopyable_movable_test_t> cb1(40);
    noncopyable_movable_test_t var;
    cb1.push_back(std::move(var));
    BOOST_TEST(!cb1.back().is_moved());
    BOOST_TEST(cb1.back().value() == 1);
    BOOST_TEST(var.is_moved());
    BOOST_TEST(cb1.size() == 1);

    var.reinit();
    cb1.push_front(std::move(var));
    BOOST_TEST(!cb1.front().is_moved());
    BOOST_TEST(cb1.front().value() == 2);
    BOOST_TEST(var.is_moved());
    BOOST_TEST(cb1.size() == 2);

    cb1.push_back();
    BOOST_TEST(!cb1.back().is_moved());
    BOOST_TEST(cb1.back().value() == 3);
    BOOST_TEST(cb1.size() == 3);

    cb1.push_front();
    BOOST_TEST(!cb1.front().is_moved());
    BOOST_TEST(cb1.front().value() == 4);
    BOOST_TEST(cb1.size() == 4);

    cb1.insert(cb1.begin());
    BOOST_TEST(!cb1.front().is_moved());
    BOOST_TEST(cb1.front().value() == 5);
    BOOST_TEST(cb1.size() == 5);

    var.reinit();
    cb1.insert(cb1.begin(), std::move(var));
    BOOST_TEST(!cb1.front().is_moved());
    BOOST_TEST(cb1.front().value() == 6);
    BOOST_TEST(cb1.size() == 6);

    cb1.rinsert(cb1.begin());
    BOOST_TEST(!cb1.front().is_moved());
    BOOST_TEST(cb1.front().value() == 7);
    BOOST_TEST(cb1.size() == 7);

    var.reinit();
    cb1.rinsert(cb1.begin(), std::move(var));
    BOOST_TEST(!cb1.front().is_moved());
    BOOST_TEST(cb1.front().value() == 8);
    BOOST_TEST(cb1.size() == 8);

    
    BOOST_TEST(cb1[0].value() == 8);
    BOOST_TEST(cb1[1].value() == 7);
    BOOST_TEST(cb1[2].value() == 6);
    BOOST_TEST(cb1[3].value() == 5);
    BOOST_TEST(cb1[4].value() == 4);
    BOOST_TEST(cb1[5].value() == 2);
    BOOST_TEST(cb1[6].value() == 1);
    BOOST_TEST(cb1[7].value() == 3);
    cb1.rotate(cb1.begin() + 2);
    BOOST_TEST(cb1[0].value() == 6);
    BOOST_TEST(cb1[1].value() == 5);
    BOOST_TEST(cb1[2].value() == 4);
    BOOST_TEST(cb1[3].value() == 2);
    BOOST_TEST(cb1[4].value() == 1);
    BOOST_TEST(cb1[5].value() == 3);
    BOOST_TEST(cb1[6].value() == 8);
    BOOST_TEST(cb1[7].value() == 7);

    BOOST_TEST(!cb1[0].is_moved());
    BOOST_TEST(!cb1[1].is_moved());
    BOOST_TEST(!cb1[2].is_moved());
    BOOST_TEST(!cb1[3].is_moved());
    BOOST_TEST(!cb1[4].is_moved());
    BOOST_TEST(!cb1[5].is_moved());
    BOOST_TEST(!cb1[6].is_moved());
    BOOST_TEST(!cb1[7].is_moved());
    
    cb1.linearize();
    BOOST_TEST(!cb1[0].is_moved());
    BOOST_TEST(!cb1[1].is_moved());
    BOOST_TEST(!cb1[2].is_moved());
    BOOST_TEST(!cb1[3].is_moved());
    BOOST_TEST(!cb1[4].is_moved());
    BOOST_TEST(!cb1[5].is_moved());
    BOOST_TEST(!cb1[6].is_moved());
    BOOST_TEST(!cb1[7].is_moved());
    BOOST_TEST(cb1[0].value() == 6);
    BOOST_TEST(cb1[1].value() == 5);
    BOOST_TEST(cb1[2].value() == 4);
    BOOST_TEST(cb1[3].value() == 2);
    BOOST_TEST(cb1[4].value() == 1);
    BOOST_TEST(cb1[5].value() == 3);
    BOOST_TEST(cb1[6].value() == 8);
    BOOST_TEST(cb1[7].value() == 7);

    cb1.erase(cb1.begin());
    BOOST_TEST(!cb1[0].is_moved());
    BOOST_TEST(!cb1[1].is_moved());
    BOOST_TEST(!cb1[2].is_moved());
    BOOST_TEST(!cb1[3].is_moved());
    BOOST_TEST(!cb1[4].is_moved());
    BOOST_TEST(!cb1[5].is_moved());
    BOOST_TEST(!cb1[6].is_moved());
    BOOST_TEST(cb1[0].value() == 5);
    BOOST_TEST(cb1[1].value() == 4);
    BOOST_TEST(cb1[2].value() == 2);
    BOOST_TEST(cb1[3].value() == 1);
    BOOST_TEST(cb1[4].value() == 3);
    BOOST_TEST(cb1[5].value() == 8);
    BOOST_TEST(cb1[6].value() == 7);

    cb1.rerase(cb1.begin());
    BOOST_TEST(!cb1[0].is_moved());
    BOOST_TEST(!cb1[1].is_moved());
    BOOST_TEST(!cb1[2].is_moved());
    BOOST_TEST(!cb1[3].is_moved());
    BOOST_TEST(!cb1[4].is_moved());
    BOOST_TEST(!cb1[5].is_moved());
    BOOST_TEST(cb1[0].value() == 4);
    BOOST_TEST(cb1[1].value() == 2);
    BOOST_TEST(cb1[2].value() == 1);
    BOOST_TEST(cb1[3].value() == 3);
    BOOST_TEST(cb1[4].value() == 8);
    BOOST_TEST(cb1[5].value() == 7);

    cb1.erase(cb1.begin(), cb1.begin() + 1);
    BOOST_TEST(!cb1[0].is_moved());
    BOOST_TEST(!cb1[1].is_moved());
    BOOST_TEST(!cb1[2].is_moved());
    BOOST_TEST(!cb1[3].is_moved());
    BOOST_TEST(!cb1[4].is_moved());
    BOOST_TEST(cb1[0].value() == 2);
    BOOST_TEST(cb1[1].value() == 1);
    BOOST_TEST(cb1[2].value() == 3);
    BOOST_TEST(cb1[3].value() == 8);
    BOOST_TEST(cb1[4].value() == 7);

    cb1.rerase(cb1.begin(), cb1.begin() + 1);
    BOOST_TEST(!cb1[0].is_moved());
    BOOST_TEST(!cb1[1].is_moved());
    BOOST_TEST(!cb1[2].is_moved());
    BOOST_TEST(!cb1[3].is_moved());
    BOOST_TEST(cb1[0].value() == 1);
    BOOST_TEST(cb1[1].value() == 3);
    BOOST_TEST(cb1[2].value() == 8);
    BOOST_TEST(cb1[3].value() == 7);
}

void move_container_values_noexcept() {
    move_container_values_impl<noncopyable_movable_noexcept_t>();

    using noncopyable_movable_test_t = noncopyable_movable_noexcept_t;
    noncopyable_movable_test_t::next_value = 1;
    CB_CONTAINER<noncopyable_movable_test_t> cb1(40);
    cb1.push_back();
    cb1.push_back();
    cb1.push_back();
    cb1.push_back();
    cb1.push_back();
    cb1.push_back();
    cb1.push_back();
    cb1.push_back();

    cb1.set_capacity(100);
    BOOST_TEST(!cb1[0].is_moved());
    BOOST_TEST(!cb1[1].is_moved());
    BOOST_TEST(!cb1[2].is_moved());
    BOOST_TEST(!cb1[3].is_moved());
    BOOST_TEST(!cb1[4].is_moved());
    BOOST_TEST(!cb1[5].is_moved());
    BOOST_TEST(!cb1[6].is_moved());
    BOOST_TEST(!cb1[7].is_moved());
    BOOST_TEST(cb1[0].value() == 1);
    BOOST_TEST(cb1[1].value() == 2);
    BOOST_TEST(cb1[2].value() == 3);
    BOOST_TEST(cb1[3].value() == 4);
    BOOST_TEST(cb1[4].value() == 5);
    BOOST_TEST(cb1[5].value() == 6);
    BOOST_TEST(cb1[6].value() == 7);
    BOOST_TEST(cb1[7].value() == 8);

    cb1.rset_capacity(101);
    BOOST_TEST(!cb1[0].is_moved());
    BOOST_TEST(!cb1[1].is_moved());
    BOOST_TEST(!cb1[2].is_moved());
    BOOST_TEST(!cb1[3].is_moved());
    BOOST_TEST(!cb1[4].is_moved());
    BOOST_TEST(!cb1[5].is_moved());
    BOOST_TEST(!cb1[6].is_moved());
    BOOST_TEST(!cb1[7].is_moved());
    BOOST_TEST(cb1[0].value() == 1);
    BOOST_TEST(cb1[1].value() == 2);
    BOOST_TEST(cb1[2].value() == 3);
    BOOST_TEST(cb1[3].value() == 4);
    BOOST_TEST(cb1[4].value() == 5);
    BOOST_TEST(cb1[5].value() == 6);
    BOOST_TEST(cb1[6].value() == 7);
    BOOST_TEST(cb1[7].value() == 8);

    cb1.set_capacity(2);
    BOOST_TEST(!cb1[0].is_moved());
    BOOST_TEST(!cb1[1].is_moved());
    BOOST_TEST(cb1[0].value() == 1);
    BOOST_TEST(cb1[1].value() == 2);

    cb1.rset_capacity(1);
    BOOST_TEST(!cb1[0].is_moved());
    BOOST_TEST(cb1[0].value() == 2);
}

// Counts the special member functions called on it, to check what emplace does.
struct emplace_counter {
    static int arg_ctor, copy_ctor, move_ctor, copy_assign, move_assign, dtor;
    static void reset() { arg_ctor = copy_ctor = move_ctor = copy_assign = move_assign = dtor = 0; }

    int a;
    int b;
    emplace_counter(int x, int y) : a(x), b(y) { ++arg_ctor; }
    emplace_counter(const emplace_counter& o) : a(o.a), b(o.b) { ++copy_ctor; }
    emplace_counter(emplace_counter&& o) noexcept : a(o.a), b(o.b) { ++move_ctor; }
    emplace_counter& operator=(const emplace_counter& o) { a = o.a; b = o.b; ++copy_assign; return *this; }
    emplace_counter& operator=(emplace_counter&& o) noexcept { a = o.a; b = o.b; ++move_assign; return *this; }
    ~emplace_counter() { ++dtor; }
};
int emplace_counter::arg_ctor, emplace_counter::copy_ctor, emplace_counter::move_ctor;
int emplace_counter::copy_assign, emplace_counter::move_assign, emplace_counter::dtor;

void emplace_special_members_test() {
    CB_CONTAINER<emplace_counter> cb(2);

    // Not full: constructed in place, never copied or assigned. (The space optimized buffer may
    // move existing elements when it grows, so move construction is not checked here.)
    emplace_counter::reset();
    cb.emplace_back(1, 2);
    cb.emplace_front(3, 4);
    BOOST_TEST_EQ(emplace_counter::arg_ctor, 2);
    BOOST_TEST_EQ(emplace_counter::copy_ctor, 0);
    BOOST_TEST_EQ(emplace_counter::copy_assign, 0);
    BOOST_TEST_EQ(emplace_counter::move_assign, 0);
    BOOST_TEST_EQ(emplace_counter::dtor, emplace_counter::move_ctor);
    BOOST_TEST(cb.front().a == 3 && cb.front().b == 4);
    BOOST_TEST(cb.back().a == 1 && cb.back().b == 2);

    // Full: one temporary, move-assigned over the overwritten element, then destroyed.
    emplace_counter::reset();
    cb.emplace_back(5, 6);
    BOOST_TEST_EQ(emplace_counter::arg_ctor, 1);
    BOOST_TEST_EQ(emplace_counter::move_assign, 1);
    BOOST_TEST_EQ(emplace_counter::dtor, 1);
    BOOST_TEST_EQ(emplace_counter::copy_ctor + emplace_counter::move_ctor + emplace_counter::copy_assign, 0);
    BOOST_TEST(cb.front().a == 1 && cb.back().a == 5);

    emplace_counter::reset();
    cb.emplace_front(7, 8);
    BOOST_TEST_EQ(emplace_counter::arg_ctor, 1);
    BOOST_TEST_EQ(emplace_counter::move_assign, 1);
    BOOST_TEST_EQ(emplace_counter::dtor, 1);
    BOOST_TEST_EQ(emplace_counter::copy_ctor + emplace_counter::move_ctor + emplace_counter::copy_assign, 0);
    BOOST_TEST(cb.front().a == 7 && cb.back().a == 1);

    // emplace_* return void, unlike the C++17 standard containers (nothing is inserted if the capacity is 0).
    static_assert(std::is_void<decltype(cb.emplace_back(0, 0))>::value, "emplace_back returns void");
    static_assert(std::is_void<decltype(cb.emplace_front(0, 0))>::value, "emplace_front returns void");
}

void emplace_move_only_test() {
    // Move-only elements, default constructed in place (emplace with no arguments).
    CB_CONTAINER<noncopyable_movable_noexcept_t> cb(2);
    noncopyable_movable_noexcept_t::next_value = 1;
    cb.emplace_back();  // value 1
    cb.emplace_front(); // value 2
    BOOST_TEST_EQ(cb.size(), 2u);
    BOOST_TEST_EQ(cb.front().value(), 2);
    BOOST_TEST_EQ(cb.back().value(), 1);
    cb.emplace_back(); // value 3, overwrites 2
    BOOST_TEST_EQ(cb.front().value(), 1);
    BOOST_TEST_EQ(cb.back().value(), 3);
    cb.emplace_front(); // value 4, overwrites 3
    BOOST_TEST_EQ(cb.front().value(), 4);
    BOOST_TEST_EQ(cb.back().value(), 1);
    BOOST_TEST(!cb.front().is_moved() && !cb.back().is_moved());
}

void emplace_aliasing_test() {
    // An argument referring to an element of the same buffer.
    // Full buffer: the temporary is built before the element is overwritten.
    CB_CONTAINER<std::string> cb(3);
    cb.push_back(std::string(30, 'a'));
    cb.push_back(std::string(30, 'b'));
    cb.push_back(std::string(30, 'c'));
    cb.emplace_back(cb.front());  // overwrites "a..." with a copy of it
    BOOST_TEST(cb[0] == std::string(30, 'b') && cb[1] == std::string(30, 'c') && cb[2] == std::string(30, 'a'));
    cb.emplace_front(cb.back());  // overwrites "a..." with a copy of it
    BOOST_TEST(cb[0] == std::string(30, 'a') && cb[1] == std::string(30, 'b') && cb[2] == std::string(30, 'c'));

    // Growing buffer: for the space optimized buffer some of these calls reallocate, which must not
    // leave the argument dangling. emplace_back and emplace_front are tested separately so that each
    // of them is the call that triggers reallocation.
    CB_CONTAINER<std::string> cb2(100);
    cb2.push_back(std::string(30, 'x'));
    for (int i = 0; i < 40; ++i)
        cb2.emplace_back(cb2.front());
    BOOST_TEST_EQ(cb2.size(), 41u);
    BOOST_TEST(std::count(cb2.begin(), cb2.end(), std::string(30, 'x')) == 41);

    CB_CONTAINER<std::string> cb3(100);
    cb3.push_back(std::string(30, 'y'));
    for (int i = 0; i < 40; ++i)
        cb3.emplace_front(cb3.back());
    BOOST_TEST_EQ(cb3.size(), 41u);
    BOOST_TEST(std::count(cb3.begin(), cb3.end(), std::string(30, 'y')) == 41);
}

#if !defined(BOOST_NO_EXCEPTIONS)
void emplace_throwing_assignment_test() {
    // Full buffer: the temporary is constructed, then the move assignment throws.
    // MyInteger has no move assignment, so its copy assignment is used; trigger 2 lets the
    // constructor succeed and makes the assignment throw. The overwritten element is left in
    // whatever state the assignment leaves it (MyInteger's is unusable), so only the other
    // elements and the buffer's structure are checked.
    CB_CONTAINER<MyInteger> cb(3);
    cb.push_back(1);
    cb.push_back(2);
    cb.push_back(3);
    MyInteger::set_exception_trigger(2);
    BOOST_TEST_THROWS(cb.emplace_back(4), std::exception); // overwrites the front element
    BOOST_TEST_EQ(cb.size(), 3u);
    BOOST_TEST(cb[1] == 2 && cb[2] == 3);

    CB_CONTAINER<MyInteger> cb2(3);
    cb2.push_back(1);
    cb2.push_back(2);
    cb2.push_back(3);
    MyInteger::set_exception_trigger(2);
    BOOST_TEST_THROWS(cb2.emplace_front(0), std::exception); // overwrites the back element
    BOOST_TEST_EQ(cb2.size(), 3u);
    BOOST_TEST(cb2[0] == 1 && cb2[1] == 2); // m_first was restored
    MyInteger::set_exception_trigger(0);
}
#endif // #if !defined(BOOST_NO_EXCEPTIONS)

void emplace_sequence_test() {
    // A long mixed sequence of operations, checked against a std::deque model of a circular buffer.
    const std::size_t capacity = 5;
    CB_CONTAINER<std::pair<int, int> > cb(capacity);
    std::deque<std::pair<int, int> > model;
    for (int i = 0; i < 300; ++i) {
        switch ((i * 7 + i / 11) % 6) {
        case 0:
        case 1:
            cb.emplace_back(i, -i);
            model.push_back(std::make_pair(i, -i));
            if (model.size() > capacity)
                model.pop_front();
            break;
        case 2:
        case 3:
            cb.emplace_front(i, -i);
            model.push_front(std::make_pair(i, -i));
            if (model.size() > capacity)
                model.pop_back();
            break;
        case 4:
            if (!model.empty()) {
                cb.pop_back();
                model.pop_back();
            }
            break;
        default:
            if (!model.empty()) {
                cb.pop_front();
                model.pop_front();
            }
            break;
        }
        BOOST_TEST_EQ(cb.size(), model.size());
        BOOST_TEST(std::equal(model.begin(), model.end(), cb.begin()));
    }
}

void check_containers_exception_specifications() {
    BOOST_TEST(std::is_nothrow_default_constructible<CB_CONTAINER<int> >::value);
    BOOST_TEST(std::is_nothrow_move_assignable<CB_CONTAINER<int> >::value);
    BOOST_TEST(std::is_nothrow_move_constructible<CB_CONTAINER<int> >::value);
}

// add common tests into a test suite
void run_common_tests()
{
    basic_test();
    constructor_and_element_access_test();
    size_test();
    allocator_test();
    begin_and_end_test();
    rbegin_and_rend_test();
    element_access_and_insert_test();
    at_test();
    front_and_back_test();
    linearize_test();
    array_range_test();
    capacity_and_reserve_test();
    full_and_empty_test();
    set_capacity_test();
    rset_capacity_test();
    resize_test();
    rresize_test();
    constructor_test();
    assign_test();
    copy_constructor_and_assign_test();
    swap_test();
    push_back_test();
    pop_back_test();
    emplace_test();
#if !defined(BOOST_NO_EXCEPTIONS)
    emplace_exception_test();
#endif
    insert_test();
    insert_n_test();
    insert_range_test();
    push_front_test();
    pop_front_test();
    rinsert_test();
    rinsert_n_test();
    rinsert_range_test();
    erase_test();
    erase_range_test();
    rerase_test();
    rerase_range_test();
    clear_test();
    equality_test();
    lexicographical_comparison_test();
    assign_range_test();
    example_test();
    element_destruction_test();
    const_methods_test();
    rotate_test();
    move_container_on_cpp11();
    move_container_values_noexcept();
    check_containers_exception_specifications();
    emplace_special_members_test();
    emplace_move_only_test();
    emplace_aliasing_test();
#if !defined(BOOST_NO_EXCEPTIONS)
    emplace_throwing_assignment_test();
#endif
    emplace_sequence_test();
    cxx11_allocator_test();
}

