# Runtime binary formats

Serialized words are little-endian. Bounded texture, room and clip validation
happens at load time. [LDP1, JKP2 and JKP3](ASSETS.md)

| Format | Layout and validation |
| --- | --- |
| JKT1 terrain | 20 byte header with magic, room count, campaign fingerprint, material count and FNV-1a payload checksum. Then 13 planes of one u64 mask per row. [Reader](../src/resources/terrain_loader.hpp) |
| JK19 scrolling | 512 byte header. Four u32 fields for tag, original screen, layer count and payload bytes. Eight 48-byte layer records plus padding. The payload starts with RGB565 and RGBA4444 split room pages, then aligned swizzled textures. [Header](../src/render/parallax.hpp) |
| JKAD audio | 16 byte header with tag, version 1, sample rate 44100 and stereo frame count. Fixed predictor blocks. [Decoder](../src/audio/adpcm_decoder.hpp) |
| LDG1 checkpoint | 20 bytes. Tag, sequence, X/Y in pixels and FNV-1a checksum. Recognizes supported checkpoint filename pairs. [Reader](../src/storage/checkpoint.cpp) |
| JK09 Classic | 48 bytes. Tag, campaign fingerprint, sequence, X/Y in pixels, counters, award mask, reserved words and checksum. Read-only compatibility input. [Reader](../src/storage/run_statistics.hpp) |
| JK10 Classic | 68 bytes. Tag, campaign fingerprint, sequence, X/Y, velocities, charge/recovery, grounded flag, ticks/jumps/falls, best height percentage, awards, inventory and checksum. Profile selects filename; X/Y and velocities use subpixels. [Reader](../src/storage/profile_store.hpp) |
| JKC4 options | 48 bytes. Tag, sequence, two volume percentages, battery flag, Eco flag, four face-button indices, combined profile/progress/parallax field and checksum. Recognizes supported options filename pairs. [Reader](../src/storage/settings.hpp) |

A/B stores compare sequences modulo 2³². With a valid saved copy and a damaged
alternate, a successful rename archives the damaged file beside the original
name as `.damaged` before that slot is reused. An existing archive and a damaged
replacement for that same slot require manual review. With only damaged current
copies the writes stay blocked. Keep `.damaged` archives with ordinary backups.
Preserve on-disk save compatibility.

## Main Babe sidecar formats

- `JD20` contains a 256 × 256 NPC/raven atlas, a 128 × 128 dialogue font, fixed
  metadata, up to 128 quote groups and 384 bilingual offsets into a bounded text
  pool. Glyphs have one-byte codes indexing the private font. The tail has a
  256 × 64 Shoes overlay atlas and pose-relative placements.
- `JW20` packs four 256 × 256 weather groups with four frames each. Per-screen
  records reference non-overlapping rectangles for the active mask. The loader
  validates each rectangle's tile intersection count and bounds the GE batch.
- The Classic JK10 record retains its 68-byte layout. In its awards word, NPC
  one-time dialogue flags use bits 8–15, highest screen uses 16–21, and bits
  22–29 hold completion, ring, shoes, sale-intro and raven state.
- JKC4 options in `jk201-options-*.cfg` use 48 bytes, adding 12 to the
  packed profile/progress/parallax field for Spanish. The loader falls back to
  `jk20`, `jk19` and `jk14` pairs and writes the new pair independently.

### Accessible jump presets

The alternating 12-word options record uses bit 19 (0x80000) to enable dual-button jumping and bit 20 (0x100000) to select X + Circle instead of X + Square. Bit 20 requires bit 19. The saved face permutation is preserved when enabling either preset. X + Circle preserves Square interaction and Triangle statistics in classic play; X + Square assigns interaction to Circle. The campaign save layout is unchanged. Back up settings before changing compatibility-sensitive data.
