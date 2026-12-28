# ytm-core-cpp

Portable **C++98** core of RetroYTM Native (a music client) and RetroTube (a video client) for the Nokia 808 (Symbian Belle). No Symbian headers, no platform code: it builds with plain `g++ -std=gnu++98` and with the old GCC (GCCE) used for S60 3rd Edition.

Unofficial hobby code for personal use. Not made or endorsed by YouTube; the service can change and break it.

## Modules (`core/`)

| File | What |
|---|---|
| `ytstr.h` | `yt::Str` and `yt::Vec<T>`. With `-DYT_OWN_CONTAINERS` they are tiny own classes (the STL does not compile with the S60 3.2 SDK + GCCE); otherwise they wrap `std::string` / `std::vector`. |
| `json.*` | Small JSON parser and writer on those containers. |
| `ytm.*`, `ytm_masks.h` | Request builders and response parsers for the YouTube Music web API: search, home/explore feeds, albums, playlists, radio, player (streaming URL / HLS), region and language, and cookie auth header. Takes bytes in, gives structs out; you do the HTTPS. |
| `ytv.*` | Request builders and parsers for the YouTube video web API: home/browse feeds, search (with filters, including this week's most watched), suggestions, watch page and comments, channels, playlists, player formats and stream choice. Builds on `ytm.*` and `json.*`. |
| `vmap.*` | Finds the music video of a song: reads the song/video pair and its segment map from a `NextAvRequest` answer, converts a position in the song to the same moment in the video and back, and picks a match by title and artist from a video search when no pair is given. |
| `lsearch.*` | Search in a list kept on the device: every word of the query must appear in the title or channel, in any order. Case and most Latin accents are ignored, and Greek and Cyrillic case too. Works on UTF-16 text and needs no other file. |
| `mp4.*` | Turns fragmented MP4 (DASH video and audio) into one progressive MP4 the phone can play, and plans time windows so playback can start before the whole file is read. |
| `hls.*` | HLS playlist parser for packed-AAC streams. |
| `id3.*` | ID3 tag reader and stripper (HLS segments carry ID3 that breaks the Symbian decoder). |
| `translit.*` | Romanises Indic scripts (8 ISCII-ordered blocks, e.g. Telugu, Tamil, Kannada) for fonts that lack glyphs. |

## Tests

```
sh tests/run.sh                          # std containers
YT_FLAGS=-DYT_OWN_CONTAINERS sh tests/run.sh   # own containers (as on the phone)
```

Both modes: 670 checks, 0 failed (hls 53, id3 60, json 48, lsearch 28, mp4 109, translit 18, vmap 28, ytm 235, ytv 91). `tests/mp4_check.sh` also joins small ffmpeg-made test files and checks that the frames match. Known failure: with ffmpeg 9.0.2 that script reports a difference in the last of 174 audio frames of the joined file (all video frames match), so `run.sh` ends with an error there. The cause has not been looked into; `mp4.*` itself is unchanged since 0.2.0. The tests use synthetic data only (the ytm and ytv tests parse hand-written JSON shaped like real responses; the cookie test uses a fake `SAPISID=abc`). Parser tests against captured responses live in the RetroTube repository.

## Tools (`tools/`)

`mp4join.cpp` and `mp4window.cpp` are small PC command-line wrappers around `mp4.*`, used by the tests.

## Status

Used by RetroYTM Native 0.2.45 and RetroTube 0.5.10, both **verified on a real Nokia 808** inside those apps (RetroYTM: search, feeds, streaming, local playback, finding a song's music video; RetroTube: feeds, search, playback and downloads, tested up to 0.5.10). The core itself is only unit-tested on a PC; the HTTPS side lives in [retrotls-s60](https://github.com/RetroSym/retrotls-s60). Not tested on other phones.

## Use

Add `core/` to your include path, include the headers you need, and link the matching `.cpp` files (`ytm.cpp` needs `json.cpp`; `ytv.cpp` needs `ytm.cpp` and `json.cpp`; `mp4.cpp` and `vmap.cpp` need `json.cpp`; `lsearch.cpp` needs nothing). See `tests/` for examples of every call.

## Credits

Request shapes follow the desktop client [ytm-rs](https://github.com/grapedjuice/ytm-rs) (behaviour only, no code copied). MIT licensed, see `LICENSE`.

## Credit

If you build on this, a link back to this repository is appreciated.
