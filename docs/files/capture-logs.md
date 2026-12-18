# Encoder output logs (`*_stdout.txt`, `*_stderr.txt`)

While recording a video with `-viddump`, the game runs external encoder programs and saves whatever they print.
Each program's standard output and standard error go to their own text file.
The game does not add anything to them, so their content is whatever the encoders print (with the default settings, `ffmpeg`'s messages).

## Written by / read by

| | |
| --- | --- |
| Command-line argument | `-viddump <output file>` (`ArgId::Viddump`), read in `D_DoomMainSetup` (`d_main.cpp`) |
| Programs started by | `I_CapturePrep` (sound and video encoders) and `I_CaptureFinish` (muxer), in `i_capture.cpp` |
| Written by | `threadstdoutproc` and `threadstderrproc` (`i_capture.cpp`), one SDL thread per file |
| Read by | nothing in the game |

## How the capture works (only as far as these files need)

- `I_CapturePrep` starts two programs: the sound encoder (`cap_soundcommand`) and the video encoder (`cap_videocommand`).
- Every frame, `I_CaptureFrame` writes raw audio (4 bytes per sample frame, which the default command reads as 16-bit little-endian stereo) to the sound encoder's standard input, and raw RGB24 pixels of the rendered frame to the video encoder's.
- At exit, `I_CaptureFinish` closes both, then runs the muxer (`cap_muxcommand`) to join the two temporary files into the `-viddump` file, and deletes the temporary files (`cap_tempfile1`, `cap_tempfile2`) when `cap_remove_tempfiles` is on.

Each command is a setting; `parsecommand` replaces these codes before running it:

| Code | Replaced by |
| --- | --- |
| `%w`, `%h` | Render width and height in pixels. |
| `%s` | Sound sample rate in Hz. |
| `%r` | Frame rate (`cap_fps`, default 60). |
| `%f` | The `-viddump` file name. |
| `%%` | `%`. |

Any other `%` code makes the command "malformed": an error is logged and capture is off.

The defaults (`dsda/configuration.cpp`):

| Setting | Default |
| --- | --- |
| `cap_soundcommand` | `ffmpeg -f s16le -ar %s -ac 2 -i - -c:a libopus -y temp_a.nut` |
| `cap_videocommand` | `ffmpeg -f rawvideo -pix_fmt rgb24 -r %r -s %wx%h -i - -c:v libx264 -y temp_v.nut` |
| `cap_muxcommand` | `ffmpeg -i temp_v.nut -i temp_a.nut -r %r -c copy -y %f` |

On Linux and other non-Windows systems the command runs through `/bin/sh -c`; on Windows it is passed to `CreateProcess`.

## Names and location

Six fixed names, opened with `M_OpenFile` in text mode (`"w"`) in the current working directory, overwriting earlier files:

| File | Program | Created |
| --- | --- | --- |
| `sound_stdout.txt`, `sound_stderr.txt` | sound encoder | when capture starts |
| `video_stdout.txt`, `video_stderr.txt` | video encoder | when capture starts |
| `mux_stdout.txt`, `mux_stderr.txt` | muxer | at exit, after the encoders finished |

## Format

None of its own: each file is a copy of one stream of one program, made with `fgetc`/`fputc` until the program closes it. Both ends are opened in text mode, so on Windows line endings may be translated.
Which of the two files holds the encoder's messages depends on the program (not checked for `ffmpeg`).

## Limits

- Each command, after the codes are replaced, must fit in `PATH_MAX` bytes (`pipeinfo_t::command`); a longer one counts as malformed.

## Quirks

- If either encoder cannot be started, `I_CapturePrep` returns before any copying thread starts, so none of the files is written. If the muxer cannot be started, only the `mux_*` files are missing.
- The code comment above `parsecommand` lists `%w`, `%h`, `%s`, `%f` and `%%` but not `%r`, which the code does handle.
