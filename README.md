# xteink-clock

Low-power clock firmware for the Xteink X4, built on the [FreeInk SDK](https://github.com/Free-Ink/freeink-sdk).

Status: skeleton only. Requirements are tracked in Linear.

## Build

```sh
git submodule update --init
pio run              # build
pio run -t upload    # flash over USB
pio device monitor
```

## Before the first flash

Flashing replaces the installed firmware. Back up the whole 16 MB flash first:

```sh
esptool.py --chip esp32c3 read_flash 0x0 0x1000000 x4-backup.bin
```

## License

[MIT](LICENSE)
