// CPU-Optimized 3D Parametric Glyph Creature & Mutable Dreams Biome Renderer
// Zero-allocation TypedArray draw pool, O(N) 128-bucket depth sort, cached gradient, & mipmap bloom.
import { GLYPHS, GlyphAtlas } from './glyph-atlas.js';

const MAX_OPS = 26000;
const DEPTH_BUCKETS = 128;
const Z_MIN = 80;
const Z_MAX = 1500;
const Z_INV_RANGE = (DEPTH_BUCKETS - 1) / (Z_MAX - Z_MIN);
const BAYER4 = new Float32Array([
  -0.5, 0.0, -0.375, 0.125,
  0.25, -0.25, 0.375, -0.125,
  -0.3125, 0.1875, -0.4375, 0.0625,
  0.4375, -0.0625, 0.3125, -0.1875,
]);

function clamp(v, lo, hi) {
  return v < lo ? lo : v > hi ? hi : v;
}

function lerp(a, b, t) {
  return a + (b - a) * t;
}

export function squeezeEnvelope(phase, fast = 0.18, slow = 0.6) {
  const p = ((phase % 1) + 1) % 1;
  if (p < fast) {
    const x = p / fast;
    return x * x * (3 - 2 * x);
  }
  if (p < fast + slow) {
    const x = (p - fast) / slow;
    return 1 - x * x * (3 - 2 * x);
  }
  return 0;
}

export class GlyphSceneRenderer {
  constructor(canvas) {
    this.canvas = canvas;
    this.ctx = canvas.getContext('2d', { alpha: false });

    // Dual-stage mipmap bloom canvases (avoids expensive CPU ctx.filter Gaussian blur)
    this.glowCanvasA = document.createElement('canvas');
    this.glowCtxA = this.glowCanvasA.getContext('2d');
    this.glowCanvasB = document.createElement('canvas');
    this.glowCtxB = this.glowCanvasB.getContext('2d');

    this.atlas = new GlyphAtlas('botanical');

    this.width = 1280;
    this.height = 720;
    this.dpr = 1;
    this.bgGrad = null;

    this.rotX = -0.22;
    this.rotY = 0.18;
    this.targetRotX = -0.22;
    this.targetRotY = 0.18;
    this.zoom = 1.0;
    this.targetZoom = 1.0;

    this.params = {
      species: 'jelly',
      palette: 'botanical',
      charset: 'classic',
      asciiFx: 'organic',
      bpmRotate: true,
      reactivity: 1.6,
      density: 1.0,
      fresnel: 2.2,
      glowStrength: 1.8,
      swarmCount: 12,
      drag: 0.983,
      hueShift: 0,
      motionMacro: 0.5,
      spaceMacro: 0.5,
      ecoMode: false,
    };

    // Adaptive density multiplier to protect Chromebook CPU if frame budget exceeds 15ms
    this.adaptiveScale = 1.0;
    this._avgRenderMs = 8;
    this._zoomKick = 0;
    this._noteZoom = 0;
    this._noteRotX = 0;
    this._noteRotY = 0;
    this.bpmOrbit = 0;
    this.bpmTiltPhase = 0;
    this.noteWaves = [];

    // Monospace ASCII Grid Z-buffer for crisp IG terminal/halftone/CRT/contour modes
    this._frameId = 1;
    this._gridCols = 0;
    this._gridRows = 0;
    this._cellStamp = new Uint16Array(0);
    this._cellOpIdx = new Int32Array(0);
    this.scanlinePattern = null;

    // Precomputed bell rib trig LUTs (rebuilt only when rib count changes)
    this._bellRibs = 0;
    this._bellCosV = null;
    this._bellSinV = null;
    this._bellScallop = null;

    this.time = 0;
    this.pulsePhase = 0;
    this.pulseValue = 0;
    this.thrustVel = 0;
    this.swimOffset = 0;
    this.iridescencePhase = 0;
    this.letterCount = 0;
    this.depthMeters = 140;

    this.tentacleCount = 18;
    this.tentacleNodes = 64;
    this.tentacles = [];
    this.armCount = 4;
    this.armNodes = 42;
    this.arms = [];
    this._initChains();

    this.swarm = [];
    this._initSwarm(45);
    this.snow = [];
    this._initSnow(120);
    this.ripples = [];

    // Pre-allocated flat Struct-of-Arrays draw pool (zero per-frame object allocations)
    this.opCount = 0;
    this.opGlyph = new Uint8Array(MAX_OPS);
    this.opRow = new Uint8Array(MAX_OPS);
    this.opSx = new Float32Array(MAX_OPS);
    this.opSy = new Float32Array(MAX_OPS);
    this.opPz = new Float32Array(MAX_OPS);
    this.opSize = new Float32Array(MAX_OPS);
    this.opAlpha = new Float32Array(MAX_OPS);
    this.opNext = new Int32Array(MAX_OPS);
    this.bucketHead = new Int32Array(DEPTH_BUCKETS);

    // Reusable scratch coordinates to avoid returning temporary {x,y,z} objects in tight loops
    this._rx = 0;
    this._ry = 0;
    this._rz = 0;
    this._px = 0;
    this._py = 0;
    this._pscale = 1;
    this._ppz = 0;

    this.resize();
  }

  _initChains() {
    this.tentacles = [];
    for (let i = 0; i < this.tentacleCount; i++) {
      const nodes = [];
      for (let j = 0; j < this.tentacleNodes; j++) {
        nodes.push({ x: 0, y: j * 4.5, z: 0, vx: 0, vy: 0, vz: 0 });
      }
      this.tentacles.push(nodes);
    }

    this.arms = [];
    for (let i = 0; i < this.armCount; i++) {
      const nodes = [];
      for (let j = 0; j < this.armNodes; j++) {
        nodes.push({ x: 0, y: j * 4.2, z: 0, vx: 0, vy: 0, vz: 0 });
      }
      this.arms.push(nodes);
    }
  }

  _initSwarm(maxCount) {
    this.swarm = [];
    for (let i = 0; i < maxCount; i++) {
      const zLayer = 0.25 + Math.random() * 1.9;
      this.swarm.push({
        x: (Math.random() - 0.5) * 2.2,
        y: (Math.random() - 0.5) * 1.6,
        z: zLayer,
        scale: 0.14 + (1 / (zLayer + 0.6)) * 0.24,
        phaseOffset: Math.random(),
        speed: 0.55 + Math.random() * 0.45,
        tiltX: (Math.random() - 0.5) * 0.6,
        tiltZ: (Math.random() - 0.5) * 0.5,
        driftVx: (Math.random() - 0.5) * 0.03,
        driftVy: -0.025 - Math.random() * 0.035,
        hueOffset: Math.floor(Math.random() * 12),
      });
    }
  }

  _initSnow(count) {
    this.snow = [];
    for (let i = 0; i < count; i++) {
      this.snow.push({
        x: Math.random(),
        y: Math.random(),
        z: 0.3 + Math.random() * 1.2,
        speed: 0.015 + Math.random() * 0.04,
        glyph: (i % 3) + 1,
        alpha: 0.08 + Math.random() * 0.22,
      });
    }
  }

  spawnRipple(track = 0, strength = 0.8, note = 60) {
    this.ripples.push({
      x: ((track - 2.5) / 3) * 0.55 + ((note % 12) - 6) * 0.04,
      z: (Math.random() - 0.5) * 0.7,
      radius: 0.04,
      speed: 0.32 + strength * 0.28,
      alpha: 0.55 + strength * 0.45,
      row: (track * 2) % 12,
    });
    if (this.ripples.length > 26) this.ripples.shift();
  }

  triggerNote(note = 60, velocity = 0.8, track = 0) {
    const v = clamp(velocity, 0.25, 1.0);
    const pitchNorm = (note - 60) / 24;
    this._noteZoom = Math.min(0.24, this._noteZoom + 0.14 * v);
    this._noteRotY += (((note % 12) - 5.5) / 6) * 0.32 * v;
    this._noteRotX = clamp(this._noteRotX + pitchNorm * 0.18 * v, -0.45, 0.45);
    this.iridescencePhase = (this.iridescencePhase + 0.06 * v + (track * 0.04)) % 1;

    this.noteWaves.push({
      y: -pitchNorm * 75,
      radius: 26,
      speed: 190 + v * 210,
      alpha: 0.72 + v * 0.28,
      row: ((track * 4 + (note % 12)) % 24),
      size: 7.5 + v * 4.5,
    });
    if (this.noteWaves.length > 8) this.noteWaves.shift();
  }

  setPalette(paletteKey) {
    if (this.params.palette !== paletteKey) {
      this.params.palette = paletteKey;
      this.atlas.build(paletteKey, this.params.charset);
    }
  }

  setCharset(charsetKey) {
    if (this.params.charset !== charsetKey) {
      this.params.charset = charsetKey;
      this.atlas.setCharset(charsetKey);
    }
  }

  _ensureScanlinePattern() {
    if (this.scanlinePattern) return this.scanlinePattern;
    const tile = document.createElement('canvas');
    tile.width = 4;
    tile.height = 4;
    const tctx = tile.getContext('2d');
    if (tctx) {
      tctx.fillStyle = 'rgba(0, 0, 0, 0.34)';
      tctx.fillRect(0, 0, 4, 2);
      this.scanlinePattern = this.ctx.createPattern?.(tile, 'repeat') || null;
    }
    return this.scanlinePattern;
  }

  resize() {
    const rect = this.canvas.getBoundingClientRect();
    const dprCap = this.params.ecoMode ? 1.0 : 1.5;
    this.dpr = Math.min(window.devicePixelRatio || 1, dprCap);
    this.width = Math.max(320, rect.width || window.innerWidth);
    this.height = Math.max(240, rect.height || window.innerHeight);

    this.canvas.width = Math.floor(this.width * this.dpr);
    this.canvas.height = Math.floor(this.height * this.dpr);

    this.glowCanvasA.width = Math.max(96, Math.floor(this.width * 0.24));
    this.glowCanvasA.height = Math.max(64, Math.floor(this.height * 0.24));
    this.glowCanvasB.width = Math.max(48, Math.floor(this.width * 0.11));
    this.glowCanvasB.height = Math.max(32, Math.floor(this.height * 0.11));
    this.glowCtxA.globalCompositeOperation = 'copy';
    this.glowCtxB.globalCompositeOperation = 'copy';

    const cellCols = Math.ceil(this.width / 9) + 1;
    const cellRows = Math.ceil(this.height / 11) + 1;
    const totalCells = cellCols * cellRows;
    this._gridCols = cellCols;
    this._gridRows = cellRows;
    if (this._cellStamp.length < totalCells) {
      this._cellStamp = new Uint16Array(totalCells);
      this._cellOpIdx = new Int32Array(totalCells);
    }

    // Cache Mutable Dreams deep botanical-slate radial gradient on resize
    const grad = this.ctx.createRadialGradient(
      this.width * 0.5,
      this.height * 0.42,
      10,
      this.width * 0.5,
      this.height * 0.5,
      Math.max(this.width, this.height) * 0.78
    );
    grad.addColorStop(0, '#0e242b');
    grad.addColorStop(0.52, '#07131a');
    grad.addColorStop(1, '#03070c');
    this.bgGrad = grad;
  }

  orbitBy(dx, dy) {
    this.targetRotY += dx * 0.0065;
    this.targetRotX = clamp(this.targetRotX + dy * 0.0065, -1.15, 1.15);
  }

  zoomBy(delta) {
    this.targetZoom = clamp(this.targetZoom * (1 - delta * 0.0012), 0.55, 2.2);
  }

  _pushOp(glyph, row, sx, sy, pz, size, alpha) {
    if (sx < -24 || sx > this.width + 24 || sy < -24 || sy > this.height + 24) return;
    if (alpha <= 0.025 || glyph <= 0) return;

    const fx = this.params.asciiFx;
    let outGlyph = glyph;
    let outSx = sx;
    let outSy = sy;
    let outSize = size;
    let outAlpha = alpha;

    if (fx === 'glitch') {
      const band = (sy * 0.0625) | 0;
      const glitchAmt = this._glitchAmp || 0;
      if (glitchAmt > 0.02) {
        outSx += Math.sin(band * 2.1 + this.time * 28) * glitchAmt;
      }
    } else if (fx !== 'organic' && fx !== 'clean') {
      const cellW = 9;
      const cellH = 11;
      const gx = (sx / cellW) | 0;
      const gy = (sy / cellH) | 0;
      if (gx < 0 || gx >= this._gridCols || gy < 0 || gy >= this._gridRows) return;

      outSx = gx * cellW + cellW * 0.5;
      outSy = gy * cellH + cellH * 0.5;
      outSize = fx === 'crt' ? cellH * 1.02 : cellH * 0.94;
      if (fx === 'halftone') {
        const dither = BAYER4[(gx & 3) | ((gy & 3) << 2)] * 5.2;
        outGlyph = clamp(Math.round(outGlyph + dither), 1, GLYPHS.length - 1);
      } else if (fx === 'crt') {
        outAlpha = clamp(outAlpha * 1.18, 0.08, 1);
      }

      const cellIdx = gy * this._gridCols + gx;
      if (this._cellStamp[cellIdx] === this._frameId) {
        const prevIdx = this._cellOpIdx[cellIdx];
        if (pz < this.opPz[prevIdx]) {
          this.opGlyph[prevIdx] = outGlyph;
          this.opRow[prevIdx] = row;
          this.opPz[prevIdx] = pz;
          this.opSize[prevIdx] = outSize;
          this.opAlpha[prevIdx] = outAlpha;
        }
        return;
      }
      this._cellStamp[cellIdx] = this._frameId;
      this._cellOpIdx[cellIdx] = this.opCount;
    }

    const idx = this.opCount;
    if (idx >= MAX_OPS) return;

    this.opGlyph[idx] = outGlyph;
    this.opRow[idx] = row;
    this.opSx[idx] = outSx;
    this.opSy[idx] = outSy;
    this.opPz[idx] = pz;
    this.opSize[idx] = outSize;
    this.opAlpha[idx] = outAlpha;

    const bucket = clamp(((pz - Z_MIN) * Z_INV_RANGE) | 0, 0, DEPTH_BUCKETS - 1);
    this.opNext[idx] = this.bucketHead[bucket];
    this.bucketHead[bucket] = idx;
    this.opCount = idx + 1;
  }

  _rotateAndProject(x, y, z, cosX, sinX, cosY, sinY, cosZ, sinZ, camDist, fov, cx, cy) {
    const x1 = x * cosZ - y * sinZ;
    const y1 = x * sinZ + y * cosZ;
    const x2 = x1 * cosY + z * sinY;
    const z2 = -x1 * sinY + z * cosY;
    const y3 = y1 * cosX - z2 * sinX;
    const z3 = y1 * sinX + z2 * cosX;
    this._rx = x2;
    this._ry = y3;
    this._rz = z3;

    const pz = z3 + camDist;
    if (pz <= 30) return false;
    const scale = fov / pz;
    this._px = cx + x2 * scale;
    this._py = cy + y3 * scale;
    this._pscale = scale;
    this._ppz = pz;
    return true;
  }

  updateAndRender(dt, reactive) {
    const t0 = performance.now();
    const clampedDt = Math.min(0.05, Math.max(0.001, dt));
    const motionScale = 0.55 + this.params.motionMacro * 1.05;
    const rBoost = 0.55 + this.params.reactivity * 0.72;
    const holdBoost = clamp((reactive.polyphony || 0) * 0.18, 0, 0.72);
    const impulse = clamp(reactive.impulse * rBoost + holdBoost * 0.35, 0, 1.45);
    const sub = clamp(reactive.sub * rBoost, 0, 1.35);
    const energy = clamp(reactive.energy * rBoost + holdBoost * 0.4, 0, 1.45);
    this.time += clampedDt * (motionScale + energy * 0.35);
    this._glitchAmp = this.params.asciiFx === 'glitch' ? impulse * 24 + sub * 8 : 0;

    // Increment 16-bit frame stamp for O(1) terminal cell occupancy without clearing array
    this._frameId = (this._frameId + 1) & 0xffff;
    if (this._frameId === 0) {
      this._frameId = 1;
      this._cellStamp.fill(0);
    }

    // BPM-synchronized continuous 3D rotation + beat tilt groove
    const bps = clamp(reactive.bpm || 120, 40, 260) / 60;
    if (this.params.bpmRotate) {
      const spinRate = bps * ((Math.PI * 2) / 16) * (0.65 + this.params.motionMacro * 0.85);
      this.bpmOrbit = (this.bpmOrbit + clampedDt * spinRate) % (Math.PI * 2);
      this.bpmTiltPhase = (this.bpmTiltPhase + clampedDt * bps * Math.PI) % (Math.PI * 2);
    }

    this._noteZoom *= Math.pow(0.06, clampedDt);
    this._noteRotX *= Math.pow(0.18, clampedDt);
    this._noteRotY *= Math.pow(0.32, clampedDt);

    const bpmSwing = this.params.bpmRotate ? Math.sin(this.bpmTiltPhase) * (0.16 + impulse * 0.12) : 0;
    const rxTarget = this.targetRotX + bpmSwing + this._noteRotX + reactive.tiltX * 0.48 * rBoost;
    const ryTarget =
      this.targetRotY +
      this.bpmOrbit +
      this._noteRotY +
      Math.sin(this.time * 0.36) * (0.1 + energy * 0.12) +
      reactive.tiltY * 0.58 * rBoost;
    this.rotX = lerp(this.rotX, rxTarget, 0.14);
    this.rotY = lerp(this.rotY, ryTarget, 0.14);
    this._zoomKick = lerp(this._zoomKick, impulse * 0.085 + sub * 0.045 + this._noteZoom, 0.26);
    this.zoom = lerp(this.zoom, this.targetZoom * (1 + this._zoomKick), 0.16);

    if (reactive.clockLocked) {
      this.pulsePhase = reactive.clockPhase;
    } else {
      const rate = (1 / 1.4) * (1 + energy * 0.65);
      this.pulsePhase = (this.pulsePhase + clampedDt * rate) % 1;
      if (impulse > 0.22 && this.pulsePhase > 0.38) {
        this.pulsePhase = lerp(this.pulsePhase, 0.14, 0.42 * clamp(impulse, 0, 1));
      }
    }

    const tr = reactive.tracks || [0, 0, 0, 0, 0, 0];
    const t1 = tr[0] * rBoost;
    const basePulse = squeezeEnvelope(this.pulsePhase, 0.18, 0.6);
    this.pulseValue = clamp(basePulse * 0.8 + sub * 0.44 + impulse * 0.46 + t1 * 0.4, 0, 1.45);

    this.thrustVel = lerp(this.thrustVel, this.pulseValue * 20, 0.14);
    this.swimOffset = Math.sin(this.time * 1.15) * 9 - this.pulseValue * 18;
    this.depthMeters = clamp(
      Math.round(140 - energy * 48 - reactive.swarmBoost * 22 + Math.sin(this.time * 0.35) * 4),
      8,
      180
    );
    this.iridescencePhase =
      (this.time * 0.32 + reactive.centroid * 0.9 + reactive.mid * 0.35 * rBoost + (tr[2] + tr[3]) * 0.22 + this.params.hueShift * 0.025) % 1;

    for (let i = this.ripples.length - 1; i >= 0; i--) {
      const rp = this.ripples[i];
      rp.radius += rp.speed * clampedDt;
      rp.alpha -= clampedDt * 0.42;
      if (rp.alpha <= 0.02) this.ripples.splice(i, 1);
    }

    const ctx = this.ctx;
    ctx.save();
    ctx.scale(this.dpr, this.dpr);

    ctx.fillStyle = this.bgGrad;
    ctx.fillRect(0, 0, this.width, this.height);

    const glowWash = reactive.energy * 0.08 + this.params.spaceMacro * 0.04;
    if (glowWash > 0.02) {
      ctx.fillStyle = `rgba(34, 92, 88, ${glowWash.toFixed(3)})`;
      ctx.fillRect(0, 0, this.width, this.height);
    }

    this._renderMarineSnow(ctx, clampedDt, reactive);

    // Reset O(N) depth buckets
    this.opCount = 0;
    this.bucketHead.fill(-1);

    const effDensity = clamp(this.params.density * this.adaptiveScale * (this.params.ecoMode ? 0.72 : 1.0), 0.35, 1.6);
    const t6 = reactive.tracks?.[5] || 0;
    const species = this.params.species;
    const swarmCap = this.params.ecoMode ? 12 : this.swarm.length;
    const activeSwarm =
      species === 'aurora' || species === 'pluvia'
        ? Math.round(clamp(this.params.swarmCount * 0.35 + t6 * 8, 0, Math.min(12, swarmCap)))
        : Math.round(clamp(this.params.swarmCount + reactive.polyphony * 3 + reactive.energy * 12 + t6 * 9, 0, swarmCap));

    for (let i = 0; i < activeSwarm; i++) {
      this._buildSwarmCreature(this.swarm[i], clampedDt, reactive, i);
    }

    if (species === 'aurora') {
      this._buildAuroraPolaris(effDensity, reactive);
    } else if (species === 'pluvia') {
      this._buildTerraPluvia(effDensity, reactive);
    } else if (species === 'ray') {
      this._buildAbyssalRay(effDensity, reactive);
    } else if (species === 'siphon') {
      this._buildSiphonophore(effDensity, reactive);
    } else if (species === 'cteno') {
      this._buildCombJelly(effDensity, reactive);
    } else {
      this._buildHeroJellyfish(clampedDt, effDensity, reactive);
    }

    if (this.noteWaves.length > 0) {
      this._buildNoteWaves(clampedDt);
    }

    // Back-to-front O(N) bucket render pass
    ctx.globalCompositeOperation = 'source-over';
    const fx = this.params.asciiFx;
    const cleanMode = fx === 'clean';
    const atlas = this.atlas;
    atlas.resetAlphaState();
    for (let b = DEPTH_BUCKETS - 1; b >= 0; b--) {
      let idx = this.bucketHead[b];
      while (idx !== -1) {
        atlas.draw(
          ctx,
          this.opGlyph[idx],
          this.opRow[idx],
          this.opSx[idx],
          this.opSy[idx],
          this.opSize[idx],
          this.opAlpha[idx],
          cleanMode
        );
        idx = this.opNext[idx];
      }
    }
    ctx.globalAlpha = 1;

    // Fast dual-stage mipmap bloom (replaces CPU-heavy ctx.filter blur)
    const effectiveGlow =
      this.params.glowStrength *
      (0.75 + this.params.spaceMacro * 0.55 + (reactive.impulse || 0) * 0.45) *
      (fx === 'crt' ? 1.28 : 1.0);
    if (effectiveGlow > 0.05 && !this.params.ecoMode) {
      const aw = this.glowCanvasA.width;
      const ah = this.glowCanvasA.height;
      const bw = this.glowCanvasB.width;
      const bh = this.glowCanvasB.height;
      this.glowCtxA.drawImage(this.canvas, 0, 0, aw, ah);
      this.glowCtxB.drawImage(this.glowCanvasA, 0, 0, bw, bh);

      ctx.save();
      ctx.globalCompositeOperation = 'lighter';
      ctx.imageSmoothingEnabled = true;
      ctx.globalAlpha = clamp(effectiveGlow * (0.2 + reactive.energy * 0.14), 0, 0.68);
      ctx.drawImage(this.glowCanvasA, 0, 0, this.width, this.height);
      ctx.globalAlpha = clamp(effectiveGlow * (0.24 + reactive.energy * 0.16), 0, 0.78);
      ctx.drawImage(this.glowCanvasB, 0, 0, this.width, this.height);
      ctx.restore();
    }

    if (fx === 'crt') {
      const pat = this._ensureScanlinePattern();
      if (pat) {
        ctx.fillStyle = pat;
        ctx.fillRect(0, 0, this.width, this.height);
      }
    } else if (fx === 'glitch' && (reactive.impulse > 0.22 || reactive.sub > 0.52) && !this.params.ecoMode) {
      this._renderGlitchSlices(ctx, reactive);
    } else if (fx === 'contour') {
      this._renderContourOverlay(ctx, reactive);
    }

    ctx.restore();

    // Update adaptive CPU guard
    const frameMs = performance.now() - t0;
    this._avgRenderMs = this._avgRenderMs * 0.92 + frameMs * 0.08;
    if (this._avgRenderMs > 14.5 && this.adaptiveScale > 0.65) {
      this.adaptiveScale = Math.max(0.65, this.adaptiveScale - 0.02);
    } else if (this._avgRenderMs < 9.0 && this.adaptiveScale < 1.0) {
      this.adaptiveScale = Math.min(1.0, this.adaptiveScale + 0.01);
    }

    this.letterCount = this.opCount;
    return {
      letters: this.letterCount,
      jellies: 1 + activeSwarm,
      pulse: this.pulseValue,
      depth: this.depthMeters,
      renderMs: this._avgRenderMs,
    };
  }

  _renderGlitchSlices(ctx, reactive) {
    const slices = 4;
    const intensity = clamp(reactive.impulse + reactive.sub * 0.4, 0, 1.4);
    const pw = this.canvas.width;
    const ph = this.canvas.height;
    ctx.save();
    ctx.globalCompositeOperation = 'lighter';
    ctx.globalAlpha = 0.24 * clamp(intensity, 0.2, 1);
    for (let i = 0; i < slices; i++) {
      const syFrac = (Math.sin(this.time * 19 + i * 2.7) * 0.5 + 0.5) * 0.76 + 0.08;
      const shFrac = 0.025 + (i & 1) * 0.025;
      const shiftX = Math.sin(this.time * 37 + i * 4.1) * 26 * intensity;
      ctx.drawImage(
        this.canvas,
        0,
        syFrac * ph,
        pw,
        shFrac * ph,
        shiftX,
        syFrac * this.height,
        this.width,
        shFrac * this.height
      );
    }
    ctx.restore();
  }

  _renderContourOverlay(ctx, reactive) {
    const w = this.width;
    const h = this.height;
    const cx = w * 0.5;
    const cy = h * 0.44 + this.swimOffset * 0.5;
    const boxR = Math.min(w, h) * (0.27 + this.pulseValue * 0.045) * this.zoom;
    const tick = 14;
    ctx.save();
    ctx.strokeStyle = 'rgba(181, 243, 209, 0.38)';
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(cx - boxR, cy - boxR + tick);
    ctx.lineTo(cx - boxR, cy - boxR);
    ctx.lineTo(cx - boxR + tick, cy - boxR);
    ctx.moveTo(cx + boxR - tick, cy - boxR);
    ctx.lineTo(cx + boxR, cy - boxR);
    ctx.lineTo(cx + boxR, cy - boxR + tick);
    ctx.moveTo(cx - boxR, cy + boxR - tick);
    ctx.lineTo(cx - boxR, cy + boxR);
    ctx.lineTo(cx - boxR + tick, cy + boxR);
    ctx.moveTo(cx + boxR - tick, cy + boxR);
    ctx.lineTo(cx + boxR, cy + boxR);
    ctx.lineTo(cx + boxR, cy + boxR - tick);
    const tr = reactive.tracks || [0, 0, 0, 0, 0, 0];
    for (let i = 0; i < 6; i++) {
      const ty = cy - boxR * 0.5 + i * (boxR * 0.2);
      const tx = cx + boxR + 10;
      const len = 8 + tr[i] * 28;
      ctx.moveTo(tx, ty);
      ctx.lineTo(tx + len, ty);
    }
    ctx.stroke();
    ctx.restore();
  }

  _renderMarineSnow(ctx, dt, reactive) {
    const rise = dt * (1 + reactive.energy * 2.2);
    const limit = this.params.ecoMode ? 60 : this.snow.length;
    const cleanMode = this.params.asciiFx === 'clean';
    this.atlas.resetAlphaState();
    for (let i = 0; i < limit; i++) {
      const p = this.snow[i];
      p.y -= p.speed * rise;
      p.x += Math.sin(this.time * 0.5 + i) * 0.00025;
      if (p.y < -0.04) {
        p.y = 1.04;
        p.x = Math.random();
      }
      this.atlas.draw(
        ctx,
        p.glyph,
        2,
        p.x * this.width,
        p.y * this.height,
        8 * p.z,
        p.alpha * (0.65 + reactive.air * 0.8),
        cleanMode
      );
    }
    ctx.globalAlpha = 1;
  }

  _buildNoteWaves(dt) {
    const camDist = 720;
    const fov = 680;
    const cx = this.width * 0.5;
    const cy = this.height * 0.44 + this.swimOffset * 0.5;
    const cosX = Math.cos(this.rotX);
    const sinX = Math.sin(this.rotX);
    const cosY = Math.cos(this.rotY);
    const sinY = Math.sin(this.rotY);
    const pts = this.params.ecoMode ? 20 : 32;

    for (let i = this.noteWaves.length - 1; i >= 0; i--) {
      const w = this.noteWaves[i];
      w.radius += w.speed * dt;
      w.alpha -= dt * 1.15;
      if (w.alpha <= 0.03) {
        this.noteWaves.splice(i, 1);
        continue;
      }
      const glyphIdx = clamp((3 + w.alpha * 9) | 0, 2, GLYPHS.length - 1);
      for (let p = 0; p < pts; p++) {
        const a = (p / pts) * Math.PI * 2;
        const px = Math.cos(a) * w.radius;
        const pz = Math.sin(a) * w.radius;
        if (!this._rotateAndProject(px, w.y, pz, cosX, sinX, cosY, sinY, 1, 0, camDist, fov, cx, cy)) {
          continue;
        }
        this._pushOp(glyphIdx, w.row, this._px, this._py, this._ppz, w.size * this._pscale, w.alpha);
      }
    }
  }

  _buildHeroJellyfish(dt, density, reactive) {
    const tr = reactive.tracks || [0, 0, 0, 0, 0, 0];
    const minDim = Math.min(this.width, this.height);
    const radius = minDim * 0.245 * this.zoom;
    const height = radius * 0.92;
    const camDist = 720;
    const fov = 680;
    const cx = this.width * 0.5;
    const cy = this.height * 0.43 + this.swimOffset;

    const tiltZ = Math.sin(this.time * 0.48) * 0.19 + reactive.tiltX * 0.22;
    const cosX = Math.cos(this.rotX);
    const sinX = Math.sin(this.rotX);
    const cosY = Math.cos(this.rotY);
    const sinY = Math.sin(this.rotY);
    const cosZ = Math.cos(tiltZ);
    const sinZ = Math.sin(tiltZ);

    const rings = Math.round(32 * density);
    const ribs = Math.round(98 * density);
    if (this._bellRibs !== ribs) {
      this._bellRibs = ribs;
      this._bellCosV = new Float32Array(ribs);
      this._bellSinV = new Float32Array(ribs);
      this._bellScallop = new Float32Array(ribs);
      const step = (Math.PI * 2) / ribs;
      for (let s = 0; s < ribs; s++) {
        const v = s * step;
        this._bellCosV[s] = Math.cos(v);
        this._bellSinV[s] = Math.sin(v);
        this._bellScallop[s] = 0.038 * Math.cos(16 * v);
      }
    }
    const cosVLut = this._bellCosV;
    const sinVLut = this._bellSinV;
    const scallopLut = this._bellScallop;
    const squeeze = this.pulseValue;
    const fresnelExp = this.params.fresnel;

    const rimStride = Math.max(1, Math.floor(ribs / this.tentacleCount));
    const rimPointsX = [];
    const rimPointsY = [];
    const rimPointsZ = [];
    const verticalStretch = 1 + 0.16 * squeeze;

    for (let r = 1; r <= rings; r++) {
      const u = r / rings;
      const u2 = u * u;
      const theta = u * Math.PI * 0.57;
      const sinT = Math.sin(theta);
      const cosT = Math.cos(theta);
      const radialScale = 1 - 0.23 * squeeze * (u * (0.85 + 0.15 * u));
      const uPow = u2 * (0.35 + 0.65 * u);
      const uEdge = u2 * u * 0.32;
      const baseR = radius * sinT * radialScale;
      const by = -height * cosT * verticalStretch + height * 0.36;

      for (let s = 0; s < ribs; s++) {
        const cosV = cosVLut[s];
        const sinV = sinVLut[s];
        const scallop = 1 + uPow * scallopLut[s];
        const rr = baseR * scallop;
        const bx = rr * cosV;
        const bz = rr * sinV;

        if (!this._rotateAndProject(bx, by, bz, cosX, sinX, cosY, sinY, cosZ, sinZ, camDist, fov, cx, cy)) {
          continue;
        }

        if (r === rings && s % rimStride === 0 && rimPointsX.length < this.tentacleCount) {
          rimPointsX.push(this._rx);
          rimPointsY.push(this._ry);
          rimPointsZ.push(this._rz);
        }

        // Rotate normal Z component only (major savings!)
        const nx0 = sinT * cosV;
        const nz0 = sinT * sinV;
        const ny0 = -cosT;
        const nx1 = nx0 * cosZ - ny0 * sinZ;
        const ny1 = nx0 * sinZ + ny0 * cosZ;
        const nz2 = -nx1 * sinY + nz0 * cosY;
        const nz3 = ny1 * sinX + nz2 * cosX;

        const base = 1 - Math.abs(nz3);
        const fresnel = base <= 0.002 ? 0 : base >= 1 ? 1 : Math.pow(base, fresnelExp);
        const depthFactor = nz3 < 0 ? 1.0 : 0.48;
        const rimGlow = clamp(fresnel * 1.18 + uEdge + reactive.impulse * 0.2 + tr[1] * 0.28, 0, 1);

        if (rimGlow < 0.13 && ((r + s) & 1) === 0) continue;

        const glyphIdx = clamp((1 + rimGlow * (GLYPHS.length - 2)) | 0, 1, GLYPHS.length - 1);
        const hueAngle = (s / ribs + u * 0.35 + this.iridescencePhase) % 1;
        const rowIdx = ((hueAngle * 12) | 0) % 12;
        const alpha = clamp((0.12 + rimGlow * 0.88) * depthFactor, 0.06, 0.98);
        const sizePx = (7.2 + rimGlow * 5.2) * this._pscale;

        this._pushOp(glyphIdx, rowIdx, this._px, this._py, this._ppz, sizePx, alpha);
      }
    }

    // 16 Amber Radial Canals (T3 + mid)
    const canalSteps = Math.round(22 * density);
    const canalEnergy = clamp(0.42 + reactive.mid * 0.45 + tr[2] * 0.55, 0, 1);
    for (let c = 0; c < 16; c++) {
      const v = (c / 16) * Math.PI * 2 + Math.sin(this.time * 0.7 + c) * 0.03;
      const cosV = Math.cos(v);
      const sinV = Math.sin(v);
      for (let k = 2; k <= canalSteps; k++) {
        const u = k / canalSteps;
        const theta = u * Math.PI * 0.55;
        const radialScale = (1 - 0.23 * squeeze * Math.pow(u, 1.15)) * 0.91;
        const verticalStretch = 1 + 0.16 * squeeze;
        const rr = radius * Math.sin(theta) * radialScale;
        const by = -height * Math.cos(theta) * verticalStretch + height * 0.38;

        if (!this._rotateAndProject(rr * cosV, by, rr * sinV, cosX, sinX, cosY, sinY, cosZ, sinZ, camDist, fov, cx, cy)) {
          continue;
        }
        const pulseWave = 0.5 + 0.5 * Math.sin(u * 8 - this.time * 5 + c);
        const row = 12 + clamp(((canalEnergy * 0.6 + pulseWave * 0.4) * 4) | 0, 0, 3);
        const glyphIdx = clamp((4 + canalEnergy * 6) | 0, 2, GLYPHS.length - 2);
        this._pushOp(glyphIdx, row, this._px, this._py, this._ppz - 2, (7.8 + canalEnergy * 3) * this._pscale, clamp(0.32 + canalEnergy * 0.55, 0.2, 0.94));
      }
    }

    // 4 Coral Gonads (T4 + low)
    const gonadSteps = Math.round(26 * density);
    const gonadBright = clamp(0.5 + reactive.low * 0.4 + reactive.impulse * 0.25 + tr[3] * 0.6, 0, 1.2);
    for (let g = 0; g < 4; g++) {
      const baseAngle = (g / 4) * Math.PI * 2 + Math.PI * 0.25;
      const centerR = radius * 0.36 * (1 - 0.16 * squeeze);
      const lobeR = radius * 0.14;
      const cgX = Math.cos(baseAngle) * centerR;
      const cgZ = Math.sin(baseAngle) * centerR;
      const byBase = -height * (0.28 + 0.14 * squeeze);

      for (let p = 0; p < gonadSteps; p++) {
        const a = (p / gonadSteps) * Math.PI * 2;
        const bx = cgX + Math.cos(a) * lobeR * (1 + 0.22 * Math.cos(2 * a));
        const bz = cgZ + Math.sin(a) * lobeR;
        const by = byBase + Math.sin(a * 2) * 5;

        if (!this._rotateAndProject(bx, by, bz, cosX, sinX, cosY, sinY, cosZ, sinZ, camDist, fov, cx, cy)) {
          continue;
        }
        const row = 16 + clamp((gonadBright * 3.5) | 0, 0, 3);
        const glyphIdx = clamp((7 + gonadBright * 5) | 0, 4, GLYPHS.length - 1);
        this._pushOp(glyphIdx, row, this._px, this._py, this._ppz - 4, (8.5 + gonadBright * 3.5) * this._pscale, clamp(0.45 + gonadBright * 0.5, 0.3, 0.98));
      }
    }

    // 4 Frilled Oral Arms (T5 Grain / Choir + low)
    const drag = this.params.drag;
    const armStepLen = radius * 0.052;
    const armMotion = 1 + tr[4] * 1.4;
    const dt60 = dt * 60;
    for (let i = 0; i < this.arms.length; i++) {
      const arm = this.arms[i];
      const ang = (i / this.arms.length) * Math.PI * 2 + 0.4;
      this._rotateAndProject(Math.cos(ang) * radius * 0.14, height * 0.04, Math.sin(ang) * radius * 0.14, cosX, sinX, cosY, sinY, cosZ, sinZ, camDist, fov, cx, cy);
      arm[0].x = this._rx;
      arm[0].y = this._ry;
      arm[0].z = this._rz;

      for (let j = 1; j < arm.length; j++) {
        const prev = arm[j - 1];
        const curr = arm[j];
        const wave = Math.sin(this.time * 2.3 - j * 0.22 + i * 1.7) * (1.2 + reactive.low * 2.4) * armMotion;
        curr.vx = (curr.vx + wave * 0.08) * drag;
        curr.vy = (curr.vy + 0.32 + this.pulseValue * 0.15) * drag;
        curr.vz = (curr.vz + Math.cos(this.time * 1.9 - j * 0.19 + i) * 0.09) * drag;

        curr.x += curr.vx * dt60;
        curr.y += curr.vy * dt60;
        curr.z += curr.vz * dt60;

        const dx = curr.x - prev.x;
        const dy = curr.y - prev.y;
        const dz = curr.z - prev.z;
        const dist = Math.hypot(dx, dy, dz) || 1;
        const diff = (dist - armStepLen) / dist;
        curr.x -= dx * diff * 0.92;
        curr.y -= dy * diff * 0.92;
        curr.z -= dz * diff * 0.92;

        const taper = 1 - j / arm.length;
        const frillAmp = (4 + 10 * taper) * (0.7 + 0.5 * Math.sin(j * 0.95 + this.time * 2.5));
        const stepF = density > 0.78 ? 1 : 2;
        for (let f = -1; f <= 1; f += stepF) {
          const fx = curr.x + f * frillAmp * Math.cos(j * 0.5 + i);
          const fz = curr.z + f * frillAmp * Math.sin(j * 0.5 + i);
          const pz = fz + camDist;
          if (pz <= 30) continue;
          const sc = fov / pz;
          this._pushOp(
            f === 0 ? 9 : 6,
            f === 0 ? 4 : 20,
            cx + fx * sc,
            cy + curr.y * sc,
            pz,
            (7 + taper * 4 + tr[4] * 1.5) * sc,
            clamp((0.2 + taper * 0.65 + tr[4] * 0.25) * (f === 0 ? 1 : 0.7), 0.06, 0.94)
          );
        }
      }
    }

    // Trailing Tentacles (T6 Kit / Pulse + air)
    const tentLen = radius * 0.056;
    const activeTentacles = Math.min(this.tentacles.length, rimPointsX.length);
    for (let i = 0; i < activeTentacles; i++) {
      const chain = this.tentacles[i];
      chain[0].x = rimPointsX[i];
      chain[0].y = rimPointsY[i];
      chain[0].z = rimPointsZ[i];

      for (let j = 1; j < chain.length; j++) {
        const prev = chain[j - 1];
        const curr = chain[j];
        const curl = Math.sin(this.time * 1.7 - j * 0.14 + i * 0.9) * (0.45 + reactive.air * 1.4 + tr[5] * 1.2);
        const curlZ = Math.cos(this.time * 1.4 - j * 0.13 + i * 1.2) * (0.45 + reactive.mid * 1.1);

        curr.vx = (curr.vx + curl * 0.04) * drag;
        curr.vy = (curr.vy + 0.38 + this.pulseValue * 0.25) * drag;
        curr.vz = (curr.vz + curlZ * 0.04) * drag;

        curr.x += curr.vx * dt60;
        curr.y += curr.vy * dt60;
        curr.z += curr.vz * dt60;

        const dx = curr.x - prev.x;
        const dy = curr.y - prev.y;
        const dz = curr.z - prev.z;
        const dist = Math.hypot(dx, dy, dz) || 1;
        const diff = (dist - tentLen) / dist;
        curr.x -= dx * diff * 0.95;
        curr.y -= dy * diff * 0.95;
        curr.z -= dz * diff * 0.95;

        if (density < 0.75 && j % 2 === 1) continue;
        const pz = curr.z + camDist;
        if (pz <= 30) continue;
        const sc = fov / pz;
        const tNorm = j / chain.length;
        const row = 20 + Math.min(3, (tNorm * 4) | 0);
        const glyphIdx = clamp((8 - tNorm * 5) | 0, 2, 10);
        this._pushOp(
          glyphIdx,
          row,
          cx + curr.x * sc,
          cy + curr.y * sc,
          pz,
          (6.2 - tNorm * 2.2) * sc,
          clamp((1 - tNorm * 0.85) * (0.55 + reactive.energy * 0.35 + tr[5] * 0.3), 0.05, 0.92)
        );
      }
    }
  }

  _buildAuroraPolaris(density, reactive) {
    const tr = reactive.tracks || [0, 0, 0, 0, 0, 0];
    const minDim = Math.min(this.width, this.height);
    const spanX = minDim * 0.62 * this.zoom;
    const camDist = 720;
    const fov = 680;
    const cx = this.width * 0.5;
    const cy = this.height * 0.48;

    const cosX = Math.cos(this.rotX - 0.15);
    const sinX = Math.sin(this.rotX - 0.15);
    const cosY = Math.cos(this.rotY);
    const sinY = Math.sin(this.rotY);

    const cols = Math.round(88 * density);
    const heightSteps = Math.round(18 * density);

    for (let t = 0; t < 6; t++) {
      const trackEnergy = clamp(0.28 + tr[t] * 0.72 + reactive.energy * 0.35, 0.2, 1.15);
      const zLane = (t - 2.5) * minDim * 0.12;
      const baseY = (t - 2.5) * 18;

      for (let i = 0; i < cols; i++) {
        const u = i / (cols - 1);
        const x = (u - 0.5) * spanX * 2;
        const wave = Math.sin(u * 5.5 - this.time * (1.2 + t * 0.15) + t * 1.1);
        const z = zLane + wave * 68 + Math.cos(u * 9 + this.time * 0.9) * 26;
        const curtainH = minDim * (0.14 + trackEnergy * 0.18) * (0.65 + 0.35 * Math.sin(u * Math.PI));

        for (let h = 0; h < heightSteps; h++) {
          const v = h / (heightSteps - 1);
          const y = baseY + (0.5 - v) * curtainH + wave * 18;
          if (!this._rotateAndProject(x, y, z, cosX, sinX, cosY, sinY, 1, 0, camDist, fov, cx, cy)) continue;

          const edgeFade = Math.sin(v * Math.PI) * Math.sin(u * Math.PI);
          const shimmer = 0.5 + 0.5 * Math.sin(u * 22 - this.time * 4 + v * 6 + t);
          const lum = clamp(edgeFade * (0.45 + trackEnergy * 0.55) * (0.6 + shimmer * 0.4), 0, 1);
          if (lum < 0.08) continue;

          const row = (t * 2 + ((v * 5 + this.iridescencePhase * 12) | 0)) % 12;
          const glyphIdx = clamp((2 + lum * (GLYPHS.length - 3)) | 0, 1, GLYPHS.length - 1);
          this._pushOp(glyphIdx, row, this._px, this._py, this._ppz, (6.5 + lum * 5.2) * this._pscale, clamp(lum * 0.92, 0.05, 0.95));
        }
      }
    }
  }

  _buildTerraPluvia(density, reactive) {
    const tr = reactive.tracks || [0, 0, 0, 0, 0, 0];
    if (reactive.impulse > 0.38 && Math.random() < 0.35) {
      this.spawnRipple((Math.random() * 6) | 0, reactive.impulse, 60);
    }

    const minDim = Math.min(this.width, this.height);
    const planeR = minDim * 0.48 * this.zoom;
    const camDist = 720;
    const fov = 680;
    const cx = this.width * 0.5;
    const cy = this.height * 0.52;

    const cosX = Math.cos(this.rotX - 0.52);
    const sinX = Math.sin(this.rotX - 0.52);
    const cosY = Math.cos(this.rotY);
    const sinY = Math.sin(this.rotY);

    const gridN = Math.round(48 * density);
    for (let ix = -gridN; ix <= gridN; ix += 2) {
      const ux = ix / gridN;
      for (let iz = -gridN; iz <= gridN; iz += 2) {
        const uz = iz / gridN;
        const rNorm = Math.hypot(ux, uz);
        if (rNorm > 1.0) continue;

        let dispY = Math.sin(ux * 6 + this.time * 1.4) * Math.cos(uz * 6 - this.time * 1.1) * 8;
        let energy = 0.22 + reactive.energy * 0.2;
        let rowPick = ((rNorm * 6 + this.iridescencePhase * 12) | 0) % 12;

        for (let k = 0; k < this.ripples.length; k++) {
          const rp = this.ripples[k];
          const d = Math.hypot(ux - rp.x, uz - rp.z);
          const ringDelta = Math.abs(d - rp.radius);
          if (ringDelta < 0.14) {
            const crest = (1 - ringDelta / 0.14) * rp.alpha;
            dispY -= Math.cos((ringDelta / 0.14) * Math.PI) * crest * 26;
            energy += crest * 0.85;
            rowPick = rp.row;
          }
        }

        for (let t = 0; t < 6; t++) {
          if (tr[t] > 0.05) {
            const ang = (t / 6) * Math.PI * 2;
            const d = Math.hypot(ux - Math.cos(ang) * 0.45, uz - Math.sin(ang) * 0.45);
            if (d < 0.35) {
              const boost = (1 - d / 0.35) * tr[t];
              dispY -= boost * 22;
              energy += boost * 0.7;
            }
          }
        }

        if (!this._rotateAndProject(ux * planeR, dispY, uz * planeR, cosX, sinX, cosY, sinY, 1, 0, camDist, fov, cx, cy)) {
          continue;
        }
        const edgeFade = 1 - Math.pow(rNorm, 3.0);
        const lum = clamp(energy * edgeFade, 0, 1);
        const glyphIdx = clamp((1 + lum * (GLYPHS.length - 2)) | 0, 1, GLYPHS.length - 1);
        this._pushOp(glyphIdx, rowPick, this._px, this._py, this._ppz, (6.2 + lum * 5.2) * this._pscale, clamp(0.16 + lum * 0.84, 0.06, 0.96));
      }
    }
  }

  _buildSwarmCreature(j, dt, reactive, index) {
    j.y += j.driftVy * dt * (1 + reactive.energy * 1.4);
    j.x += (j.driftVx + Math.sin(this.time * 0.4 + index) * 0.015) * dt;
    if (j.y < -0.95) {
      j.y = 0.95;
      j.x = (Math.random() - 0.5) * 2.1;
    }

    const camDist = 720;
    const fov = 680;
    const minDim = Math.min(this.width, this.height);
    const wx = this.width * 0.5 + (j.x * this.width * 0.46) * (fov / (camDist + (j.z - 0.5) * 380));
    const wy = this.height * 0.5 + (j.y * this.height * 0.48) * (fov / (camDist + (j.z - 0.5) * 380));
    if (wx < -120 || wx > this.width + 120 || wy < -120 || wy > this.height + 120) return;

    const worldX = j.x * this.width * 0.46;
    const worldY = j.y * this.height * 0.48;
    const worldZ = (j.z - 0.5) * 380;

    const localPhase = (this.pulsePhase + j.phaseOffset) % 1;
    const sq = squeezeEnvelope(localPhase, 0.18, 0.6) * (0.8 + reactive.sub * 0.4);
    const radius = minDim * 0.14 * j.scale * this.zoom;
    const height = radius * 0.85;

    const cosX = Math.cos(j.tiltX + this.rotX * 0.5);
    const sinX = Math.sin(j.tiltX + this.rotX * 0.5);
    const cosY = Math.cos(this.rotY * 0.6 + index);
    const sinY = Math.sin(this.rotY * 0.6 + index);
    const cosZ = Math.cos(j.tiltZ);
    const sinZ = Math.sin(j.tiltZ);

    const depthFade = clamp(1.1 - j.z * 0.42, 0.16, 0.72);
    const rings = 8;
    const ribs = 22;

    for (let r = 1; r <= rings; r++) {
      const u = r / rings;
      const theta = u * Math.PI * 0.56;
      const rr = radius * Math.sin(theta) * (1 - 0.22 * sq * u);
      const by = -height * Math.cos(theta) * (1 + 0.15 * sq) + height * 0.35;
      const edge = Math.pow(u, 1.5);
      const glyphIdx = clamp((2 + edge * 7) | 0, 1, 11);
      const row = (j.hueOffset + ((u * 4) | 0)) % 12;

      for (let s = 0; s < ribs; s++) {
        const v = (s / ribs) * Math.PI * 2;
        if (!this._rotateAndProject(rr * Math.cos(v), by, rr * Math.sin(v), cosX, sinX, cosY, sinY, cosZ, sinZ, camDist + worldZ, fov, this.width * 0.5, this.height * 0.5)) {
          continue;
        }
        const sx = this.width * 0.5 + (this._rx + worldX) * this._pscale;
        const sy = this.height * 0.5 + (this._ry + worldY) * this._pscale;
        this._pushOp(glyphIdx, row, sx, sy, this._ppz, (5.8 + edge * 2.4) * this._pscale, depthFade * (0.28 + edge * 0.65));
      }
    }

    for (let t = 0; t < 5; t++) {
      const v = (t / 5) * Math.PI * 2;
      const rr = radius * 0.84 * (1 - 0.22 * sq);
      for (let k = 1; k <= 6; k++) {
        const sway = Math.sin(this.time * 2.4 - k * 0.5 + index + t) * (radius * 0.14);
        if (!this._rotateAndProject(rr * Math.cos(v) + sway, height * 0.32 + k * (radius * 0.26), rr * Math.sin(v), cosX, sinX, cosY, sinY, cosZ, sinZ, camDist + worldZ, fov, this.width * 0.5, this.height * 0.5)) {
          continue;
        }
        const sx = this.width * 0.5 + (this._rx + worldX) * this._pscale;
        const sy = this.height * 0.5 + (this._ry + worldY) * this._pscale;
        this._pushOp(3, 21, sx, sy, this._ppz, 5.2 * this._pscale, depthFade * (1 - k / 7) * 0.55);
      }
    }
  }

  _buildAbyssalRay(density, reactive) {
    const minDim = Math.min(this.width, this.height);
    const span = minDim * 0.42 * this.zoom;
    const depthLen = span * 0.72;
    const camDist = 720;
    const fov = 680;
    const cx = this.width * 0.5;
    const cy = this.height * 0.48;

    const cosX = Math.cos(this.rotX - 0.28);
    const sinX = Math.sin(this.rotX - 0.28);
    const cosY = Math.cos(this.rotY);
    const sinY = Math.sin(this.rotY);
    const cosZ = Math.cos(reactive.tiltX * 0.25);
    const sinZ = Math.sin(reactive.tiltX * 0.25);

    const cols = Math.round(72 * density);
    const rows = Math.round(42 * density);
    const wingBeat = this.time * (2.6 + reactive.energy * 1.8);

    for (let ix = -cols; ix <= cols; ix += 2) {
      const u = ix / cols;
      const absU = Math.abs(u);
      const chord = (1 - Math.pow(absU, 1.35)) * 0.85 + 0.15 * Math.cos(absU * Math.PI);
      const flap = Math.sin(wingBeat - absU * 3.1) * (0.28 + reactive.sub * 0.24) * Math.pow(absU, 1.15);

      for (let iz = -rows; iz <= rows; iz += 2) {
        const w = iz / rows;
        if (Math.abs(w) > chord) continue;

        const x = u * span;
        const z = w * depthLen + absU * absU * span * 0.18;
        const y = flap * span * 0.48 + Math.cos(u * Math.PI * 0.5) * -18 * (1 - Math.abs(w));

        if (!this._rotateAndProject(x, y, z, cosX, sinX, cosY, sinY, cosZ, sinZ, camDist, fov, cx, cy)) continue;

        const edge = clamp(Math.pow(absU, 1.8) + Math.pow(Math.abs(w) / Math.max(0.2, chord), 2.4) * 0.65, 0, 1);
        const glyphIdx = clamp((2 + edge * 10) | 0, 1, GLYPHS.length - 1);
        const isSpine = absU < 0.08;
        const row = isSpine ? 14 : (((absU + this.iridescencePhase) % 1) * 12) | 0;
        this._pushOp(glyphIdx, row, this._px, this._py, this._ppz, (7.4 + edge * 4.5) * this._pscale, clamp(0.26 + edge * 0.7 + (isSpine ? 0.3 : 0), 0.12, 0.96));
      }
    }

    const tailPts = Math.round(48 * density);
    for (let t = 0; t < tailPts; t++) {
      const f = t / tailPts;
      const x = Math.sin(this.time * 2.5 - f * 5) * 26 * f;
      const y = Math.cos(this.time * 2.1 - f * 4) * 16 * f + 12;
      const z = depthLen * 0.72 + f * span * 0.95;
      if (!this._rotateAndProject(x, y, z, cosX, sinX, cosY, sinY, cosZ, sinZ, camDist, fov, cx, cy)) continue;
      this._pushOp(clamp((9 - f * 6) | 0, 2, 10), 18, this._px, this._py, this._ppz, (8 - f * 3.5) * this._pscale, 1 - f * 0.78);
    }
  }

  _buildSiphonophore(density, reactive) {
    const minDim = Math.min(this.width, this.height);
    const camDist = 720;
    const fov = 680;
    const cx = this.width * 0.5;
    const cy = this.height * 0.5;

    const cosX = Math.cos(this.rotX);
    const sinX = Math.sin(this.rotX);
    const cosY = Math.cos(this.rotY);
    const sinY = Math.sin(this.rotY);

    const segments = Math.round(130 * density);
    const rings = 14;
    const baseR = minDim * 0.14 * this.zoom;

    for (let i = 0; i < segments; i++) {
      const u = i / segments;
      const spineAngle = u * Math.PI * 5.2 - this.time * 1.4;
      const coilR = baseR * (0.45 + 0.9 * Math.sin(u * Math.PI));
      const sx0 = Math.cos(spineAngle) * coilR;
      const sz0 = Math.sin(spineAngle) * coilR;
      const sy0 = (u - 0.5) * minDim * 0.72;

      const segPulse = 0.65 + 0.35 * Math.sin(u * 18 - this.time * 5 + this.pulseValue * 2);
      const tubeR = baseR * 0.32 * (1 - u * 0.55) * (1 + reactive.sub * 0.3) * segPulse;

      for (let k = 0; k < rings; k++) {
        const a = (k / rings) * Math.PI * 2;
        if (!this._rotateAndProject(sx0 + Math.cos(a) * tubeR, sy0 + Math.sin(a * 2 + i) * 4, sz0 + Math.sin(a) * tubeR, cosX, sinX, cosY, sinY, 1, 0, camDist, fov, cx, cy)) {
          continue;
        }
        const isCore = k % 5 === 0;
        const row = isCore ? 17 : (((u * 2 + this.iridescencePhase) % 1) * 12) | 0;
        const glyphIdx = clamp((4 + segPulse * 8) | 0, 2, GLYPHS.length - 1);
        this._pushOp(glyphIdx, row, this._px, this._py, this._ppz, (7.5 + segPulse * 3.5) * this._pscale, clamp(0.32 + segPulse * 0.58, 0.15, 0.95));
      }
    }
  }

  _buildCombJelly(density, reactive) {
    const minDim = Math.min(this.width, this.height);
    const rx = minDim * 0.21 * this.zoom * (1 - 0.12 * this.pulseValue);
    const ry = minDim * 0.28 * this.zoom * (1 + 0.14 * this.pulseValue);
    const camDist = 720;
    const fov = 680;
    const cx = this.width * 0.5;
    const cy = this.height * 0.48 + this.swimOffset * 0.6;

    const cosX = Math.cos(this.rotX);
    const sinX = Math.sin(this.rotX);
    const cosY = Math.cos(this.rotY);
    const sinY = Math.sin(this.rotY);

    const latSteps = Math.round(38 * density);
    const lonSteps = Math.round(60 * density);

    for (let i = 1; i < latSteps; i++) {
      const u = i / latSteps;
      const phi = u * Math.PI;
      const sinP = Math.sin(phi);
      const cosP = Math.cos(phi);

      for (let j = 0; j < lonSteps; j++) {
        const theta = (j / lonSteps) * Math.PI * 2;
        const isComb = Math.abs(Math.sin(4 * theta)) < 0.18;
        if (!isComb && (i + j) % 3 !== 0) continue;

        const lobeFlare = 1 + 0.1 * Math.pow(u, 2.2) * Math.cos(2 * theta);
        if (!this._rotateAndProject(rx * sinP * Math.cos(theta) * lobeFlare, -ry * cosP, rx * sinP * Math.sin(theta) * lobeFlare, cosX, sinX, cosY, sinY, 1, 0, camDist, fov, cx, cy)) {
          continue;
        }

        const ciliaWave = 0.5 + 0.5 * Math.sin(u * 20 - this.time * (7 + reactive.energy * 6) + j * 0.2);
        const row = isComb ? (((u * 1.5 - this.time * 0.8 + this.iridescencePhase + 10) % 1) * 12) | 0 : 1;
        const glyphIdx = isComb ? clamp((6 + ciliaWave * 7) | 0, 4, GLYPHS.length - 1) : 2;
        this._pushOp(glyphIdx, row, this._px, this._py, this._ppz, (isComb ? 9.5 + ciliaWave * 3.5 : 6.5) * this._pscale, isComb ? 0.5 + ciliaWave * 0.48 : 0.22);
      }
    }
  }
}
