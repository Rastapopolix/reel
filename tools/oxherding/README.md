# The ten ox-herding pictures (ABOUT's easter egg)

`docs/img/ox-NN.png` (176 x 176, one bit) are made by these two scripts. `tools/gen_mark.py` then packs them into
`app/mark.h`. The sixth picture is the maker's mark itself (`docs/img/mark-about.png`, from Theo's photo of a Korean
temple painting).

- `ox_mark.py SRC OUT`: the other eight, from Tenshō Shūbun's set (15th century, Shōkoku-ji; public domain). The
  sources are the 600 x 600 JPEGs on Wikimedia Commons, `Oxherding_pictures,_No._N.jpg` (No. 1 is
  `"Looking_for_the_Ox",_by_Tenshō_Shūbun.jpg`), saved as `SRC/01.jpg` .. `SRC/10.jpg`. The script crops in on the
  figures, flattens the paper, draws the brush strokes as one- or two-pixel lines, puts a checkerboard on the robes
  and the ox, and lays the mark's dotted ground on the rest.
- `enso8.py LOGO OUT`: the eighth (ox and herdsman both forgotten): Soft Wax's ensō from `docs/img/logo.png`, its
  lettering taken out, its outer edge on the frame's circle.

Copy `OUT/ox-NN-about.png` to `docs/img/ox-NN.png`, then run `python3 tools/gen_mark.py`.
