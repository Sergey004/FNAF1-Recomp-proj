# 4:3 output (v2.189)

The port asks the dashboard what the console is actually feeding before
creating the back buffer, per the XDK `XGetVideoMode` guidance:

```cpp
XVIDEO_MODE vm; XMemSet(&vm, 0, sizeof(vm));
XGetVideoMode(&vm);
g_batch.SetOutput43(vm.fIsHiDef && !vm.fIsWideScreen);
```

* `fIsHiDef && !fIsWideScreen` — SD 4:3 (480i/480p) or the 1024x768 VGA
  4:3 pack. The console's 4:3 output path stretches a 1280-wide back
  buffer to the panel, so the finished frame is **squeezed on output
  only**: `SpriteBatch::Apply43Squeeze()` resolves the complete back
  buffer into the panorama scratch texture and redraws it into the
  central 960x720 (x = 160..1120) of the back buffer, as the last pass
  before `Present`. Side bands keep the `FrameBegin` clear colour.
* 16:9 (HD) and non-HiDef modes render untouched.

Deliberately **not** done:

* The back buffer stays 1280x720 and every game still renders its
  untouched 1280x720 logical space — no asset remapping, no game-logic
  changes, no viewport surgery. Games that are natively 4:3 (FNAF4's
  1024x768 layout, FIS2's 720x480 pillarbox) go through the same
  output squeeze; their relative layout is preserved, only the outer
  frame is narrower.
* No `XSetVideoMode` / mode switching — the user's dashboard setting
  is authoritative.

`Apply43Squeeze` reuses `m_panTex` and the plain sprite pixel shader
(the same resolve/redraw shape as `ApplyDeuteranomaly`); on a failed
resolve the original unsqueezed frame is presented.
