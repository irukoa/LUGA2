#ifndef LUGA2_MessageCodingInterface_CH
#define LUGA2_MessageCodingInterface_CH

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Bit ordering used when packing fields into a message.
 *
 * @details
 * With LUGA2_MSB_FIRST, packing starts at the most significant bit of the first
 * message byte and advances toward the least significant bit; each field is
 * stored most significant bit first. With LUGA2_LSB_FIRST, packing starts at
 * the least significant bit of the first message byte and advances toward the
 * most significant bit; each field is stored least significant bit first. In
 * both layouts, fields are packed consecutively in the order in which they
 * appear in the compiled format.
 *
 * @note
 * - The layout is selected independently for each encode or decode operation.
 * - Bytes are always interpreted in memory order.
 */
typedef enum {
  LUGA2_MSB_FIRST = 1,
  LUGA2_LSB_FIRST = 2
} LUGA2_EncodingLayout;

/**
 * @brief Opaque description of a compiled message format.
 *
 * @details
 * Stores the number of fields, the bit width and bit offset of each field, and
 * the total message size derived from the format string. The source format is
 * copied during compilation and retained privately so that semantic field
 * identifiers can be resolved later. Repetition groups are expanded when the
 * format is compiled, so each repeated element receives its own field index.
 *
 * @note
 * - The internal representation is hidden from callers.
 * - Instances are created by LUGA2_CompileMCIFormat and released by
 * LUGA2_FreeMCIFormat.
 * - A compiled format is immutable and may be reused for any number of
 *   messages.
 *
 * @see LUGA2_CompileMCIFormat
 * @see LUGA2_FreeMCIFormat
 */
typedef struct LUGA2_MCICompiledFormat LUGA2_MCICompiledFormat;

/**
 * @brief Releases a compiled message format.
 *
 * @details
 * Releases the private copy of the source format, the field metadata, and the
 * LUGA2_MCICompiledFormat object. The pointer referenced by
 * CompiledFormatReference is set to NULL after a successful release.
 *
 * @param[in,out] CompiledFormatReference
 *     Reference to the compiled format pointer to release.
 *
 * @note
 * - Safe to call with NULL.
 * - Safe to call when the referenced pointer is NULL.
 * - The caller must not use the released object after this call.
 */
void LUGA2_FreeMCIFormat(LUGA2_MCICompiledFormat **CompiledFormatReference);

/**
 * @brief Compiles a textual field format into a reusable description.
 *
 * @details
 * Parses Format and records the bit width and bit offset of every field. The
 * accepted grammar is:
 *
 *     Format  ::= Element ('|' Element)*
 *     Element ::= Digits ['R' '(' Format ')']
 *
 * Digits is a non-empty decimal integer. Each number is a field width in bits.
 * For example, "8|4|2R(3)" compiles to four fields of widths 8, 4, 3, and 3.
 * The syntax is exact: R is uppercase, whitespace is not allowed, and empty
 * groups are rejected. Field widths and repetition counts must be greater than
 * zero, and field widths must not exceed MaxFieldBitSize. Repetition counts,
 * repetition nesting, and the total number of expanded fields are limited by
 * compile-time values in ModuleConfiguration/MCI.cfg, which default to 64, 64,
 * and 65536 respectively. Leading zeros in a field width are accepted and do
 * not change its value. A repetition expands to Count copies of its inner
 * sequence, separated by '|'. Arithmetic overflow and allocation failure are
 * reported as errors.
 *
 * @param[in] Format
 *     NUL-terminated format string to compile. The caller's buffer is not
 *     modified and is not referenced after the call; the returned object keeps
 *     a private copy of the format for semantic field lookup.
 *
 * @param[in] MaxFieldBitSize
 *     Maximum permitted width, in bits, of any expanded field. It must leave
 *     2^MaxFieldBitSize representable in both size_t and long.
 *
 * @return
 *     Pointer to a newly allocated compiled format on success, or NULL when
 *     Format is invalid, an expansion or size overflows, or allocation fails.
 *
 * @note
 * - The returned object is owned by the caller and must be released with
 *   LUGA2_FreeMCIFormat.
 * - A field width of one bit represents values 0 and 1; an n-bit field
 *   represents values from 0 through 2^n - 1.
 * - The cost of compiling is proportional to the expanded format length, which
 *   may be much larger than the source string when repetition is used.
 *
 * @see LUGA2_FreeMCIFormat
 * @see LUGA2_GetMCIMessageBitSize
 * @see LUGA2_GetMCIMessageByteSize
 * @see LUGA2_GetMCIMessageFieldCount
 */
LUGA2_MCICompiledFormat *LUGA2_CompileMCIFormat(const char   Format[],
                                                const size_t MaxFieldBitSize);

/**
 * @brief Returns the number of meaningful bits in a message.
 *
 * @details
 * The size is the sum of the expanded field widths and excludes the padding
 * bits which are present when that sum is not a multiple of eight. It is the
 * total number of bits occupied by the fields: the bits written when encoding
 * every field and read when decoding every field. LUGA2_GetMCIMessageByteSize
 * rounds this value up to whole bytes.
 *
 * @param[in] CompiledFormat
 *     Pointer to the compiled format.
 *
 * @return
 *     Message size in bits, or 0 when CompiledFormat is NULL.
 *
 * @note
 * - A valid compiled format always contains at least one bit.
 * - The value is fixed for the lifetime of the compiled format.
 * - LUGA2_GetMCIMessageByteSize(CompiledFormat) equals
 *   (LUGA2_GetMCIMessageBitSize(CompiledFormat) + 7) / 8 for a valid format.
 *
 * @see LUGA2_GetMCIMessageByteSize
 * @see LUGA2_GetMCIMessageFieldCount
 * @see LUGA2_EncodeMCIMessage
 * @see LUGA2_DecodeMCIMessage
 */
size_t
LUGA2_GetMCIMessageBitSize(const LUGA2_MCICompiledFormat *CompiledFormat);

/**
 * @brief Returns the minimum message size required by a compiled format.
 *
 * @details
 * The size is LUGA2_GetMCIMessageBitSize rounded up to a whole number of bytes.
 * It is the smallest value that may be passed as MessageByteSize to
 * LUGA2_EncodeMCIMessage or LUGA2_DecodeMCIMessage for this format.
 *
 * @param[in] CompiledFormat
 *     Pointer to the compiled format.
 *
 * @return
 *     Minimum message size in bytes, or 0 when CompiledFormat is NULL.
 *
 * @note
 * - A valid compiled format always requires at least one byte.
 * - Larger buffers are accepted by the encode and decode operations; only the
 *   first LUGA2_GetMCIMessageByteSize bytes participate in the message.
 * - The unused high bits of the final byte are padding and are not counted by
 *   LUGA2_GetMCIMessageBitSize.
 *
 * @see LUGA2_GetMCIMessageBitSize
 * @see LUGA2_GetMCIMessageFieldCount
 * @see LUGA2_EncodeMCIMessage
 * @see LUGA2_DecodeMCIMessage
 */
size_t
LUGA2_GetMCIMessageByteSize(const LUGA2_MCICompiledFormat *CompiledFormat);

/**
 * @brief Returns the number of fields in a compiled format.
 *
 * @details
 * Counts expanded fields, so every element produced by a repetition group is
 * counted separately. The returned value is the exclusive upper bound for the
 * FieldId argument of LUGA2_EncodeMCIMessage and LUGA2_DecodeMCIMessage.
 *
 * @param[in] CompiledFormat
 *     Pointer to the compiled format.
 *
 * @return
 *     Number of fields, or 0 when CompiledFormat is NULL.
 *
 * @note
 * - A valid compiled format always contains at least one field.
 * - The value is fixed for the lifetime of the compiled format.
 *
 * @see LUGA2_EncodeMCIMessage
 * @see LUGA2_DecodeMCIMessage
 * @see LUGA2_GetMCIMessageFieldId
 */
size_t
LUGA2_GetMCIMessageFieldCount(const LUGA2_MCICompiledFormat *CompiledFormat);

/**
 * @brief Resolves a semantic field identifier to a flat field index.
 *
 * @details
 * Semantic identifiers address a field through the expanded group structure of
 * the source format, using one-based decimal components separated by periods.
 * At each format level, every plain field and every repetition copy is one
 * group, numbered from one in expanded left-to-right order. A plain field is
 * selected by its group number alone. A repetition copy is selected by its
 * group number followed by the path to a field inside its inner sequence.
 *
 * For example, "7|2R(3|5)" expands to five fields with flat indices 0 through
 * 4. The semantic identifiers are:
 *
 *     "1"   -> 0    (the field of width 7)
 *     "2.1" -> 1    (first copy of the group, first inner field)
 *     "2.2" -> 2    (first copy of the group, second inner field)
 *     "3.1" -> 3    (second copy of the group, first inner field)
 *     "3.2" -> 4    (second copy of the group, second inner field)
 *
 * Nested repetitions extend the path with one component per level. For
 * example, "2R(3R(4|5))" contains identifiers such as "1.1.1" and "1.2.2".
 *
 * @param[in] CompiledFormat
 *     Pointer to the compiled format.
 *
 * @param[in] SemanticId
 *     NUL-terminated semantic field identifier. Components must be positive
 *     decimal integers without leading zeros.
 *
 * @return
 *     Zero-based flat field index on success, or SIZE_MAX when an argument is
 *     invalid, the identifier is malformed, or no field matches the identifier.
 *
 * @note
 * - Semantic components are one-based; the returned field index is zero-based.
 * - A repeated group is not a leaf, so a field inside "2R(7)" is addressed as
 *   "1.1" or "2.1", not as "1" or "2".
 * - The lookup parses the retained source format and does not allocate. Callers
 *   that resolve the same identifier repeatedly may cache the result.
 * - A successful result is always smaller than LUGA2_GetMCIMessageFieldCount.
 *
 * @see LUGA2_GetMCIMessageFieldCount
 * @see LUGA2_EncodeMCIMessage
 * @see LUGA2_DecodeMCIMessage
 */
size_t LUGA2_GetMCIMessageFieldId(const LUGA2_MCICompiledFormat *CompiledFormat,
                                  const char                     SemanticId[]);

/**
 * @brief Returns the semantic field identifier of a flat field index.
 *
 * @details
 * This is the inverse of LUGA2_GetMCIMessageFieldId. The returned identifier
 * uses the same one-based decimal components separated by periods. At each
 * format level, every plain field and every repetition copy is one group,
 * numbered from one in expanded left-to-right order. A plain field is
 * identified by its group number alone. A repetition copy is identified by its
 * group number followed by the path to a field inside its inner sequence.
 *
 * For example, "7|2R(3|5)" expands to five fields with flat indices 0 through
 * 4. The semantic identifiers are:
 *
 *     "1"   <- 0    (the field of width 7)
 *     "2.1" <- 1    (first copy of the group, first inner field)
 *     "2.2" <- 2    (first copy of the group, second inner field)
 *     "3.1" <- 3    (second copy of the group, first inner field)
 *     "3.2" <- 4    (second copy of the group, second inner field)
 *
 * Nested repetitions extend the path with one component per level. The result
 * is canonical: source spellings such as "0002R(07)" produce "1.1" and "2.1",
 * not the original digits.
 *
 * @param[in] CompiledFormat
 *     Pointer to the compiled format.
 *
 * @param[in] FieldId
 *     Zero-based index of the field. It must be smaller than
 *     LUGA2_GetMCIMessageFieldCount(CompiledFormat).
 *
 * @return
 *     A newly allocated NUL-terminated identifier on success, or NULL when an
 *     argument is invalid, FieldId is out of range, the retained format is
 *     malformed, or allocation fails. The length of a successful result is
 *     strlen(result).
 *
 * @note
 * - The caller owns a successful result and must release it with free if the
 *   allocator was not overridden.
 * - A failed call does not allocate, so there is nothing to release.
 * - Semantic components are one-based; FieldId is zero-based.
 * - A repeated group is not a leaf, so a field inside "2R(7)" is addressed as
 *   "1.1" or "2.1", not as "1" or "2".
 * - The lookup revalidates and parses the retained source format. Callers that
 *   resolve the same field repeatedly may cache the result.
 *
 * @see LUGA2_GetMCIMessageFieldId
 * @see LUGA2_GetMCIMessageFieldCount
 */
char *
LUGA2_GetMCIMessageSemanticId(const LUGA2_MCICompiledFormat *CompiledFormat,
                              size_t                         FieldId);

/**
 * @brief Encodes one field value into a message buffer.
 *
 * @details
 * Writes Value into the bit range assigned to FieldId. The field range and
 * value are validated before any bit is written. Fields are numbered from zero
 * in expanded format order, so repeated elements have distinct identifiers.
 * Bits outside the selected field are left unchanged.
 *
 * @param[in] CompiledFormat
 *     Pointer to the compiled format.
 *
 * @param[in] MessageByteSize
 *     Number of bytes available in Message. It must be at least
 *     LUGA2_GetMCIMessageByteSize(CompiledFormat).
 *
 * @param[in,out] Message
 *     Message buffer receiving the field. The selected bits are overwritten;
 *     all other bits, including the unused padding bits of the final byte, are
 *     preserved.
 *
 * @param[in] FieldId
 *     Zero-based index of the field to encode. It must be smaller than the
 *     number of fields in CompiledFormat.
 *
 * @param[in] Encoding
 *     Bit ordering used for the field.
 *
 * @param[in] Value
 *     Unsigned value to encode. It must be smaller than 2^BitSize, where
 *     BitSize is the width of the selected field.
 *
 * @return
 *     true on success, or false when an argument is invalid, FieldId is out of
 *     range, the buffer is too small, or Value does not fit the field. In that
 *     case Message is not modified.
 *
 * @note
 * - The function writes exactly the bits of the selected field.
 * - Message must point to at least MessageByteSize writable bytes.
 * - The format is immutable, so concurrent calls that use distinct message
 *   buffers are safe.
 *
 * @see LUGA2_DecodeMCIMessage
 */
bool LUGA2_EncodeMCIMessage(const LUGA2_MCICompiledFormat *CompiledFormat,
                            size_t                         MessageByteSize,
                            uint8_t              Message[MessageByteSize],
                            size_t               FieldId,
                            LUGA2_EncodingLayout Encoding,
                            size_t               Value);

/**
 * @brief Decodes one field value from a message buffer.
 *
 * @details
 * Reads the bits assigned to FieldId and returns their unsigned value. The
 * message is not modified. Bits outside the selected field, including padding
 * bits, are ignored.
 *
 * @param[in] CompiledFormat
 *     Pointer to the compiled format.
 *
 * @param[in] MessageByteSize
 *     Number of bytes available in Message. It must be at least
 *     LUGA2_GetMCIMessageByteSize(CompiledFormat).
 *
 * @param[in] Message
 *     Message buffer containing the encoded field.
 *
 * @param[in] FieldId
 *     Zero-based index of the field to decode. It must be smaller than the
 *     number of fields in CompiledFormat.
 *
 * @param[in] Encoding
 *     Bit ordering used by the field.
 *
 * @param[out] Value
 *     Pointer receiving the decoded unsigned value. It is written only on
 *     success; otherwise it is left unchanged.
 *
 * @return
 *     true on success, or false when an argument is invalid, FieldId is out of
 *     range, the buffer is too small, or the field cannot be represented by
 *     size_t.
 *
 * @note
 * - Message must point to at least MessageByteSize readable bytes.
 * - A field wider than size_t is rejected rather than truncated.
 * - The format is immutable, so concurrent calls that use distinct message
 *   buffers are safe.
 *
 * @see LUGA2_EncodeMCIMessage
 */
bool LUGA2_DecodeMCIMessage(const LUGA2_MCICompiledFormat *CompiledFormat,
                            size_t                         MessageByteSize,
                            const uint8_t        Message[MessageByteSize],
                            size_t               FieldId,
                            LUGA2_EncodingLayout Encoding,
                            size_t              *Value);

#endif
