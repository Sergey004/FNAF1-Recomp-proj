# Mod Loader (v2.188)

A mod is an ordinary `.pak` (see `docs/pak_format.md`) that is merged
over the base pak **by asset name** inside `PakLoader`. No game module
knows about mods: the overlay is applied between parsing the base pak
and the first asset lookup, so `FindTexture`/`FindSound` return the
mod's version transparently.

## Folder and naming

Drop mod paks in:

```
game:\Mods\<game>_<label>.pak
```

`<game>` is the module's `Name()` (lowercase, case-insensitive when
binding), e.g. `fnaf1`, `fnaf2`, `fnaf3`, `fnaf4`, `sisterlocation`,
`fnafworld`, `furysrage`, `fis2`. The `_` separator is required, so
`fnaf4_redmoon.pak` binds to FNAF4 with the label `redmoon`. The
longest matching game name wins. At most one mod per game can be
active; up to 16 mod files are scanned.

## Selecting a mod

`ModRegistry_Scan()` runs once at startup (after the pak scan). When
more than one game pak is present, the boot selector shows a mod
sub-list under each game: **D-Pad Left/Right** cycle
`No mod` / the game's mods; **A** starts the selected game with the
chosen mod. The choice is memory-only (reboot to reset it). With a
single pak present the selector is skipped and no mod is applied —
copy the pak to a second bundle or run the selector build to use
mods.

## What a mod can do

* **Replace** an existing texture or sound by reusing its exact name
  (case-sensitive, as in the base pak). The base texture is released
  before the mod's version is uploaded.
* **Add** new textures/sounds with fresh names. New names are only
  visible if game code asks for them; adding a sound that an event
  already looks up by name is the usual way to re-skin audio.
* Use either pak version (v1: 32-byte sound entries; v2: 36-byte,
  with the `bits` word). Overlay sounds go through the same
  decoder-first playback as base-pak sounds (v2.190): a complete WAV
  or MP3 blob is decoded on first Play, and headerless PCM uses the
  pak table's rate/channels/bits.

## Safety

* A mod whose header is missing, not `FNAF`, or has implausible entry
  counts is logged (`ModRegistry: skipping ...`) and ignored. A mod
  that fails to parse at load time is skipped the same way; the base
  pak still loads.
* Mods are trusted code-free data: a `.pak` contains no executable
  code, only tables and blobs. A malformed blob degrades to a skipped
  asset, never a crash of the loader.
* The base pak is never modified on disk.

## Implementation notes

* `include/ModRegistry.h` / `src/ModRegistry.cpp` — scan, bind, and
  selection. Enumeration uses `_findfirst/_findnext` on XDK and
  `opendir/readdir` off-Xbox.
* `PakLoader::SetOverlay()` remembers the path across `Unload()`; the
  merge happens in `ApplyOverlayEager()` (read whole, upload/normalize
  immediately) or `ApplyOverlayStreaming()` (tables + name pool
  resident, blobs read lazily through a separate `FILE*`).
* Overlay entries are flagged `overlay` on `PakLoadedTexture` /
  `PakLoadedSound`, so `EnsureTextureLoaded` / `EnsureSoundLoaded`
  route to the right file. Counts are exposed via
  `GetOverlayReplacedCount()` / `GetOverlayAddedCount()`.
* Verified with a proof test linking the real `src/PakLoader.cpp`
  against synthetic paks (see `tools/offline/main_offline.cpp` header
  note) — eager and streaming overlays, replace and append, and a bad
  overlay that must not break the base load.
