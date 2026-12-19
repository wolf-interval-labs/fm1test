# fm1test

Learning to write M-VAVE FM-1 firmware, starting from one saw wave. Built on
[fm1-base](https://github.com/charlesvestal/fm1-base). No FM-1 needed yet.

## Set up (once)

    sudo apt install build-essential git python3-pil
    make setup

## Test it

    make test

This builds the app for your computer, presses some keys, and writes to `out/`:
`saw.wav`, `scale.wav`, `idle.png` and `playing.png`. The build prints some warnings from fm1-base's own files; they
are harmless. A line starting with `FAIL` is not.

## Play it

This needs Emscripten, which compiles C for the browser. Mint's own package is too old, so use the official installer
(once):

    git clone https://github.com/emscripten-core/emsdk ~/emsdk
    ~/emsdk/emsdk install 6.0.10
    ~/emsdk/emsdk activate 6.0.10

Then, in each new terminal:

    source ~/emsdk/emsdk_env.sh
    make play

Open http://localhost:8000 and press **Switch on**. On your keyboard, Q to I and A to K are the white keys, the
number row is the black keys, and T is middle C.

## Where things are

| File | What |
| --- | --- |
| `app/app.c` | The synth: sound, keys, screen. Start with `osc()` |
| `app/app.h` | Settings, and the functions fm1-base calls |
| `app/tests/saw.txt` | The script `make test` plays |
| `app/fm1.toml` | Build settings |
| `base/` | fm1-base. `base/include/plat.h` lists everything an app can use |

`app.c` and `app.h` started from fm1-base's template, so they are MPL-2.0.
