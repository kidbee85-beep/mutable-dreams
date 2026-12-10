# Mutable Dreams 2.5 corresponding source

Released 10 December 2026, by Kid Bunka. Firmware build 3C8B3D31 / identity FM-1_710020500 / SHA-256 732081bd3a85aa4b631b1706f66cb60832e943bfd8c305108fc7dee1d077dab2.

The app/base files are byte-identical to compiled input 647d6e13a55f69b9f8bd1a7eba99b44bed093931 and the curated 9ff7b3a snapshot. Later changes concern public documentation, packaging, metadata and web presentation. The qualified firmware was not rebuilt. A rebuild is a new artifact, not a claim of bit reproducibility. BUILDING-2.5.md records the actual 2.5.0-dev build invocation used for these published bytes.

The source archive contains application, platform, original DSP notices, presets, web templates, tests, tools, authored assets and build instructions. The SDK/toolchain is external; see BUILDING.md. No private Git history, bank backups, user configuration, raw personal captures or private generation receipts are published. The optional bootloader is separate from this application update.

Selected original DSP retains MIT notices; the combined app is GPL-3.0 and the platform retains MPL-2.0 and other original notices. Sarmiento renderer/logo permissions are documented separately in docs/Visualizer-Sarmiento-Permission.txt. See Release-Notes-2.5.md and docs/Release-Qualification-2.5.txt for scoped measurements and pending final-build newer-board confirmation.

The firmware GPL statement does not relicense the separately supplied Sarmiento browser renderer (`assets/visualizer/glyph-renderer.js`, `glyph-atlas.js`) or supplied logo. Those retain their project-specific permission, creator rights and notices; see `assets/visualizer/NOTICE.txt` and `docs/Visualizer-Sarmiento-Permission.txt`.

The SOURCE-SHA256 ledgers describe the frozen snapshot inside the source archive, rather than later publication-only README/metadata edits. See docs/CURRENT-DOWNLOADS.md for current aliases and retained versions.

This gh-pages branch deploys the website and retains historical files. For the canonical 2.5 build tree use [main](https://github.com/kidbee85-beep/mutable-dreams/tree/main) or the [exact 2.5 source ZIP](https://github.com/kidbee85-beep/mutable-dreams/releases/download/v2.5/Mutable-Dreams-2.5-Source.zip). [Build instructions](https://github.com/kidbee85-beep/mutable-dreams/blob/main/BUILDING-2.5.md).
