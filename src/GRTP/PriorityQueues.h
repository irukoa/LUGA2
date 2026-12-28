#ifndef LUGA2_PriorityQueues_H
#define LUGA2_PriorityQueues_H

#include <stdbool.h>
#include <stddef.h>

typedef struct LUGA2_IndexedMinBinaryHeap LUGA2_IndexedMinBinaryHeap;

void LUGA2_FreeIndexedMinBinaryHeap(
    LUGA2_IndexedMinBinaryHeap **HeapInstanceReference);

LUGA2_IndexedMinBinaryHeap *
LUGA2_NewIndexedMinBinaryHeap(const size_t Capacity);

void LUGA2_IndexedMinBinaryHeapInitialize(
    LUGA2_IndexedMinBinaryHeap *HeapInstance);

bool LUGA2_IndexedMinBinaryHeapIsEmpty(
    const LUGA2_IndexedMinBinaryHeap *HeapInstance);

bool LUGA2_IndexedMinBinaryHeapContains(
    const LUGA2_IndexedMinBinaryHeap *HeapInstance,
    const size_t                      Element);

bool LUGA2_IndexedMinBinaryHeapDecreaseKey(
    LUGA2_IndexedMinBinaryHeap *HeapInstance,
    const size_t                Element,
    const double                NewPriority);

bool LUGA2_IndexedMinBinaryHeapExtractMinimum(
    LUGA2_IndexedMinBinaryHeap *HeapInstance,
    size_t                     *Element,
    double                     *Priority);

bool LUGA2_IndexedMinBinaryHeapPeekMinimum(
    LUGA2_IndexedMinBinaryHeap *HeapInstance,
    size_t                     *Element,
    double                     *Priority);

#endif
