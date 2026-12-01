# stb_vorbis

Ogg Vorbis decoder used by the SDL3 platform to play the GOG/Steam soundtrack
(`music/TrackNN.ogg`) in place of CD audio.

- Version: stb_vorbis v1.25
- Upstream: https://github.com/nothings/stb
- Commit: 6b5799bae8a1fe3792691ef4b72ae26434c3e799
- License: public domain or MIT, at your choice (see LICENSE.txt and the end of stb_vorbis.c)

`stb_vorbis.c` is unmodified. Users include it with `STB_VORBIS_HEADER_ONLY` defined
to get the declarations; the library target compiles the implementation.
