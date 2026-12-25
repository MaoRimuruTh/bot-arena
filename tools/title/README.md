# Title screen pictures

`scene.c` is a small CPU ray marcher that draws the two original title scenes; nothing here is downloaded art.

```
gcc -O3 -march=native -ffast-math -fopenmp scene.c -o scene -lm
./scene 1920 1080 2 L1.raw 0 1     # width height antialias out portrait(0/1) dragon(1 winged, 2 long)
python3 grade.py 1920 1080 L1.raw L1.png
python3 pack.py 1920 1080 L1.raw L1.png ../../assets/title/wing-w
```
Portraits are 1080 1920 with portrait=1 (`-p` files). The scene also writes `.z` (distance) and `.m` (what moves), which
`pack.py` turns into the grey atlas `js/title.js` animates. `logo.py` draws the logo with the Cinzel typeface
(SIL Open Font License, from Google Fonts; put `Cinzel[wght].ttf` beside it).
