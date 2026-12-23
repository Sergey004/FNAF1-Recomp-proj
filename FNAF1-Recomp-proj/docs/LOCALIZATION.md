# Localization (v2.191)

A localizer is an ordinary mod. Text lives in the pak as **text
entries** (see `docs/pak_format.md`), sounds come from the usual
`sound` kind, and the console resolves every line through
`PakText_Get` with the hardcoded English string as fallback — so a
partial translation still shows English where the mod is silent,
and deleting the mod restores the original game instantly.

The font atlas is ASCII-only (glyphs 32–126), so translated text
is rendered through a transliteration step: pure ASCII passes
through, Cyrillic is mapped letter by letter (`Ж → Zh`, `щ → shch`,
`ъ`/`ь` → `'`/nothing, `Ё → Yo`, …), and every other non-ASCII
character degrades to `?`. Translating into ASCII directly
(«What did he do?» → «Chto on sdelal?») also works and skips
transliteration entirely.

## Which strings are localizable

Only the ones drawn with `TextRenderer`. Menu titles, signs and
phone-Guy dialogue are sprite textures (see `docs/TEXT_SPRITES.md`)
and need texture replacement instead. The translatable text today:

| Name | Count | Where |
|---|---|---|
| `fnaf4_cs_NN` | 42 (`00`–`41`) | FNaF4 cutscene talk boxes, `src/FNaF4Game.cpp` `kF4CsScript` |
| `fnaf4_end_NN` | 8 (`00`–`07`) | FNaF4 ending talk boxes, `src/FNaF4Game.cpp` `kEndScript` |

`NN` is the 0-based line index, zero-padded to two digits — the
same index the hardcoded fallback uses. The English source text:

**Cutscene (`fnaf4_cs_NN`)**

```
00  What did he do this time?
01  He locked you in your room again.
02  Don't be scared. I am here with you.
03  Tomorrow is another day.
04  You know he is hiding again.
05  He won't stop until you find him.
06  Over there.
07  He left without you.
08  He knows that you hate it here.
09  You are right beside the exit. If you run, you can make it.
10  Hurry, run toward the exit.
11  Be careful.
12  Where is your plush toy? Mine is Spring Bonnie.
13  My Daddy says I have to be careful with him or I will pinch my finger.
14  He is a finger trap, he says.
15  Why are you crying? Don't you like my toy collection?
16  Aren't you the kid who always hides under the table and cries?
17  Hahaha! No one else is scared! Why are you? Stop being such a baby!
18  Are you going to the party? Everyone is going to the party.
19  Oh wait, you have to go! It's YOUR birthday! Haha!
20  You'd better watch out! I hear they come to life at night.
21  And if you die, they hide your body and never tell anyone.
22  Why do you look so worried? See you at the party! Ha ha ha!
23  NO! Don't you remember what you saw? The exit is the other way! Hurry and leave.
24  It's too late. Hurry the other way and find someone who will help! You know what will happen if he catches you!
25  You can find help if you can get past them. You have to be strong.
26  He hates you.
27  You have to get up.
28  You can get out this time, but you have to hurry.
29  Please let me out.
30  PLEASE!
31  ...please let me out....
32  Wow, your brother is kind of a baby isn't he?
33  It's hilarious.
34  Why don't we help him get a closer look! He will love it!
35  No! Please!
36  Come on guys, let's give this little man a lift. He wants to get up close and personal!
37  No! I don't want to go!
38  You heard the little man! He wants to get even closer! Ha ha ha!
39  Hey guys, I think the little man said he wants to give Fredbear a big kiss!
40  On THREE! One.... two.....
41  These are my friends.
```

**Ending (`fnaf4_end_NN`)**

```
00  Can you hear me?
01  I don't know if you can hear me.
02  ....I'm sorry.
03  You're broken.
04  We are still your friends.
05  Do you still believe that?
06  I'm still here.
07  I will put you back together.
```

## Building the mod (CTFAK)

One UTF-8 file per line. CTFAK stores a text file as one entry:
`format: "utf16le"` converts it to UTF-16LE (encoding 1), omitted
or `"utf8"` keeps it as UTF-8 (encoding 0). Keep the file free of
a trailing newline unless the newline itself is wanted — the
entry stores the file bytes verbatim, length included.

```json
{
  "game": "fnaf4",
  "label": "russian",
  "version": "1.0",
  "assets": [
    { "kind": "text",  "name": "fnaf4_cs_00", "file": "cs_00.txt" },
    { "kind": "text",  "name": "fnaf4_end_00", "file": "end_00.txt",
      "format": "utf16le" },
    { "kind": "sound", "name": "phone1", "file": "phone1_ru.wav" }
  ]
}
```

```
ctfak modpack path/to/manifest.json
```

The result lands as `game:\Mods\fnaf4_russian.pak` plus a `.json`
sidecar with the SHA-256. Pick the mod from the boot selector
(see `docs/MODS.md`); text entries merge into `PakLoader` by name,
exactly like textures and sounds, in eager and streaming modes.
A text entry in a mod that matches no game string is harmless —
it is stored and never looked up.

## Notes

- `PakText_Get` returns one static 512-byte buffer; a line
  longer than 511 bytes is truncated. Keep translations short.
- Color comes from the hardcoded fallback table
  (`Fnaf4CsLineColor` / `Fnaf4EndLineColor`) — text entries carry
  only the string, not a color.
- To localize another game, add `PakText_Get` call sites in the
  render code with a new `fnafN_*` name scheme, then build the
  mod the same way. The pak format and CTFAK kind need no change.
