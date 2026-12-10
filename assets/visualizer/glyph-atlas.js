// Pre-rendered GPU-friendly Glyph Sprite Atlas
// Includes Mutable Dreams 2.0 Botanical Luminous palette + Video Reference Iridescent palette

export const GLYPHS = ' .,:;~+-=*x#%@';

export const CHARSETS = {
  classic: { label: 'Classic Density', chars: ' .,:;~+-=*x#%@' },
  matrix: { label: 'IG Block Shade', chars: ' .:-=+*#%░▒▓█@' },
  cyber: { label: 'Terminal 0/1 Tech', chars: ' .·01/+*xX#%$@' },
  brutal: { label: 'Brutalist Poster', chars: ' .|+×#▄▀▒▓█╬■@' },
  botanical: { label: 'Botanical Seeds', chars: ' ·˚~+-=*✿❋#%@✦' },
};

export const PALETTES = {
  botanical: {
    name: 'Mutable Dreams Botanical',
    // Sage -> botanical mint -> warm parchment -> slate sky -> lavender -> coral
    bell: [
      '#3a6158', '#568c7b', '#80aa98', '#b5f3d1',
      '#fffdf5', '#e9d9c6', '#829bb8', '#a58daf',
      '#d98275', '#e6a593', '#70a298', '#4e7c74',
    ],
    canals: ['#8c7640', '#b4a16c', '#dfc788', '#fff2c2'],
    gonads: ['#a64c44', '#d98275', '#f2a89b', '#ffe0d9'],
    tentacles: ['#e9d9c6', '#a58daf', '#70a298', '#314c52'],
  },
  iridescent: {
    name: 'Abyssal Iridescent (Video Match)',
    bell: [
      '#1e6f8f', '#2da6c8', '#52dcff', '#9beeff',
      '#e4f9ff', '#d6d4ff', '#d4a6ff', '#f094e8',
      '#ff80c4', '#ff92a8', '#8cd4ff', '#48c8e8',
    ],
    canals: ['#a85a12', '#d9841e', '#ffb647', '#ffe291'],
    gonads: ['#b82952', '#ef4774', '#ff7aa2', '#ffc2d6'],
    tentacles: ['#ff88b2', '#d668d4', '#8654cc', '#443290'],
  },
  biocyan: {
    name: 'Deep Bio-Cyan',
    bell: [
      '#0e4d68', '#157c9e', '#22b8dc', '#5eeeff',
      '#d8fbff', '#8ef4e0', '#3be0c4', '#22b8b8',
      '#4ed2ff', '#8ae8ff', '#58c4e8', '#1d8fb5',
    ],
    canals: ['#1f8c7a', '#2ec4a8', '#68f2d4', '#c8fff2'],
    gonads: ['#2078c8', '#42a8ff', '#8cd0ff', '#dff4ff'],
    tentacles: ['#72f5ff', '#3bb4e8', '#226ea8', '#133a6b'],
  },
  coral: {
    name: 'Warm Terracotta & Amber',
    bell: [
      '#7a2838', '#b83c4c', '#ef5a64', '#ff927a',
      '#ffe5c4', '#ffbe6b', '#ff8c42', '#ff5e7e',
      '#e84878', '#ff9ab0', '#ffd099', '#d95858',
    ],
    canals: ['#b8640e', '#ea8b1a', '#ffbe44', '#fff0a8'],
    gonads: ['#c8224a', '#ff4268', '#ff7d96', '#ffd2dc'],
    tentacles: ['#ff9c78', '#ef586e', '#a82c68', '#54184a'],
  },
};

function hexToRgb(hex) {
  const clean = hex.replace('#', '');
  const num = parseInt(clean, 16);
  return {
    r: (num >> 16) & 255,
    g: (num >> 8) & 255,
    b: num & 255,
  };
}

export class GlyphAtlas {
  constructor(paletteKey = 'botanical', charsetKey = 'classic') {
    this.cellSize = 24;
    this.fontSize = 15;
    this.scaleRatio = this.cellSize / this.fontSize;
    this.cols = GLYPHS.length;
    this.rows = 24;
    this._lastAlpha = -1;
    this.canvas = document.createElement('canvas');
    this.canvas.width = this.cols * this.cellSize;
    this.canvas.height = this.rows * this.cellSize;
    this.ctx = this.canvas.getContext('2d');
    this.cleanCanvas = document.createElement('canvas');
    this.cleanCanvas.width = this.canvas.width;
    this.cleanCanvas.height = this.canvas.height;
    this.cleanCtx = this.cleanCanvas.getContext('2d');
    this.paletteKey = paletteKey;
    this.charsetKey = charsetKey;
    this._cleanPaletteKey = '';
    this.build(paletteKey, charsetKey);
  }

  setCharset(charsetKey) {
    if (this.charsetKey !== charsetKey) {
      this.build(this.paletteKey, charsetKey);
    }
  }

  build(paletteKey, charsetKey = this.charsetKey) {
    this.paletteKey = paletteKey;
    this.charsetKey = charsetKey;
    const pal = PALETTES[paletteKey] || PALETTES.botanical;
    const charset = (CHARSETS[charsetKey] || CHARSETS.classic).chars;
    const rows = [...pal.bell, ...pal.canals, ...pal.gonads, ...pal.tentacles];

    const ctx = this.ctx;
    const cctx = this.cleanCtx;
    const buildClean = this._cleanPaletteKey !== paletteKey;
    ctx.clearRect(0, 0, this.canvas.width, this.canvas.height);
    if (buildClean) {
      cctx.clearRect(0, 0, this.cleanCanvas.width, this.cleanCanvas.height);
      this._cleanPaletteKey = paletteKey;
    }
    ctx.font = `600 ${this.fontSize}px "JetBrains Mono", "SF Mono", Menlo, Consolas, monospace`;
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';

    const half = this.cellSize * 0.5;
    for (let r = 0; r < rows.length; r++) {
      ctx.fillStyle = rows[r];
      const rgb = buildClean ? hexToRgb(rows[r]) : null;
      const cy = r * this.cellSize + half;
      for (let c = 0; c < this.cols; c++) {
        const ch = charset[c] || ' ';
        const cx = c * this.cellSize + half;
        if (ch !== ' ') {
          ctx.fillText(ch, cx, cy);
        }
        if (!buildClean || c === 0) continue;
        const t = c / (this.cols - 1);
        const rad = 1.6 + t * (half - 2.0);
        const mix = t > 0.45 ? (t - 0.45) * 0.85 : 0;
        const coreR = Math.round(rgb.r + (255 - rgb.r) * mix);
        const coreG = Math.round(rgb.g + (255 - rgb.g) * mix);
        const coreB = Math.round(rgb.b + (255 - rgb.b) * mix);
        const coreAlpha = Math.min(1, 0.55 + t * 0.45);
        const midAlpha = Math.min(0.95, 0.35 + t * 0.58);
        const grad = cctx.createRadialGradient(cx, cy, 0, cx, cy, rad);
        grad.addColorStop(0, `rgba(${coreR}, ${coreG}, ${coreB}, ${coreAlpha.toFixed(3)})`);
        grad.addColorStop(0.36, `rgba(${rgb.r}, ${rgb.g}, ${rgb.b}, ${midAlpha.toFixed(3)})`);
        grad.addColorStop(0.72, `rgba(${rgb.r}, ${rgb.g}, ${rgb.b}, ${(midAlpha * 0.28).toFixed(3)})`);
        grad.addColorStop(1, `rgba(${rgb.r}, ${rgb.g}, ${rgb.b}, 0)`);
        cctx.fillStyle = grad;
        cctx.beginPath();
        cctx.arc(cx, cy, rad, 0, Math.PI * 2);
        cctx.fill();
      }
    }
  }

  resetAlphaState() {
    this._lastAlpha = -1;
  }

  draw(targetCtx, glyphIdx, rowIdx, x, y, sizePx, alpha, cleanMode = false) {
    if (alpha <= 0.02 || glyphIdx <= 0) return;
    const c = glyphIdx < 0 ? 0 : glyphIdx >= this.cols ? this.cols - 1 : glyphIdx | 0;
    const r = rowIdx < 0 ? 0 : rowIdx >= this.rows ? this.rows - 1 : rowIdx | 0;
    const cs = this.cellSize;
    const drawSize = sizePx * this.scaleRatio;
    const half = drawSize * 0.5;

    const clamped = alpha > 1 ? 1 : alpha;
    const qAlpha = ((clamped * 31 + 0.5) | 0) / 31;
    if (qAlpha !== this._lastAlpha) {
      this._lastAlpha = qAlpha;
      targetCtx.globalAlpha = qAlpha;
    }
    targetCtx.drawImage(
      cleanMode ? this.cleanCanvas : this.canvas,
      c * cs,
      r * cs,
      cs,
      cs,
      x - half,
      y - half,
      drawSize,
      drawSize
    );
  }
}
