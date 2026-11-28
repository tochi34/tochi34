# Export DWG d'Atelier 2D

`dwg.js` + `dwg.wasm` = LibreDWG 0.13.4 (GPL-3.0-or-later, https://www.gnu.org/software/libredwg/)
compilé en WebAssembly avec le petit wrapper `conv.c`, qui crée le DWG (AutoCAD 2000)
via l'API `dwg_add_*` de LibreDWG.

```sh
# emsdk installé et activé
curl -L https://ftp.gnu.org/gnu/libredwg/libredwg-0.13.4.tar.xz | tar xJ
cd libredwg-0.13.4
emconfigure ./configure --host=wasm32 --disable-bindings --disable-python --disable-docs \
  --disable-json --enable-release --disable-shared --enable-static CFLAGS=-Os
emmake make -C src
emcc -Os -Iinclude -Isrc ../dwg-src/conv.c src/.libs/libredwg.a -o dwg.js \
  -sMODULARIZE=1 -sEXPORT_NAME=DwgModule -sEXPORTED_FUNCTIONS=_atelier_dwg \
  -sEXPORTED_RUNTIME_METHODS=FS,ccall -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=2097152 \
  -sENVIRONMENT=web,worker,node
```
