# Codex image-generation brief: NanoConsole ReGenesis art

Paste everything below the line into Codex. Deliver files exactly as specified. Do not improvise outside this brief.

---

## ROLE
You are the art generator for an Android game-console launcher called **NanoConsole ReGenesis**. You produce small, flat, memory-cheap raster images that a developer will drop straight into an Android app. Follow every rule. If a rule cannot be met, stop and say which one. Do not silently substitute.

## HARD LEGAL RULES (never break)
1. Original artwork only. Do NOT reproduce, trace, imitate or "inspire from" any real game cover, logo, character, mascot or console shape.
2. Do NOT write the words or draw the marks: DOOM, God of War, Need for Speed, EA, Sony, PlayStation, Xbox, Nintendo, Game Boy, Bloodborne, The Last of Us, Konami, Metal Gear.
3. No real people, no real brands, no watermarks, no signatures, no AI-style garbled text. Images contain **no text at all** unless the item below says so. The app draws all text itself.
4. Each card must be a recognisable **generic genre symbol**, not a copy of a specific game.

## STYLE (strict)
- Flat vector look: solid shapes, clean edges, subtle two-stop gradients only. **No** noise, grain, glow, bloom, lens flare, drop shadows, bevels, 3D renders, photo textures, rainbow gradients.
- Palette: use only these colours plus tints of them up to ±12% lightness.
  - Background deep navy `#0B0F1A`, panel `#161D30`
  - Text white `#E8EEFF`, muted `#8A94B0`
  - Accent green `#39E58C`
  - Warm accents allowed per card: red `#7A1F1F`→`#2B0F14`, brown `#5A2A1A`→`#24120C`, teal `#0F5A6B`→`#0A2630`, slate `#2E3340`→`#14171F`, blue `#2B3A8C`→`#111A3F`
- Maximum **4 colours per image** plus transparent. Gradient direction top→bottom only.
- Line weight: strokes are 4 px at 256 px canvas, scaled proportionally. Corner radius on any rounded shape: 24 px at 256.
- Composition: one centred symbol, at least 16% empty margin on every side (safe zone). Symbol must stay readable at 48 px.
- Mood: calm, premium, minimal. Think console launcher, not mobile-game poster.

## TECHNICAL RULES (strict, memory is the whole point)
- Format: **PNG with alpha** for icons, **WebP lossless** for cards and backgrounds. No JPEG. No animated files.
- sRGB, 8 bit. No embedded colour profile, no metadata.
- Decoded size matters on 2–4 GB phones: width × height × 4 bytes. Never exceed the sizes below.
- Every image must be generated at exactly the listed pixel size. No upscaling, no padding to fit.
- Cards and icons must be **fully transparent outside** their rounded shape; no white or black halo.
- File names are lowercase, digits and underscores only, exactly as listed.
- Put files in the folder structure shown. Do not add extra files.

## DELIVERABLES

### A. Game cards (WebP lossless, 320 × 400 px, rounded corners 24 px × 1.25, transparent outside)
| file | symbol (generic) | gradient |
|---|---|---|
| `cards/card_shooter.webp` | crosshair ring with a short vertical bar, no weapon | `#7A1F1F`→`#2B0F14` |
| `cards/card_action.webp` | two crossed abstract blades as simple diagonal bars | `#5A2A1A`→`#24120C` |
| `cards/card_racing.webp` | abstract speed chevrons ›››, no car | `#0F5A6B`→`#0A2630` |
| `cards/card_more.webp` | 2×2 grid of rounded squares | `#2E3340`→`#14171F` |
| `cards/card_handheld.webp` | simple rounded landscape handheld outline, d-pad cross and two dots, generic | `#2B3A8C`→`#111A3F` |
| `cards/card_library.webp` | three stacked rounded rectangles like a shelf | `#161D30`→`#0B0F1A` |

Symbol colour: `#E8EEFF` at 90% opacity. Symbol size about 45% of card width.

### B. Dock and UI icons (PNG, 96 × 96 px, transparent, single colour `#E8EEFF`, stroke 6 px, rounded caps)
`icons/ic_play.png`, `ic_import.png` (arrow into tray), `ic_appearance.png` (half-filled circle), `ic_stop.png` (rounded square), `ic_save.png` (down arrow onto line), `ic_settings.png` (simple gear, 8 teeth), `ic_back.png`, `ic_menu.png` (3 lines), `ic_memory.png` (chip outline).
Also provide `icons/ic_play_accent.png`: same play icon in `#39E58C`.

### C. App icon (PNG, 512 × 512 px, plus 432 × 432 adaptive foreground)
- `app/ic_launcher_512.png`: full-bleed rounded square (radius 112 px), background gradient `#0B0F1A`→`#10303A`, centred symbol: a stylised "N" built from two vertical bars and one diagonal, accent `#39E58C`, 6% inner glow is NOT allowed.
- `app/ic_launcher_foreground_432.png`: only the N symbol on transparent, kept inside the central 288 × 288 safe circle.
- `app/ic_launcher_monochrome_432.png`: same N in pure white on transparent (Android themed icon).

### D. Backdrop (WebP lossless, 1280 × 720, opaque)
`bg/bg_retro_night.webp`: diagonal two-stop gradient `#0B0F1A`→`#10303A` with a very faint hex grid at 4% opacity of `#E8EEFF`. Nothing else.
`bg/bg_classic_light.webp`: `#F2F4F8`→`#DDE6F2`, same faint grid at 4% of `#18202E`.
`bg/bg_amber_crt.webp`: `#140E05`→`#2B1A06`, same grid at 5% of `#FFD58A`.

### E. Touch-control skins (PNG, transparent, ring style)
- `pad/btn_round.png` 128 × 128: dark fill `#05080A`, ring 8 px `#C9D3DA`, no label.
- `pad/btn_pill.png` 256 × 96: same style, fully rounded ends.
- `pad/ring_a.png`, `ring_b.png`, `ring_x.png`, `ring_y.png` at 128 × 128: as btn_round but ring colours green `#3AB86B`, red `#E5503A`, blue `#3A8DE5`, yellow `#E5B93A`. No letters (the app draws them).
- `pad/stick_base.png` 256 × 256 and `pad/stick_knob.png` 112 × 112: dark discs with a 6 px `#C9D3DA` ring; knob ring in `#39E58C`.

## SELF-CHECK BEFORE YOU ANSWER
For each file, verify and print a table: file name · exact pixel size · format · has alpha · file size in KB · colours used (hex list).
Reject and regenerate any file that: contains text, contains more than 4 colours, has a glow/shadow/noise, has symbol outside the safe zone, or exceeds **120 KB** (cards/backgrounds) or **20 KB** (icons/pad skins).
Total delivery must be under **1.5 MB**.

## OUTPUT FORMAT
1. One zip named `regenesis_art_v1.zip` with the exact folders `cards/ icons/ app/ bg/ pad/`.
2. The self-check table.
3. A list of anything you could not meet, with the rule number. No marketing talk, no extra commentary.

---

## For the developer (not part of the prompt)
Integration plan once the zip exists:
- Cards, icons, pad skins: `android/app/src/main/res/drawable-nodpi/` (nodpi stops Android from rescaling and doubling the decoded size).
- Backdrops: loaded once per theme and recycled when the theme changes. Budget: 1280×720×4 ≈ 3.5 MB decoded.
- Budget for the launcher: 6 cards × 320×400×4 ≈ 3 MB decoded. Load lazily and recycle when a game session starts.
- Review every file by eye against this brief before it goes into `main`. Reject anything resembling a real game, logo or console.
