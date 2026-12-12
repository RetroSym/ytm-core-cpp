# ytm-core-cpp

Portable **C++98** core of RetroYTM Native, a music client for the Nokia 808 (Symbian Belle). No Symbian headers, no platform code: it builds with plain `g++ -std=gnu++98` and with the old GCC (GCCE) used for S60 3rd Edition.

Unofficial hobby code for personal use. Not made or endorsed by the music service; the service can change and break it.

## Modules (`core/`)

| File | What |
|---|---|
| `ytstr.h` | `yt::Str` and `yt::Vec<T>`. With `-DYT_OWN_CONTAINERS` they are tiny own classes (the STL does not compile with the S60 3.2 SDK + GCCE); otherwise they wrap `std::string` / `std::vector`. |
| `json.*` | Small JSON parser and writer on those containers. |
| `ytm.*`, `ytm_masks.h` | Request builders and response parsers for the YouTube Music web API: search, home/explore feeds, albums, playlists, radio, player (streaming URL / HLS) and cookie auth header. Takes bytes in, gives structs out; you do the HTTPS. |
| `hls.*` | HLS playlist parser for packed-AAC streams. |
| `id3.*` | ID3 tag reader and stripper (HLS segments carry ID3 that breaks the Symbian decoder). |
| `translit.*` | Romanises Indic scripts (Telugu, Tamil, Kannada, Malayalam, Bengali, Gujarati, Punjabi, Hindi) for fonts that lack glyphs. |

## Tests

```
sh tests/run.sh                          # std containers
YT_FLAGS=-DYT_OWN_CONTAINERS sh tests/run.sh   # own containers (as on the phone)
```

Both modes: 373 checks, 0 failed (hls 53, id3 60, json 48, translit 18, ytm 194). The tests use synthetic data only (the ytm tests parse hand-written JSON shaped like real responses; the cookie test uses a fake `SAPISID=abc`).

## Status

Used by RetroYTM Native 0.2.3, **verified on a real Nokia 808** inside that app (search, feeds, streaming, local playback). The core itself is only unit-tested on a PC; the HTTPS side lives in [retrotls-s60](https://github.com/manojanasuri16/retrotls-s60). Not tested on other phones.

## Use

Add `core/` to your include path, include the headers you need, and link the matching `.cpp` files (`ytm.cpp` needs `json.cpp`). See `tests/` for examples of every call.

## Credits

Request shapes follow the desktop client [ytm-rs](https://github.com/grapedjuice/ytm-rs) (behaviour only, no code copied). MIT licensed, see `LICENSE`.
