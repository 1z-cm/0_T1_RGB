#include "include.h"

typedef UINT16 heap_t;
/**
 * minheap
 * A complete binary tree which satisfies the heap ordering property
 * the value of each node is greater than or equal to the value of its parent,
 * with the minimum-value element at the root.
 *
 * heap[i]'s parent:   heap[(i-1)/2]
 * heap[i]'s children: heap[2i+1], heap[2i+2]
 */
size_t MinHeapInsert(heap_t *heap, size_t heap_size, heap_t x) {
    int p = heap_size;
    //put x to heap[p], and compare with parents
    for (; (p != 0) && (heap[(p - 1) / 2] > x); p = (p - 1) / 2) {
        heap[p] = heap[(p - 1) / 2];
    }
    heap[p] = x;
    return heap_size + 1;
}

heap_t MinHeapReplace(heap_t *heap, size_t heap_size, heap_t x) {
    heap_t top = heap[0];
    int p = 0;

    for (; p < heap_size; ) {
        if ((2 * p + 1 < heap_size) && (x > heap[2 * p + 1])) {
            if ((2 * p + 2 < heap_size) && (heap[2 * p + 1] > heap[2 * p + 2])) {
                // minimum is right_child
                heap[p] = heap[2 * p + 2];
                p = 2 * p + 2;
            } else {
                // minimum is left_child
                heap[p] = heap[2 * p + 1];
                p = 2 * p + 1;
            }
        } else if ((2 * p + 2 < heap_size) && (x > heap[2 * p + 2])) {
            // minimum is right_child
                heap[p] = heap[2 * p + 2];
	            p = 2 * p + 2;
        } else {
            // minimum is x
            break;
        }
    }
    heap[p] = x;
    return top;
}

// eof
