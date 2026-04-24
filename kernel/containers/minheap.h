#pragma once

/**
 * DISCLOSURE:
 * 
 * Used code from https://www.geeksforgeeks.org/dsa/priority-queue-set-1-introduction/.
 */

#include <stdbool.h>
#include <stddef.h>


// =========================== //
// === Priority Queue (PQ) === //
// =========================== //

/**
 * Prerequisite:
 *   - bool T::operator<=(T& other) const;
 */
template<typename T, size_t LEN=256>
class MinHeap {
  public:
	const size_t CAP;

  private:
	T vla[LEN];
	size_t sz;

  public:
	// Initialization routines
	MinHeap();
	void reset();

	// Size and capacity query routines
	bool empty() const;
	bool full() const;
	size_t size() const;

	// Main interface routines
	void push(T elem);
	T pop();
	T& top();

  private:
	void shiftup(size_t i);
	void shiftdown(size_t i);
};


// ========================== //
// === PQ helper routines === //
// ========================== //

/** Heap relation index calculations */
inline size_t parent(size_t i) { return (i - 1) / 2; }
inline size_t left(size_t i)   { return 2*i + 1; }
inline size_t right(size_t i)  { return 2*i + 2; }


/** Shift up an element up the heap */
template<typename T, size_t LEN>
void MinHeap<T,LEN>::shiftup(size_t i) {
	while (i > 0 && !(vla[parent(i)] <= vla[i])) {
		T tmp = vla[i];
		vla[i] = vla[parent(i)];
		vla[parent(i)] = tmp;
        i = parent(i);
    }
}

/** Shift up an element down the heap */
template<typename T, size_t LEN>
void MinHeap<T,LEN>::shiftdown(size_t i) {
	size_t next = i;
    size_t l = left(i);
    if (l < sz && vla[l] <= vla[next]) { next = l; }
    size_t r = right(i);
    if (r < sz && vla[r] <= vla[next]) { next = r; }

    if (i != next) {
        T tmp = vla[i];
		vla[i] = vla[next];
		vla[next] = tmp;
        shiftdown(next);
    }
}


// =================================== //
// ===== Initialization routines ===== //
// =================================== //

/** Construct an empty bounded buffer object, readily initialized. */
template<typename T, size_t LEN>
MinHeap<T,LEN>::MinHeap() : CAP(LEN), sz(0) {}

/** Reset the buffer back to an empty state. */
template<typename T, size_t LEN>
void MinHeap<T,LEN>::reset() { sz = 0; }


// ============================================ //
// ===== Size and capacity query routines ===== //
// ============================================ //

/** Boolean check for whether the buffer **is** empty. */
template<typename T, size_t LEN>
bool MinHeap<T,LEN>::empty() const {
	return (sz == 0);
}

/** Boolean check for whether the buffer **is** full. */
template<typename T, size_t LEN>
bool MinHeap<T,LEN>::full() const {
	return (sz == CAP);
}

/** Query the current size of the buffer. */
template<typename T, size_t LEN>
size_t MinHeap<T,LEN>::size() const {
	return sz;
}


// =================================== //
// ===== Main interface routines ===== //
// =================================== //

/** Insert a new element */
template<typename T, size_t LEN>
void MinHeap<T,LEN>::push(T elem) {
	if (sz == CAP) { return; }
    vla[sz] = elem;
    shiftup(sz++);
}

/** Extract element with minimum priority */
template<typename T, size_t LEN>
T MinHeap<T,LEN>::pop() {
	if (sz == 0) { return T(); }
    T res = vla[0];
    vla[0] = vla[--sz];
    shiftdown(0);
    return res;
}

/** Fetch current minimum element */
template<typename T, size_t LEN>
T& MinHeap<T,LEN>::top() {
	return vla[0];
}

