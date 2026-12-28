#ifndef LUGA2_OverrideAllocators_CH
#define LUGA2_OverrideAllocators_CH

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Alignment of the blocks handed out from an overridden allocation.
 *
 * @details
 * Every block starts at an address that is a multiple of this value. It is an
 * integer constant expression, so it is usable where the compiler wants a
 * constant, as in `_Alignas(LUGA2_MemAlignment)`.
 */
#define LUGA2_MemAlignment (_Alignof(max_align_t))

/**
 * @brief Redirects LUGA2's allocations to a caller-supplied buffer.
 *
 * @details
 * While allocator override is on for the calling thread, every block LUGA2
 * allocates is carved out of the buffer registered here instead of the heap:
 * blocks are handed out one after another in ascending address order.
 *
 * -------------------------------------------------------------------------
 * STORAGE LAYOUT
 * -------------------------------------------------------------------------
 *
 * Each block is a header followed by its payload. The header records the
 * largest size the block has been asked for, so a smaller request later leaves
 * the block, and the space it occupies. The payload is rounded up to
 * LUGA2_MemAlignment, which is what keeps every block aligned.
 *
 * Blocks are classified by address, not by the current mode: a block that came
 * from the heap before the call stays a heap block while override is on, and
 * LUGA2 still reallocates and releases it as one. Growing a block that is
 * still the newest one extends it where it stands; any other growth takes a
 * fresh block above the newest one and copies the payload into it, abandoning
 * the old block in the buffer until LUGA2_AllocatorReset.
 *
 * @param[in] Ptr
 *     Start of the buffer. Must not be NULL. Blocks are written through, so
 *     Ptr must address a writable object of Size bytes.
 *
 * @param[in] Size
 *     Length of the buffer in bytes. Must be greater than 0 and greater than
 *     the padding that aligning Ptr up to LUGA2_MemAlignment costs, which is
 *     at most LUGA2_MemAlignment - 1 bytes. A rejected Ptr or Size leaves the
 *     state of the calling thread as it was.
 *
 * @return
 *     true when the buffer is registered for the calling thread, false when
 *     the call is rejected.
 *
 * @note
 * - Rejection is reported through the return value.
 * - The buffer belongs to the caller and must outlive every block handed out
 *   from it.
 * - The buffer is per thread: a call in one thread neither sees nor changes
 *   another thread's buffer, and a thread that never called
 *   LUGA2_AllocatorOverrideSet allocates from the heap. Two threads must not
 *   register the same buffer, since each would hand out blocks from its own
 *   offset into it.
 * - A block from the buffer must be reallocated and released by the thread
 *   that allocated it. Another thread does not know the region, so it would
 *   classify the pointer as a heap block and pass it to the heap allocator,
 *   which does not own it.
 * - LUGA2's release routine does not reclaim a block that came from the
 *   buffer: the space stays spent until LUGA2_AllocatorReset.
 * - A request that does not fit is refused; while override is on, nothing is
 *   served from the heap as a fallback.
 * - Calling LUGA2_AllocatorOverrideSet while a buffer is registered replaces
 *   it, and the blocks of the previous buffer are forgotten as they are by
 *   LUGA2_AllocatorReset.
 *
 * @see LUGA2_AllocatorReset
 */
bool LUGA2_AllocatorOverrideSet(const void  *Ptr,
                                const size_t Size);

/**
 * @brief Restores heap allocation and forgets the registered buffer.
 *
 * @details
 * Clears, for the calling thread, the buffer that LUGA2_AllocatorOverrideSet
 * registered. The buffer itself is left as it is and the blocks handed out
 * from it are not released: it stays the caller's, with those blocks still
 * marked inside it. After the call the release routine cannot tell a block of
 * that buffer from a heap block, so a block of the buffer must not be released
 * or reallocated once the buffer has been reset.
 *
 * @note
 * - Safe to call when no buffer is registered.
 * - Only the calling thread's state is cleared; another thread keeps its
 *   buffer and the blocks it handed out.
 * - Reset does not write to, free or otherwise touch the buffer.
 *
 * @see LUGA2_AllocatorOverrideSet
 */
void LUGA2_AllocatorReset(void);

#endif
