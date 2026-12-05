# Stars

An interactive star atlas that runs in the browser: <https://heeroz.com/stars/>

It draws the sky for any place and time, with constellation lines, planets,
the Sun and Moon, the horizon, and an optional set of Messier objects. Charts
can be animated, printed, and shared as links.

The atlas started in 1990 as a Windows 3.0 program written in C at TU Wien.
The browser version reuses that program's original binary data files.

- **Live app:** <https://heeroz.com/stars/>
- **The story of the port:** [Stars: From a 64k Data Segment to the Browser](https://cdonner.com/stars-from-a-64k-data-segment-to-the-browser.htm)
- **How to use it:** [See the Night Sky from the Day You Were Born](https://cdonner.com/night-sky-on-the-day-you-were-born.htm)

## Running it

There is no build step. `index.html` is a single-file React app compiled in
the browser by Babel. Serve the folder with any static web server:

```
python3 -m http.server 8000
```

and open <http://localhost:8000/>. Opening the file directly from disk does not
work, because the data files are loaded with `fetch`.

## Files

| File | Contents |
| --- | --- |
| `index.html` | The whole app |
| `react-jsx-runtime.js` | Small JSX runtime shim for loading React as a UMD global |
| `STARS.BIN` | Star positions and magnitudes (5-byte records) |
| `DBF.BIN` | Star names, designations and constellations (55-byte records) |
| `OBJECTS.BIN` | Messier and other deep-sky objects |
| `CONTOUR.BIN`, `*.KBI` | Constellation line sets (pairs of star indices) |
| `convert-data.js` | Notes and a converter for the binary formats |

## Legacy code

`legacy/` holds the original 1990-1992 Windows 3.0 source (`STARS.C`,
`STARPRT.C`, resources, the `STARS` makefile and the built `STARS.EXE`), along
with the data files as they were in 1993. It is kept for historical interest
only and is not used by the web app. The constellation lines in the current
data files were corrected in 2026; the copies in `legacy/` still have the
original mistakes.

## Data

The star data comes from the
[Yale Bright Star Catalogue](http://tdc-www.harvard.edu/catalogs/bsc5.html)
(Hoffleit & Warren, Yale University Observatory), which is in the public domain.

## License

MIT, see [LICENSE](LICENSE).
