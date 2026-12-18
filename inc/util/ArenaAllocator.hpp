#pragma once

#include <iostream>
#include <cstdint>
#include <new> // Required for placement new
#include <memory> // Required for std::align
#include <cstddef>
#include <utility>
#include <cstring>
#include <stdexcept>

// some ideas for arena allocator:
//1. allow the the buffer to grow if we need more memory. Maybe it doesn't grow to the exact size needed, but rather we grow it to accommodate whatever is it we are allocating plus maybe 10 to 20 percent of its size
// (as long as its in alignment
//  that's another thing, we need to enforce strict alignment. 

// basically, uint8_t represents a single byte, hence, there is no weird roudning problems, so it is exactly one byte. 
namespace Aero::RT::Utils {
	class ArenaAllocator {
	private:
        // block of memory allocated
		uint8_t* buffer;
        // total capacity
		size_t capacity;
        // mem offset
		size_t offset;
	public:
        ArenaAllocator(size_t size) : capacity(size), offset(0) {
            buffer = new uint8_t[size];
        }

	    ArenaAllocator(const ArenaAllocator& other)
    : capacity(other.capacity),
      offset(other.offset)
        {
            buffer = new uint8_t[capacity];

            std::memcpy(buffer, other.buffer, offset);
        }

	    ArenaAllocator& operator=(const ArenaAllocator& other) {
            if (this == &other)
                return *this;

            uint8_t* newBuffer = new uint8_t[other.capacity];

            std::memcpy(newBuffer, other.buffer, other.offset);

            delete[] buffer;

            buffer = newBuffer;
            capacity = other.capacity;
            offset = other.offset;

            return *this;
        }

        ~ArenaAllocator() {
            release();
        }

        // this function ONLY hands out raw byte memory chunks
        void* allocate_explicit(size_t size, size_t alignment = alignof(std::max_align_t)) {
            if (offset > capacity) {
                return nullptr;
            }

            size_t remaining_space = capacity - offset;

            void* ptr = buffer + offset;
            if (!std::align(alignment, size, ptr, remaining_space)) {
                return nullptr;
            }

            offset = (static_cast<uint8_t*>(ptr) - buffer) + size;
            return ptr;
        }

        void reset() {
            offset = 0; // clear everything instantly
        }

	    void release() {
            delete[] buffer;

            buffer = nullptr;
            capacity = 0;
            offset = 0;
        }

        // custom template function to construct objects directly in the arena
        template <typename T, typename... Args>
        T* allocate(Args&&... args) {
            void* rawMem = allocate_explicit(sizeof(T), alignof(T));
            if (!rawMem) {
                throw std::bad_alloc();
            }

            // construct the object in place and forward arguments
            return new (rawMem) T(std::forward<Args>(args)...);
        }
	};
}