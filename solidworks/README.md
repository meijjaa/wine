# Wine for SOLIDWORKS

This branch is Wine master with a few changes for SOLIDWORKS 3DEXPERIENCE R2027x. It is not an official Wine version. Do not report problems with it to WineHQ.

| Problem in SOLIDWORKS | Commit |
|---|---|
| The installer can't build its dictionaries | `ntdll: Implement RtlIsNameInExpression()` |
| Crash on `HDM_LAYOUT` without a structure | `comctl32/header` |
| A click on the green check mark is ignored, only the space bar works | `comctl32_v6/button: Set the pressed state again` |
| Check boxes and radio buttons are invisible | `comctl32_v6/button: Paint through a bitmap` |
| Group titles are missing, groups can't be collapsed | `comctl32_v6: Don't send WM_PRINTCLIENT` and `HACK: comctl32_v6/button` |
| No 3D view with the enhanced graphics | `HACK: opengl32` |
| Assemblies can't be saved, "Save As" leaves a file of 0 bytes | `msxml3/schema` |
| Planes and highlights are missing or late | `frontbuffer.c` in this folder |

The commits marked `HACK` work around SOLIDWORKS behaviour and are not meant for upstream Wine.

## Front buffer

SOLIDWORKS draws highlights straight into `GL_FRONT` and never swaps buffers. Under XWayland that picture is not reliably shown. `frontbuffer.c` is a small `libGL.so.1` between Wine and the video driver that shows the front buffer with a normal swap. It only does something in `sldworks.exe`. Tested with an NVIDIA card only.

1. Build it with `solidworks/build.sh`.
2. Select GLX in the Wine prefix, because the library doesn't work with EGL: `wine reg add 'HKCU\Software\Wine\X11 Driver' /v UseEGL /d N`
3. Start SOLIDWORKS with `LD_LIBRARY_PATH` set to `solidworks/lib`.

`SW_GL_FRONT=0` turns it off, `SW_GL_DEBUG=1` prints messages.

## Tests

`tests/` has small programs that imitate what SOLIDWORKS does. Their output is in Dutch: `ok` is good, `FOUT` is an error. Build one with `winegcc -b x86_64-windows -o click.exe click.c -luser32 -lgdi32 -lcomctl32` and put `comctl32_v6.manifest` next to it as `click.exe.manifest`.
