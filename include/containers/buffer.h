#pragma once

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "system/util.h"
#include "config.h"


// ============================= //
// === Buffer Data Structure === //
// ============================= //

template<typename T, int CAP>
class Buffer {
	T vla[CAP];
	int tail, sz;

  public:
	// Initialization routines
	Buffer(const Buffer&) = default;
	Buffer();
  	void reset();

	// Size and capacity query routines
	bool empty() const;
	bool full() const;
	int size() const;
	int cap() const;

	// Accessor routines
	T& front();
	T& back();
	T& operator[](int idx);

	// Elementary modifier routines
	void push_front(T elem);
	T pop_front();
	T pop_back();

	// Iterator pattern (basic)
	const T* begin() const;
	const T* end() const;
	const T* next(const T* cur) const;
};

// Utility for IO buffers (with C-style strings)
constexpr const int IOCAP = 64;
typedef Buffer<char,IOCAP> IOBuffer;
void dump(IOBuffer&, const char* src);
void dumpf(IOBuffer&, const char *fmt, ...);
void flush(IOBuffer&, char* dst);


// =================================== //
// ===== Initialization routines ===== //
// =================================== //

/** Construct an empty bounded buffer object, readily initialized. */
template<typename T, int CAP>
Buffer<T,CAP>::Buffer() : tail(0), sz(0) {}

/** Reset the buffer back to an empty state. */
template<typename T, int CAP>
void Buffer<T,CAP>::reset() { tail = sz = 0; }


// ============================================ //
// ===== Size and capacity query routines ===== //
// ============================================ //

/** Boolean check for whether the buffer **is** empty. */
template<typename T, int CAP>
bool Buffer<T,CAP>::empty() const {
	return (sz == 0);
}

/** Boolean check for whether the buffer **is** full. */
template<typename T, int CAP>
bool Buffer<T,CAP>::full() const {
	return (sz == CAP);
}

/** Query the current size of the buffer. */
template<typename T, int CAP>
int Buffer<T,CAP>::size() const {
	return sz;
}

/** Query the capacity of the delcared buffer */
template<typename T, int CAP>
int Buffer<T,CAP>::cap() const {
	return CAP;
}


// ============================= //
// ===== Accessor routines ===== //
// ============================= //

/** Fetch the element at the front/head end of the buffer. Return null char otherwise. */
template<typename T, int CAP>
T& Buffer<T,CAP>::front() {
	return operator[](sz-1);
}

/** Fetch the element at the back/tail end of the buffer. Return null char otherwise. */
template<typename T, int CAP>
T& Buffer<T,CAP>::back() {
	if (sz == 0) { return vla[0]; }
	return vla[tail];
}

template<typename T, int CAP>
T& Buffer<T,CAP>::operator[](int idx) {
	if (idx >= sz) { return vla[0]; }
	return vla[(tail+idx) % CAP];
}


// ======================================== //
// ===== Elementary modifier routines ===== //
// ======================================== //

/** Insert an element to the front/head end of the buffer. If full, do nothing. */
template<typename T, int CAP>
void Buffer<T,CAP>::push_front(T c) {
	if (sz == CAP) { return; }
	unsigned int headp1 = (tail + sz) % CAP;
	vla[headp1] = c;
	sz += 1;
}

/** Remove an element from the front/head end of the buffer. If empty, return null char. */
template<typename T, int CAP>
T Buffer<T,CAP>::pop_front() {
	if (sz == 0) { return T(); }
	unsigned int head = (tail + sz - 1) % CAP;
	T c = vla[head];
	sz -= 1;
	return c;
}

/** Remove an element from the back/tail end of the buffer. If empty, return null char. */
template<typename T, int CAP>
T Buffer<T,CAP>::pop_back() {
	if (sz == 0) { return T(); }
	T c = vla[tail];
	tail += 1; tail %= CAP;
	sz -= 1;
	return c;
}


// ============================ //
// ===== Iterator pattern ===== //
// ============================ //

template<typename T, int CAP>
const T* Buffer<T,CAP>::begin() const { return vla+tail; }

template<typename T, int CAP>
const T* Buffer<T,CAP>::end() const { return vla+((tail+sz)%CAP); }

template<typename T, int CAP>
const T* Buffer<T,CAP>::next(const T* cur) const { return vla+((cur-vla+1)%CAP); }


// ======================================= //
// ===== Iterative modifier routines ===== //
// ======================================= //

/** String version of push_front(); insert all characters given string to the buffer. */
inline void dump(IOBuffer& buf, const char* src) {
	for (unsigned int i = 0; src[i] && buf.size() < buf.cap(); ++i) {
		buf.push_front(src[i]);
	}
	buf.push_front('\0');
}

/** `printf` equivalent of dump/push_back. */
inline void dumpf(IOBuffer& buf, const char* fmt, ...) {
	va_list va;
	char ch, str[12];

	va_start(va, fmt);
	while ((ch = *(fmt++))) {
		if (buf.size() == buf.cap()) { break; }
		if (ch != '%')
			buf.push_front(ch);
		else {
			ch = *(fmt++);
			switch(ch) {
			case 'u':
				ui2a(va_arg(va, unsigned int), 10, str);
				dump(buf, str);
				break;
			case 'd':
				i2a(va_arg(va, int), str);
				dump(buf, str);
				break;
			case 'x':
				ui2a(va_arg(va, unsigned int), 16, str);
				dump(buf, "0x");
				dump(buf, str);
				break;
			case 'b':
				ui2a(va_arg(va, unsigned int), 2, str);
				dump(buf, "0b");
				dump(buf, str);
				break;
			case 's':
				dump(buf, va_arg(va, char*));
				break;
			case 'c':
				buf.push_front((char) va_arg(va, int));
				break;
			case '%':
				buf.push_front(ch);
				break;
			case '\0':
				return;
			}
		}
	}
	va_end(va);
	buf.push_front('\0');
}

/** String version of pop_back(); remove all characters from the buffer to given string location. */
inline void flush(IOBuffer& buf, char* str) {
	int n = buf.size();
	for (int i = 0; i < n; ++i) {
		str[i] = buf.pop_back();
	}
	str[n] = '\0';
}
