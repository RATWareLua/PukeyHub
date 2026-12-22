#pragma once
#include <cstdint>

// Layout of the engine for the game build of 2026-12-17. The addresses are verified at start (Engine::attach);
// fields of game classes are not stored here, their offsets come from reflection.
namespace pukey::engine::layout {

inline constexpr std::uint32_t kImageSize = 0x93DE000;
inline constexpr std::uint32_t kTimestamp = 0x8ED99CFF;

inline constexpr std::uintptr_t kObjectArrayRva = 0x891BB00;
inline constexpr std::uintptr_t kNamePoolRva = 0x884DB00;
inline constexpr std::uintptr_t kProcessEventRva = 0x14CF160;

inline constexpr std::uintptr_t kNameBlocks = 0x10;

inline constexpr std::uintptr_t kObjectCount = 0x08;
inline constexpr std::uint32_t kObjectsPerChunk = 0x10000;
inline constexpr std::uintptr_t kObjectItemSize = 0x18;
inline constexpr std::uintptr_t kObjectItemPointer = 0x08;
inline constexpr std::uintptr_t kObjectItemSerial = 0x10;

inline constexpr std::uintptr_t kObjectFlags = 0x08;
inline constexpr std::uintptr_t kObjectIndex = 0x0C;
inline constexpr std::uintptr_t kObjectClass = 0x10;
inline constexpr std::uintptr_t kObjectName = 0x18;
inline constexpr std::uintptr_t kObjectOuter = 0x20;

inline constexpr std::uintptr_t kStructSuper = 0x40;
inline constexpr std::uintptr_t kStructChildren = 0x48;
inline constexpr std::uintptr_t kStructProperties = 0x50;
inline constexpr std::uintptr_t kFieldNext = 0x28;  // UField::Next
inline constexpr std::uintptr_t kFunctionParmsSize = 0xB6;
inline constexpr std::uintptr_t kClassDefaultObject = 0x118;
inline constexpr std::uintptr_t kEnumNames = 0x40;
inline constexpr std::uintptr_t kFunctionScript = 0x60;  // bytecode: TArray<uint8>

inline constexpr std::uintptr_t kTextureResource = 0x128;  // UTexture -> FTextureResource
inline constexpr std::uintptr_t kResourceRhi = 0x10;
inline constexpr std::uintptr_t kRhiNative = 0x88;  // ID3D11Texture2D and a view of it, in any order
inline constexpr std::uintptr_t kRhiNativeSecond = 0x90;

inline constexpr std::uintptr_t kPropertyClass = 0x08;
inline constexpr std::uintptr_t kFieldClassName = 0x08;
inline constexpr std::uintptr_t kPropertyNext = 0x18;
inline constexpr std::uintptr_t kPropertyName = 0x20;
inline constexpr std::uintptr_t kPropertyElementSize = 0x34;
inline constexpr std::uintptr_t kPropertyOffset = 0x44;
inline constexpr std::uintptr_t kPropertyExtra = 0x70;       // data that depends on the type
inline constexpr std::uintptr_t kPropertyExtraSecond = 0x78;
inline constexpr std::uintptr_t kMapValueOffset = 0x80;
inline constexpr std::uintptr_t kMapStride = 0x8C;
inline constexpr std::uintptr_t kMapBitsInline = 0x10;
inline constexpr std::uintptr_t kMapBitsHeap = 0x20;
inline constexpr std::uintptr_t kMapBitCount = 0x28;

}  // namespace pukey::engine::layout
