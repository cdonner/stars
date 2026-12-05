#!/usr/bin/env node
/**
 * Converts STARS binary data files (.BIN) to JSON for the React app.
 *
 * Binary formats (from STARS.H / STARS.C):
 *   STARS.BIN / OBJECTS.BIN: 5-byte records
 *     bytes 0-1: Right Ascension (uint16, unit = DECLEH = 0.00009584 radians)
 *     bytes 2-3: Declination (uint16, unit = DECLEH radians, offset by -90 deg)
 *     byte 4:    Magnitude flags (lower 6 bits * MAGNEH(0.25) - 1.5 = visual magnitude)
 *
 *   CONTOUR.BIN: 4-byte records (2x uint16)
 *     word 0: start star index
 *     word 1: end star index
 */

const fs = require('fs');
const path = require('path');

const DECLEH = 0.00009584;
const MAGNEH = 0.25;
const STARRECLEN = 5;
const CONTOURRECLEN = 4;

const srcDir = path.join(__dirname, '..', 'Original Files');
const outDir = __dirname;

// --- Convert star catalog ---
function convertStars(filename) {
  const buf = fs.readFileSync(path.join(srcDir, filename));
  const count = Math.floor(buf.length / STARRECLEN);
  const stars = [];

  for (let i = 0; i < count; i++) {
    const offset = i * STARRECLEN;
    const raRaw = buf.readUInt16LE(offset);
    const decRaw = buf.readUInt16LE(offset + 2);
    const magByte = buf[offset + 4] & 63;

    // Store raw values to minimize file size; conversion happens in the app
    stars.push([raRaw, decRaw, magByte]);
  }
  return stars;
}

// --- Convert contour (constellation lines) ---
function convertContours(filename) {
  const buf = fs.readFileSync(path.join(srcDir, filename));
  const count = Math.floor(buf.length / CONTOURRECLEN);
  const lines = [];

  for (let i = 0; i < count; i++) {
    const offset = i * CONTOURRECLEN;
    const from = buf.readUInt16LE(offset);
    const to = buf.readUInt16LE(offset + 2);
    lines.push([from, to]);
  }
  return lines;
}

// --- Convert all KBI files ---
function convertKBI(filename) {
  const filepath = path.join(srcDir, filename);
  const buf = fs.readFileSync(filepath);
  const count = Math.floor(buf.length / CONTOURRECLEN);
  const lines = [];
  for (let i = 0; i < count; i++) {
    const offset = i * CONTOURRECLEN;
    const from = buf.readUInt16LE(offset);
    const to = buf.readUInt16LE(offset + 2);
    lines.push([from, to]);
  }
  return lines;
}

// Run conversions
const stars = convertStars('STARS.BIN');
const objects = convertStars('OBJECTS.BIN');
const contours = convertContours('CONTOUR.BIN');

// Convert all KBI files
const kbiFiles = fs.readdirSync(srcDir).filter(f => f.toLowerCase().endsWith('.kbi'));
const constellations = {};
for (const kbi of kbiFiles) {
  const name = path.basename(kbi, path.extname(kbi));
  const data = convertKBI(kbi);
  if (data.length > 0) {
    constellations[name] = data;
  }
}

const output = {
  stars,       // [[raRaw, decRaw, magByte], ...]
  objects,     // same format
  contours,    // [[fromIdx, toIdx], ...]
  constellations, // { name: [[from, to], ...], ... }
  meta: {
    starCount: stars.length,
    objectCount: objects.length,
    contourCount: contours.length,
    DECLEH,
    MAGNEH,
    constellationFiles: Object.keys(constellations)
  }
};

fs.writeFileSync(
  path.join(outDir, 'stars-data.json'),
  JSON.stringify(output)
);

console.log(`Converted ${stars.length} stars, ${objects.length} objects, ${contours.length} contour lines`);
console.log(`Constellation files: ${kbiFiles.join(', ')}`);
console.log(`Output: stars-data.json (${(fs.statSync(path.join(outDir, 'stars-data.json')).size / 1024).toFixed(1)} KB)`);
