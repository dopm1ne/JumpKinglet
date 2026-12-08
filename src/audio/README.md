# Audio

- [ADPCM decoder](adpcm_decoder.hpp): bounded decoding of audio blocks.
- [Read-ahead](adpcm_read_ahead.hpp) and [block queue](audio_block_queue.hpp): buffered audio data.
- [Music stream](music_stream.hpp): native music streaming and playback.

Validate headers and frame counts before decoding. Preserve buffer ownership and keep hardware output testing separate from host format tests.
