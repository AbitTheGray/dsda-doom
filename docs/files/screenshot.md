# Screenshots

A picture of the rendered screen, saved when the player presses the screenshot key.
The game only gathers the pixels and picks the file name; SDL2_image (PNG) or SDL (BMP) writes the file.

## Written by / read by

| | |
| --- | --- |
| Key | `input_screenshot` (default `*`), checked in `M_Responder` (`m_menu.cpp`), which calls `I_QueueScreenshot` (`SDL/i_video.cpp`) |
| Taken by | `I_HandleCapture` (`SDL/i_video.cpp`) → `M_ScreenShot` → `M_DoScreenShot` (`m_misc.cpp`) → `I_ScreenShot` (`SDL/i_sshot.cpp`) |
| Directory from | `-shotdir <dir>` (`ArgId::Shotdir`), the `screenshot_dir` setting |
| Read by | nothing in the game |

## Name and location

```
<directory>/dsda<NNNN>.png      (built with SDL2_image)
<directory>/dsda<NNNN>.bmp      (built without it)
```

The extension is fixed at build time: `.png` when `HAVE_LIBSDL2_IMAGE` is defined (CMake option `WITH_IMAGE` and SDL2_image found), else `.bmp`.

The directory is the first of these that is writable (`M_CheckWritableDir`, which tests read and write access):

1. the `-shotdir` argument;
2. the `screenshot_dir` setting (empty by default, so skipped);
3. on Windows, the configuration directory (`I_ConfigDir`); elsewhere, the current directory (`SCREENSHOT_DIR`, `.`), if writable.

If none is writable, the message `M_ScreenShot: Couldn't create screenshot` is shown.

`<NNNN>` is a counter printed with `%04d`.
It starts at 0 in each session; `M_ScreenShot` counts up from the last number it used until it finds a name that does not exist yet.
Existing screenshots are never overwritten.

## Format

| Build | File |
| --- | --- |
| With SDL2_image | PNG written by `IMG_SavePNG`. |
| Without | Windows BMP written by `SDL_SaveBMP`. |

The image is 24-bit RGB, the size of the render area (`renderW` × `renderH`, from `renderer_rect`).
The pixels come from `I_GrabScreen`: `SDL_RenderReadPixels` in the software renderer, `gld_ReadScreen` in OpenGL.
It is taken at the end of a frame (`I_FinishUpdate`, or `gld_Finish` in OpenGL), so it shows the finished frame with the HUD and any open menu.

## Limits

- The search for a free name stops at number 9999.

## Quirks

- The counter is never reset during a session. Once it has passed 9999, each screenshot tries exactly one name, the next five-digit number (`dsda10000`, `dsda10001`, ...); if that file exists, the screenshot fails and the next one tries the following number.
- A write error shows `M_ScreenShot: Error writing screenshot`.
- A sound (`Radio` in Doom II, `Tink` otherwise) plays before the file is written.
