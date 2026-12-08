# Resource pipeline and engine formats

Main Babe runtime resources are prepared offline from authorized local inputs and are not included in the engine source. The runtime uses campaign slot 4 and its sidecars. See [build instructions](BUILD.md) and [binary formats](FORMATS.md).

The following authoring reference describes supported resource formats. Keep the on-disk contracts compatible.

## Campaign manifest — schema 2

Paths are relative to the manifest unless absolute. Order rooms from top to bottom. The following example uses arbitrary authored filenames and dialogue, not original game content.

```json
{
  "version": 2,
  "title": "TORRE DE PRUEBA",
  "spawn": [80, 320],
  "atlas": "personaje.png",
  "animations": {
    "idle": {"frames": [[0, 30]], "loop": true},
    "walk": {"frames": [[1, 6], [2, 4]], "loop": true},
    "charge": {"frames": [[3, 8], [4, 12]], "loop": false},
    "rise": {"frames": [[5, 8]], "loop": false},
    "fall": {"frames": [[6, 8]], "loop": false},
    "recover": {"frames": [[7, 10]], "loop": false}
  },
  "sounds": {"jump": "salto.wav", "land": "aterrizaje.wav"},
  "physics": {"gravity": 108, "chargeFrames": 36},
  "dialogues": "dialogos.xml",
  "rooms": [{
    "background": "fondo.png",
    "midground": "capa-media.png",
    "foreground": "primer-plano.png",
    "collision": "sala.txt",
    "npcs": [{"x": 104, "y": 344, "cell": 8, "dialogue": "guarda"}]
  }]
}
```

```xml
<dialogues>
  <dialogue id="guarda"><line>Hola, viajero!</line><line>Sube por la torre.</line></dialogue>
</dialogues>
```

- **Images:** Non-interlaced 8-bit RGB/RGBA PNG or 1/2/4/8-bit indexed PNG; 24/32-bit uncompressed TGA, including .tga.gz. A 128 × 128 atlas contains 16 cells of 32 × 32, starting at the upper-left corner. Alternatively, atlas may be a list of up to 16 individual 32 × 32 images, with null for unused cells. Animation steps specify cell index and duration in ticks, with 1–16 steps per clip.
- **Rooms:** 1–64 rooms. Background, middle and foreground layers are 480 × 360. Middle and foreground layers and NPCs are optional. The compiler merges the background and middle layer; foreground alpha is preserved and drawn over the player and NPCs. Each solid collision mask contains 45 rows of 60 '#' or '.' characters for 8 × 8 cells. The spawn is the player's upper-left corner in global pixels and must have support. Connect scenes at their vertical edges.
- **NPCs and dialogue:** Up to four NPCs per room. Coordinates x,y identify the horizontal center and feet in local pixels; cell selects the shared atlas and dialogue references an XML identifier. Each dialogue contains 1–3 lines of up to 27 characters. Titles allow up to 23. Text is converted to uppercase and accepts ASCII A–Z, digits, spaces and .,!?:-. Square interaction uses a maximum range of 28 horizontal and 24 vertical pixels.
- **Audio:** Two event effects (jump and landing), in 16-bit mono or stereo PCM WAV up to 192 kHz. The compiler converts to mono 44.1 kHz and accepts up to 4,096 output samples per effect (about 93 ms). Playback uses the native PCM channel.
- **Physics:** Integer integration uses 256 subpixels per pixel and nominal 60 Hz ticks. The physics object supports partial overrides. Default values, in binary order: walk=512, gravity=108, terminal=3840, hardLanding=3584, recovery=12, chargeFrames=36, jumpX=640, chargeX=12, jumpY=1024, chargeY=56, rebound=192. Jump impulse is jumpY + chargeY × charge upward and jumpX + chargeX × charge in the selected horizontal direction. Recovery and charge are in ticks; rebound is divided by 256. Velocities and impulses are bounded to 8,192 units per tick; landing threshold must not exceed terminal velocity; charge/recovery are bounded to 600 ticks. Schema 2 collision is solid.

## Authorized XNB conversion

```sh
python3 tools/pack_assets.py manifest.json campaign.pack --xnbcli /path/to/xnbcli
python3 tools/convert_xnb_texture.py image.xnb image.png
```

An image field ending in .xnb can invoke a local XNBCLI installation with its unpack input output command. The packer consumes the resulting PNG in a temporary directory. XNBCLI is an external GPL/LGPL tool; it is not bundled with the EBOOT or installed by the engine. The alternative workflow accepts PNG and WAV exported manually with TConvert or MonoGame tools. Nexile documents that TConvert has no CLI. The built-in RGBA8 reader accepts uncompressed Windows v5 XNB and also exports TGA. The adapter test uses a simulated executable.

[XNBCLI](https://github.com/LeonBlade/xnbcli) · [MonoGame](https://github.com/MonoGame/MonoGame) · [Nexile tools](https://teamnexile.github.io/jk-workshop-docs/tools/alternatives/) · [TConvert](https://teamnexile.github.io/jk-workshop-docs/tools/alternatives/tconvert/)

## Binary pack — JKP2

Little-endian. The header contains JKP2 followed by three u32 fields (room count and spawn X/Y). Next are six 68-byte clips (u16 count, u16 loop, and 16 u16 cell/duration pairs), two 8,192-byte PCM blocks, a 32,768-byte swizzled RGBA4444 atlas and 45 u64 masks per room. The extension contains a 24-byte NUL-terminated ASCII title, 11 i32 physics parameters in the order above and a 372-byte record per room. Each record contains a u32 foreground flag and four 92-byte NPC records (u16 x/y, u8 cell and line count, reserved zero u16, and three 28-byte NUL-terminated strings). An NPC with zero lines is inactive.

Next come RGB565 backgrounds and present RGBA4444 foregrounds in room order. Each swizzled image occupies 384 KiB and contains 512 × 256 followed by 512 × 128. The PSP reader validates sizes, fields and ranges without parsing JSON, XML or PNG at runtime. The cache retains two backgrounds (768 KiB) and reserves 384 KiB for foregrounds only in campaigns that use them. Buffers are reused after GE synchronization. LDP1 uses the corresponding base header and omits the extension and foreground layers.

## Binary pack — JKP3

A manifest with "version": 3 retains the preceding fields and uses an atlas object with source, size: [width, height] and frames. Each frame has rect: [x, y, width, height] and optional pivot: [px, py] relative to the crop (default horizontal center and bottom edge). Sheets of 832 × 384 and other sizes up to 2048 × 2048 are accepted. Up to 64 crops are packed into 256 × 256 without scaling; out-of-bounds crops and sets that do not fit are rejected. PNG and TGA are accepted directly. The built-in reader accepts uncompressed Windows v5 RGBA8 XNB when XNBCLI is not specified.

Add animations.land with loop: false and optionally sounds.fall as WAV. The land clip plays after a soft landing while the character remains still; hard impacts use recover. Each room may declare up to four scenery entries with pivot x,y, first frame, consecutive count and ticks per frame. The two diagonal slope symbols occupy an 8 × 8 tile and define one-way 45° surfaces checked beneath the player's center. Place the spawn on solid ground or the boundary floor.

The binary contains seven clips and three PCM blocks in jump, landing and fall order. The swizzled RGBA8888 atlas occupies 262,144 bytes. Next are 64 12-byte crop records (u16 u,v,width,height,pivotX,pivotY), three u64 mask tables (solid and both slope directions) and the JKP2 extension. Before the backgrounds are four 10-byte scenery records per room (u16 x,y,first,count,ticks); count=0 marks an empty record. Nearest-neighbor sampling, RGB565 framebuffers, two cached backgrounds and an optional foreground are retained. Commercial files remain outside public packages.
