/**
 * @file stm32f1xx_utils.h
 * @author Shrey Shah
 * @brief Shared bit manipulation and register operation utilities
 * @version v1.3
 * @defgroup 01_STM32F1xx_Utilities Basic Utilities
 * @ingroup STM32F1xx
 * @details
 * Provides constant-expression helpers for constructing register fields,
 * direct register-operation macros (no status return — MMIO never returns
 * status), and checked inline helpers for staging and accessing 32-bit
 * memory-mapped registers when a pure-image transformation is needed.
 * @note @ref reg is the canonical type for register images, masks, and field
 * values throughout this module.
 * @warning Direct `UTILS_REG_*` macros perform unchecked volatile register
 * access. Callers must guarantee valid, non-`NULL` peripheral pointers.
* @note @ref reg is the canonical type for register images, masks, and field values throughout this module.
 * when you need to compose multiple field changes into one register write
 * without immediate MMIO.
 */

// Header Guards
#ifndef STM32F1XX_UTILS_H_
#define STM32F1XX_UTILS_H_

// ==================================================================================================== //
//												Includes												//
// ==================================================================================================== //
#include "cmsis_gcc.h"
#include "stm32f1xx_data_types.h"

// --- C++ Safeguards ---
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

// ==================================================================================================== //
//										LL Accessor Preservation										//
// ==================================================================================================== //
/**
 * @brief Forces an LL register accessor to persist as inlined, non-removable code
 * @def __STATIC_FORCEINLINE_LL
 * @details
 * Combines the `always_inline` and `used` GCC attributes with internal static
 * linkage so LL accessors both merge into every caller and are never discarded,
 * even when a call site's result is unused or when LTO prunes unreferenced
 * statics. The caller's optimization level governs the merged body; no separate
 * "-O0 island" exists for a single inlined function, which is why the `volatile`
 * qualification of the register memory remains the load-bearing guarantee: two
 * volatile accesses can never be removed, merged, or reordered relative to each
 * other, so ordered pair-clear sequences (`SR1` then `SR2`) and other
 * side-effecting reads survive at every optimization level. Use this instead of
 * plain @ref `__STATIC_FORCEINLINE` wherever each accessor must be auditable as
 *exactly one access plus a debuggable stepping site regardless of optimization.
 * @warning No attribute can preserve the call boundary *and* the caller's
 * optimization decisions simultaneously: if a discrete non-inlined call ever
 * becomes the requirement, switch the attribute set to
 * `__attribute__((noinline, used))` instead of weakening the access semantics.
 */
#define __STATIC_FORCEINLINE_LL	static __attribute__((always_inline, used)) inline

// ==================================================================================================== //
//											Bit Manipulation Utilities									//
// ==================================================================================================== //
/**
 * @defgroup 01_STM32F1xx_Utilities_01_Bit Bit Manipulation Utilities
 * @ingroup 01_STM32F1xx_Utilities
 * @{
 */

/**
 * @brief Shifts a raw value into a register field position
 * @def UTILS_REG_FIELD_VALUE
 * @param[in] _FieldPosition Zero-based field position in the range `0U..31U`
 * @param[in] _FieldValue Right-aligned register field value
 * @returns Positioned register field value as @ref reg
 * @note @p _FieldPosition must be in the range `0U..31U`.
 * @note @p _FieldValue must already be masked to the intended field width.
 * @warning Bits shifted beyond bit `31U` are discarded.
 */
#define UTILS_REG_FIELD_VALUE(_FieldPosition, _FieldValue)			\
	((reg) (((reg) (_FieldValue)) << ((reg_bit_pos_t) (_FieldPosition))))

/**
 * @brief Creates a contiguous field mask at a register bit position
 * @def UTILS_REG_FIELD_MASK
 * @param[in] _Pos First field bit position in the range `0U..31U`
 * @param[in] _FieldWidth Number of field bits in the range `0U..31U`
 * @returns Positioned field mask as @ref reg
 * @warning Mask bits shifted beyond bit `31U` are discarded; the result always remains 32-bit.
 * @note Use `0xFFFFFFFFUL` when all 32 register bits are required.
 * @note For example, `UTILS_REG_FIELD_MASK(4U, 3U)` produces `0x00000070UL`.
 */
#define UTILS_REG_FIELD_MASK(_Pos, _FieldWidth)						\
	UTILS_REG_FIELD_VALUE((_Pos), ((reg) ((0x01UL << ((reg_field_width_t) (_FieldWidth))) - 0x01UL)))

/**
 * @brief Packs a right-aligned field value into register position
 * @def UTILS_REG_FIELD_PACK
 * @see UTILS_REG_FIELD_VALUE
 * @see UTILS_REG_FIELD_MASK
 * @param[in] _Pos Zero-based field position in the range `0U..31U`
 * @param[in] _Val Right-aligned raw field value
 * @param[in] _FieldWidth Number of field bits in the range `0U..31U`
 * @returns Masked and positioned register field value as @ref reg
 * @warning Bits positioned beyond bit `31U` are discarded.
 */
#define UTILS_REG_FIELD_PACK(_Pos, _Val, _FieldWidth)				\
	UTILS_REG_FIELD_VALUE												\
	(															\
		((reg_bit_pos_t) (_Pos)),								\
		(((reg) (_Val)) & UTILS_REG_FIELD_MASK(0U, (_FieldWidth)))	\
	)

/**
 * @brief Creates a single-bit mask at the requested bit position
 * @def UTILS_REG_BIT_MASK
 * @see UTILS_REG_FIELD_VALUE
 * @param[in] _Pos Zero-based bit position in the range `0U..31U`
 * @returns Register mask with only bit @p _Pos set
 */
#define UTILS_REG_BIT_MASK(_Pos)									UTILS_REG_FIELD_VALUE(((reg_bit_pos_t) (_Pos)), 0x01UL)

/**
 * @brief Calculates a zero-based peripheral index from address spacing
 * @def UTILS_BIT_POS
 * @param[in] _Instance Target peripheral address or pointer
 * @param[in] _BaseInstance First peripheral address or pointer in the same family
 * @param[in] _InstanceSpacing Byte spacing between consecutive peripheral instances
 * @returns Zero-based peripheral index relative to @p _BaseInstance
 * @pre @p _Instance and @p _BaseInstance belong to the same equally spaced peripheral family.
 * @pre @p _InstanceSpacing is non-zero and matches the hardware memory-map spacing.
 * @warning Misaligned addresses or incorrect spacing produce an invalid index.
 * @note Constant operands allow the compiler to evaluate the expression at compile time.
 */
#define UTILS_BIT_POS(_Instance, _BaseInstance, _InstanceSpacing)		\
	((reg_bit_pos_t) ((((uintptr_t) (_Instance)) - ((uintptr_t) (_BaseInstance))) / ((uintptr_t) (_InstanceSpacing))))

/** @} */ // 01_STM32F1xx_Utilities_01_Bit

/**
 * @defgroup 01_STM32F1xx_Utilities_02_UTILS_REG Macros — Direct Register Access (no status)
 * @ingroup 01_STM32F1xx_Utilities
 * @brief Unchecked direct register-access macros — no status return.
 * @details These macros access compatible 32-bit memory-mapped registers
 * without status handling. Register-pointer arguments must be valid and
 * non-`NULL`. Use when a status return is unnecessary overhead.
 * @{
 */

/**
 * @brief Gets a peripheral register's writable `.REG` member address
 * @def UTILS_REG_REG
 * @param[in] _Peripheral Peripheral instance pointer
 * @param[in] _Register Register member token inside the peripheral register map
 * @returns Pointer to the selected `.REG` member
 * @note This macro exists because C cannot pass a struct member token to a
 * generic static inline function without first forming the member address.
 * @pre @p _Peripheral points to a register map where @p _Register exposes `.REG`.
 */
#define UTILS_REG_REG(_Peripheral, _Register)						(&((_Peripheral)->_Register.REG))

/**
 * @brief Reads a complete register image
 * @def UTILS_REG_READ
 * @param[in] _Register Pointer to a readable memory-mapped register
 * @param[out] _RegisterImage Destination register image
 * @returns Assigned register image
 * @note @p _RegisterImage is evaluated as an assignable expression.
 * @warning No null-pointer validation is performed.
 */
#define UTILS_REG_READ(_Register, _RegisterImage)					((_RegisterImage) = *(_Register))

/**
 * @brief Writes a complete register image
 * @def UTILS_REG_WRITE
 * @param[in,out] _Register Pointer to a writable memory-mapped register
 * @param[in] _RegisterImage Complete register image to write
 * @returns Assigned register image
 */
#define UTILS_REG_WRITE(_Register, _RegisterImage)				(*(_Register) = (_RegisterImage))

/**
 * @brief Sets selected register bits
 * @def UTILS_REG_SET
 * @param[in,out] _Register Pointer to a writable memory-mapped register
 * @param[in] _BitMask Register bit mask to set
 * @returns Updated register image
 */
#define UTILS_REG_SET(_Register, _BitMask)						(*(_Register) |= (_BitMask))

/**
 * @brief Clears selected register bits
 * @def UTILS_REG_CLEAR
 * @param[in,out] _Register Pointer to a writable memory-mapped register
 * @param[in] _BitMask Register bit mask to clear
 * @returns Updated register image
 */
#define UTILS_REG_CLEAR(_Register, _BitMask)					(*(_Register) &= ~(_BitMask))

/**
 * @brief Toggles selected register bits
 * @def UTILS_REG_TOGGLE
 * @param[in,out] _Register Pointer to a writable memory-mapped register
 * @param[in] _BitMask Register bit mask to toggle
 * @returns Updated register image
 */
#define UTILS_REG_TOGGLE(_Register, _BitMask)					(*(_Register) ^= (_BitMask))

/**
 * @brief Replaces selected bits in a register
 * @def UTILS_REG_MODIFY
 * @param[in,out] _Register Pointer to a writable memory-mapped register
 * @param[in] _PositionedFieldMask Positioned register field mask
 * @param[in] _PositionedFieldValue Positioned register field value
 * @returns Updated register image
 * @note Bits in @p _PositionedFieldValue outside @p _PositionedFieldMask are ignored.
 */
#define UTILS_REG_MODIFY(_Register, _PositionedFieldMask, _PositionedFieldValue)			\
	(*(_Register) = (*(_Register) & ~(_PositionedFieldMask)) |							\
		((_PositionedFieldValue) & (_PositionedFieldMask)))

/**
 * @brief Writes a register image only when its staged image differs from current
 * @param[in,out] pRegister Pointer to the writable memory-mapped register
 * @param[in] currentRegisterImage Previously captured image of @p pRegister
 * @param[in] stagedRegisterImage Complete register image requested by the caller
 * @returns void (always successful; no-write when images are equal)
 * @note This macro avoids unnecessary register side effects and bus traffic
 * when the staged image is identical to the current hardware state.
 * The caller is responsible for ensuring @p currentRegisterImage is a valid
 * snapshot of @p pRegister prior to this call.
 */
#define UTILS_REG_WRITE_IF_CHANGED(_Register, _CurrentImage, _StagedImage)			\
	do {																	\
		if ((_CurrentImage) != (_StagedImage)) {						\
			*(_Register) = (_StagedImage);							\
		}																\
	} while (0)

/** @} */ // 01_STM32F1xx_Utilities_02_UTILS_REG

// ==================================================================================================== //
//											Register Operations Utilities								//
// ==================================================================================================== //

/**
 * @defgroup 01_STM32F1xx_Utilities_04_RegisterOps Register Operations Utilities
 * @ingroup 01_STM32F1xx_Utilities
 * @brief Checked helpers for staging and accessing 32-bit registers
 * @{
 *
 * These inline helpers transform caller-owned `reg` images with **no volatile I/O**.
 * They are used to compose multi-field changes into one dirty write, or to
 * extract/Stage fields in a type-safe way before the final MMIO commit.
 * All validation is the caller's responsibility; these functions never touch
 * hardware.
 */

/**
 * @brief Replaces a positioned field in a register image
 * @param[in] registerImage Register image before field replacement
 * @param[in] positionedFieldMask Register-positioned field mask
 * @param[in] positionedFieldValue Register-positioned replacement value
 * @returns Updated register image as @ref reg
 * @note Bits in @p positionedFieldValue outside @p positionedFieldMask are ignored.
 */

/** @} */ // 01_STM32F1xx_Utilities_04_RegisterOps

// --- C++ Safeguards ---
#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* STM32F1XX_UTILS_H_ */