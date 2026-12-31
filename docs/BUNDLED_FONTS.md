# Scrimble bundled document fonts

This Android candidate includes the approved professional type collection: **16 families, 71 static OpenType/TrueType faces**. The checked-in family archives total **9,424,251 bytes** (8.99 MiB); the APK's actual size is verified after packaging. There are no separate regional-language font packs or modified font binaries. All families are supplied with their original OFL notices. Personal-use-only Lavosca and Lacoste Celtic are excluded.

| Family | Faces | Source |
|---|---:|---|
| EB Garamond | 4 | [Upstream](https://github.com/octaviopardo/EBGaramond12/tree/106a4a6d377987459ae5e68673a4570f13b957fb) |
| Libre Baskerville | 4 | [Upstream](https://github.com/impallari/Libre-Baskerville/tree/9852edf75ece3af500a5ec61245f94788c3d4633) |
| Oswald | 3 | [Upstream](https://github.com/googlefonts/OswaldFont/tree/89795261ac9eeb9aa8cd99f43982c4e4b0e53261) |
| Montserrat | 6 | [Upstream](https://github.com/JulietaUla/Montserrat/tree/5dae7a4ef9c0bf9fe48dc54fd1076eefaa0a8c7e) |
| IBM Plex Sans Condensed | 5 | [Upstream](https://github.com/IBM/plex/tree/63f350c122ddcf6d36be39d1a363bb623e45533a) |
| Cormorant Garamond | 4 | [Upstream](https://github.com/CatharsisFonts/Cormorant/tree/b149467f785bc38e5417b68faa2d32bac8d7db5f) |
| Playfair Display | 4 | [Upstream](https://github.com/clauseggers/Playfair-Display/tree/6e115d70ee7ff6ed887babf3829ccd1de65fd2bd) |
| Source Serif 4 | 5 | [Upstream](https://github.com/adobe-fonts/source-serif/releases/download/4.005R/source-serif-4.005_Desktop.zip) |
| Source Sans 3 | 5 | [Upstream](https://github.com/adobe-fonts/source-sans/releases/download/3.052R/OTF-source-sans-3.052R.zip) |
| Source Code Pro | 4 | [Upstream](https://github.com/adobe-fonts/source-code-pro/releases/download/2.042R-u/1.062R-i/1.026R-vf/OTF-source-code-pro-2.042R-u_1.062R-i.zip) |
| Lora | 4 | [Upstream](https://github.com/cyrealtype/Lora-Cyrillic/releases/download/v3.021/Lora.zip) |
| Inter | 5 | [Upstream](https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip) |
| IBM Plex Sans | 5 | [Upstream](https://github.com/IBM/plex/releases/download/%40ibm/plex-sans%401.3.6/ibm-plex-sans.zip) |
| Jost* | 5 | [Upstream](https://github.com/indestructible-type/Jost/releases/download/3.5/Jost.zip) |
| Intel One Mono | 4 | [Upstream](https://github.com/intel/intel-one-mono/releases/download/V1.5.0/intel-one-mono-otf.zip) |
| OpenMono | 4 | [Upstream](https://github.com/anomalyco/openmono/releases/download/v1.002/OpenMono-1.002.zip) |

Pack files use exact official static release/commit binaries, selected without changing their internal names. Jost's original static family name is Jost*; Playfair Display uses the original 1.202 static release. FontTools checks on every chosen face passed for Latin/European accents, static (no variable-axis dependency), unrestricted embedding, unique PostScript names, and kerning on proportional fonts. The three monospaced families deliberately have fixed-width advances. These checks are not a substitute for optical proofing.

The Android CI stages the checked assets into `assets/scribus/fonts/Scrimble/`, verifies every file hash, and verifies the finished APK contains the exact manifest, fonts and license notices. Existing Android asset extraction and `SCFonts::getFonts()` recursively discover the app-private font directory; Fontconfig now also includes the same directory. User fonts remain separate. Nothing is installed system-wide. No desktop font configuration changed.

On phone, test new document text frames, family/style selection, bold/italic, kerning on/off, character and paragraph styles, save/reopen, and PDF export/embedding. Test portrait and landscape. APK building and device tests are distinct; the source-font check alone does not assert phone runtime or visual quality.
