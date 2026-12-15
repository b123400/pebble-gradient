# gradient

What colour is it now?
This watch face has no numbers and no hands. The whole screen is one colour, somewhere between a start colour at 00:00 and an end colour at 23:59. It moves a tiny bit every minute, so you have to guess the time from the colour.

![Default colours, basalt](screenshots/basalt/1.png)
![Orange to indigo with border, chalk](screenshots/chalk/2.png)
![Mint to pink with border, emery](screenshots/emery/4.png)
![Lime to sky blue, gabbro](screenshots/gabbro/5.png)
![Default on monochrome, diorite](screenshots/diorite/1.png)

More in [`screenshots/`](screenshots), five per platform.

## Building & running

```sh
pebble build                          # build for all targetPlatforms
pebble install --emulator emery       # install on the emery emulator
pebble install --phone <ip>           # install to a paired phone
```

## Target platforms

`targetPlatforms` in `package.json` controls which watches you build for. The
modern Pebble hardware is **emery** (Pebble Time 2), **gabbro** (Pebble Round
2), and **flint** (Pebble 2 Duo); the original Pebble platforms (aplite,
basalt, chalk, diorite) are included by default for backwards compatibility.

## Project layout

```
src/c/           C source for the watchapp
src/pkjs/        PebbleKit JS (phone-side) source, if any
worker_src/c/    Background worker source, if any
resources/       Images, fonts, and other bundled resources
package.json     Project metadata (UUID, platforms, resources, message keys)
wscript          Build rules — usually no need to edit
```

By default this project is configured as a watchapp. To make it a watchface,
set `pebble.watchapp.watchface` to `true` in `package.json`.

## Documentation

Full SDK docs, tutorials, and API reference: <https://developer.repebble.com>
