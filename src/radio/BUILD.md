# Building the radio ELFs (optional)

`vi-patch.elf` embeds two radio payloads. They are committed as ready headers in `src/`, so a normal `make` needs nothing else:

| Header | ELF | Size | FNV-1a 32 |
|---|---|---|---|
| `vi_radio_elf.h` | `vi-radio.elf` (player: playlist, decoders, speaker service) | 559,144 B | `867b40d9` |
| `radiocustom_elf.h` | `radiocustom.elf` (Custom station) | 145,216 B | `cfc4edac` |

`python3 fnv.py --header vi_radio_elf.h radiocustom_elf.h` prints these numbers; the payload log shows the same value when it starts the player.

Rebuilding them yourself:
- `radio/custom/`: `build.sh` (PS5 payload SDK + nasm) -> `radio/custom/radiocustom.elf`.
- `radio/player/` + `radio/svc/`: built inside an OnionHEN source tree (CMake + ninja; it links the OnionHEN process / platform /
  ELF-loader libraries). Put `vi-radio.elf` at `src/radio/vi-radio.elf`.
- then `make radio` regenerates the two headers, and `make` builds `vi-patch.elf`.

Decoders in `radio/third_party/`: dr_flac / dr_mp3 / dr_wav (public domain or MIT-0) and stb_vorbis (public domain or MIT).

## Player station bindings

The player source accepts optional station bindings in `/data/vi-patch/radio/radio.txt`. Use the exact folder names, including case and spaces.

```ini
station.0xfd094486=Station A
station.0x3844b720=Station B
```

Put music directly inside `/data/vi-patch/radio/Station A/` and `/data/vi-patch/radio/Station B/`. The player also scans subfolders under `radio/` on USB drives. Use distinct names across sources to keep the playlists separate. Restart the player after changing the settings.

With explicit bindings, an empty or missing folder leaves its station unbound. Duplicate folder assignments leave both stations unbound. With both settings absent, the player uses the first two nonempty subfolders it discovers. The player logs its bindings in `/data/vi-patch/radio/radio.log`.

These settings are for a rebuilt player. The bundled ELF still exposes one Custom wheel entry. A source-level game integration would register the entries and pass the selected station ID to the player.
