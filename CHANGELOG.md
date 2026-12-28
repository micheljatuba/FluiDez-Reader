# Changelog

All notable changes to FluiDez Reader are documented in this file.

FluiDez Reader is a maintained fork of [CrossInk](https://github.com/uxjulia/crossink), which is based on [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader). Changes inherited from CrossInk are listed in the [CrossInk changelog](https://github.com/uxjulia/crossink/blob/main/CHANGELOG.md).

## [Unreleased]

## [v28] - 2026-12-28

### Added

- News updates in the background on X4 Pro and X4 Classic (`FLUIDEZ_APP_BACKGROUND_NEWS`). `NewsBackgroundUpdate` runs the download on a low-priority task on core 0, connects to the saved networks without asking, and hands the finished edition to the main loop, which waits while an edition is open in the reader. Home's News row shows the status and its menu can cancel. Auto-sleep waits for the update; sleeping, restarting, USB Drive and every screen that uses the radio stop it first. It falls back to the update screen when there is no saved network, none answers, the clock was never set or internal memory is short.
- Simulator: `FLUIDEZ_SIM_PANEL_MS` gives refreshes the duration of an e-ink panel and logs each one. X4 Pro and X4 Classic builds follow the panel driver: text pages take one pass and the first menu after a book is clean.

### Changed

- X4 Pro and X4 Classic: text pages are drawn in a single pass with the panel's page-turn waveforms instead of a B/W pass followed by a gray one. The display SDK has offered this since v1.6-fluidez20, but the reader never asked for it. `ReaderRefreshScope` now marks the page and everything drawn over it (drawer, light panel, selection, dictionary, notices); picture pages keep the two-pass, four-tone path. Measured by driving the UC8179 driver on a host and adding up its waveforms, not on a device: page turn 620 to about 384 ms, periodic clean 1840 to 680 ms, opening a book from a menu 1840 to 380 ms (UC8179 only; the clean moves to the first page turn).
- `freeink-sdk` moves from `aad0749a` to `f588436f`, the revision CrossInk 2.1 ships. It adds the stock text waveforms, fixes the shadows UC8179 fast refreshes left behind, runs the display bus at 16 MHz, keeps the previous copy of a settings file until the new one is complete, and sends OPDS credentials only to the configured server.
- The version is a single number: `28` instead of `1.6-fluidez28`, tagged `v28`. Release firmware no longer appends the device to it. `OtaVersion` already ranks `v28` above every `1.6-fluidezN`, so installed devices detect it. The upstream base is CrossInk 1.6.
- News: building an edition moved from `NewsUpdateActivity` to `NewsEngine`, which draws nothing. The update screen repaints progress at most every three seconds without waiting for the panel (it used to wait for a full refresh before every story), Back cancels it, and a server that does not answer is dropped after 20 seconds instead of 60 (`DownloadOptions::timeoutMs`).
- `simulator-X3` compiles again (the browser-sync smoke step used touch helpers without a guard), so the button-only Home can be smoke-tested. The FluiDez capture run also checks that the buttons reach every Home item, and `--home-themes` covers the three FluiDez themes, UI scale and Dark Mode.

### Fixed

- Home: a tap opens its target directly. The highlight used to move on touch-down, which cost a full panel refresh that the tapped screen then had to wait for.
- Books: every open drew "Loading", even right before painting the page, which cost a refresh and forced a clean one after it. It now appears only when the book takes more than 0.8 s to open.
- Books: the first open and a layout change refreshed the panel twice with the same "Indexing" notice, half a second each. The second request now keeps the one on screen (`BookLoadingFeedback`).
- Simulator: `HOME` in `FLUIDEZ_SIM_INPUT_SCRIPT` reaches the firmware's Home key handling, as its README says.
- Ghosting: menus only ever used fast refreshes, so shadows of book pages and earlier menus built up. `UiRefreshPolicy` now asks for a clean refresh when a book closes (on X4 Pro and X4 Classic the panel driver also cleans the first full screen opened from a text page) and, between menus, at the reader's refresh frequency (`GfxRenderer::cleanNextRefresh`). X3 menus stay fast, as in `ScreenTransitionRefresh`.
- Home: a cover whose thumbnail cannot be made is tried once per start instead of on every visit, which showed the loading popup and refreshed the screen three times. Books without a cover also keep that state when they return to the recent books after being marked unfinished.
- Home: with News sources configured, the item count left out News, so the buttons stopped one item early and could not select Settings.

### Removed

- The code of the themes that left the picker in v1.6-fluidez26 (Classic, Lyra Extended, Lyra Carousel, Lyra Grade, RoundedRaff, Cover Grid and the Homes of Lyra, Minimal and Dashboard), their strings, and the Library/File Browser swap setting that only those Homes used. Stored theme values still migrate, and the Minimal, Minimal Stats and Dashboard sleep screens stay. `home_carousel_cache*.bin` files left on the SD card are no longer read and can be deleted.

## [v1.6-fluidez27] - 2026-12-28

### Changed

- CI smoke-tests the three selectable themes (Estante, Cartões, Fluxo) instead of Classic and Dashboard, checks that every book Home can select and the News row are on screen, and that every stored theme value migrates. New unit tests cover the Fluxo layout budget, `readingHistoryHasDay` and `news::editionDay` (moved from `NewsStore`).

### Fixed

- Fluxo: with the News row, the week strip and a lead title of two or more lines, "Up next" dropped rows that button navigation could still select, so Confirm could open a book that was not on screen. All rows now fit: gaps tighten first, then the lead title loses lines (`FluiDezFluxoLayout`).
- Theme migration: the settings loader replaced every removed theme with the default before `fluiDezThemeFor` ran, so v1.6-fluidez26 always moved older themes to Estante. The mapping now runs first. Themes already moved by v1.6-fluidez26 cannot be recovered. The two-line file list inherited from Minimal migrates again too.
- Cartões: a three-line title keeps the author clear of the progress bar.

## [v1.6-fluidez26] - 2026-12-22

### Changed

- Theme picker offers only the FluiDez themes (Estante, Cartões, Fluxo). Settings migrate any other stored theme on load (JSON and legacy binary): multi-cover Homes (Lyra Extended, Lyra Carousel, Lyra Grade, Cover Grid) to Cartões, Classic to Fluxo, the rest to Estante (`FluiDezSettings::fluiDezThemeFor`). The other themes' code stays for now.
- FluiDez Homes add a greeting with the weekday and date (once the clock is set), a "this week" strip of the seven days marking reading days from the global reading history (`readingHistoryHasDay`), and a News row with the newest edition's status (`NewsStore::editionDay`). Tapping the row opens today's edition, or the open-or-update choice otherwise. Cartões' tile grows to 600 px to fit the rows; Fluxo shows as many "Up next" rows as fit.

## [v1.6-fluidez25] - 2026-12-01

### Changed

- News editions put every story in its own spine item and TOC entry (`sNN-MM.xhtml`, after its source index `sNN.xhtml`), so the reader's contents list, chapter skip and footer title work per story and turning past a story's end opens the next one. Stories open with the headline and meta, then "« Other stories · Next story »" links (repeated after the text; the last story has no next link); the source index ends with "« Back to the front page". Back maps a story file to its source index and an index to the front page; 1.6-fluidez22/23 editions (one `chapterNN` per source) keep the anchor-based fallback.

### Fixed

- News navigation links no longer sit on the first line of the page, where a tap toggles the top status bar before links are hit-tested, so they did not respond on devices with the status bar at the top.

## [v1.6-fluidez24] - 2026-11-30

### Changed

- News: Home asks whether to open the latest edition or update now when an edition exists (`OptionSelectionActivity` gains `markCurrentOption` for action menus). Editions are one file per day (`Notícias YYYY-MM-DD.epub`); a same-day update replaces it. The story history (`NWH2`) keeps today's links apart from earlier days', so the rebuilt edition holds all of today's stories and "only new stories" leaves out just earlier days' ones (`NWH1` files load as earlier days). Saving an edition removes the other editions from the recent books, so the shelf shows one News book. Edition helpers move to `NewsStore` (`editionPaths`, `latestEditionPath`).

## [v1.6-fluidez23] - 2026-11-30

### Changed

- News stories open with a "« Back to the stories" link that carries the story anchor, so it is the first line of the story's page. In News editions (books under `/Notícias`), a short Back press with no link origin steps up one level: from a story to its source index (pages before the `a1` anchor), from an index to the front page, and only then leaves the book.

## [v1.6-fluidez22] - 2026-11-30

### Changed

- News editions are navigable with links: the front page links each source to its chapter, each chapter opens with an index of its headlines (`#aN` anchors, now including the first story) and a link to the front page, and every story ends with links to its source index and the front page. The reader treats these as TOC chapter jumps, so Back returns to the index.
- News portal suggestions grow to 44 sources in five groups (general news, technology, AI, security, Azure). Each was fetched with the device user agent and parsed with `lib/NewsFeed`; `fullText` is preset where the feed carries only a preview and the story page yields the text. Feeds that are gone (Anthropic, CISA, Microsoft AI), rate-limited (VentureBeat), unparsed (MSRC, Google Threat Intelligence) or preview-only with blocked pages (Dark Reading) are left out.

### Fixed

- `GET /api/news` loads the saved configuration before answering, so the News page shows the sources and options after the store was released (it read the in-memory members directly).

## [v1.6-fluidez21] - 2026-11-30

### Added

- News: a daily edition built on the device from RSS 2.0 and Atom feeds. The web portal's News page (`/news`, `GET`/`POST /api/news`, stored in `/.crosspoint/news.json`) lists up to 16 sources with suggestions, global and per-source topics, stories per source, summary length and editions to keep. Home shows News when sources exist; it reboots into the minimal network boot (`NetworkBootTarget::NEWS`), streams each feed through expat, and writes a stored-ZIP EPUB 3 (with NCX) to `/Notícias`, then opens it. Summaries keep whole paragraphs up to the chosen length and drop captions, "related" boxes, promo lines and "read more" links; Windows-1252 and ISO-8859-15 feeds are accepted. Library in `lib/NewsFeed` with host tests in `test/news_feed`.
- News full text: a per-source "Full text from the site" option (`fullText` in `news.json`) downloads each story's web page and keeps the text of its `<p>` paragraphs, preferring `<article>`, then `<main>`, then the page. `news::ArticlePageExtractor` streams the page with bounded memory, skips scripts, menus, share bars, related boxes, embeds, captions and bylines, decodes Windows-1252 pages, and stops once the article closes or enough text is in (a 1.2 MB g1 page reads about 290 KB). Pages that fail or hold too little prose keep the feed text. Suggestions for BBC and Folha start with it on.
- News "only new stories" (`onlyNew`, on by default): `/.crosspoint/news-history.bin` keeps the CRC-32 of the last 1024 story links (`news::StoryHistory`), and new editions leave those stories out while reading further down each feed. When nothing new remains, the device says so and opens the last edition. Two updates in the same minute no longer overwrite each other.
- News on the Cover Grid Home: the tab bar is now built from a list, and shows News when sources exist.

### Fixed

- OTA updates no longer fail partway through the firmware download. GitHub's asset host ignores the 2 KB TLS `max_fragment_length` request and sends 16 KB records; the OTA download now reserves one full-record buffer (as OPDS book downloads do) instead of allocating and freeing one per record until the heap fragments.

## [v1.6-fluidez20] - 2026-11-18

### Changed

- `freeink-sdk` moves to aad0749a (240 commits): single-pass anti-aliased refreshes and display driver fixes, native USB serial replies that keep moving, connection-owned TLS buffers for bulk transfers, SDMMC at its intended 40 MHz, I2C and GT911 touch fixes, opt-in CFF fonts. FluiDez builds against it unchanged.
- Section caches move to 90 / 0xCB; books reindex once.

### Fixed

Ported from CrossInk `development` up to 2026-11-11 (source commits in each commit message): ESP32-S3 IPC tasks get at least 2 KB of stack, preventing startup crashes after KOReader sync (1990a78f, uxjulia/crossink#938); USB upload pauses and checksum timeouts (88f311be); OPDS book downloads reserve a full TLS record (46f39973); Unicode spaces render as font-relative blanks instead of missing-glyph boxes (20d74368); grouped `<hgroup>` headings (cb58ab50, #940); chapter spacing and transfer scrolling (63a68257, #913); progressive JPEG covers (0a46bcc3, #907); AA preview notice in the font picker (258e1c3b, #917); easier status-bar taps (1d3133ed); Lyra Carousel clear of the menu (83ce9237); runtime font advances rounded once (526bfbfd); Back swipes in Browse Files (77c20ab4, #946); saved titles kept when marking finished (62e86c74, #945); Power-button paging in dictionary definitions (09589918, #911).

Not ported: the 229-file Boox Picco / CrossPoint Sync commit (2c0d7056) and the fixes built on it, custom sleep BMP fitting (e36b25b1, overlaps FluiDez's Screens conversion), the X4 Classic power-shortcut fix tied to CrossInk's button capture (bb63d8f1), clipping, sync, plugin, language and calibration work.

## [v1.6-fluidez19] - 2026-11-17

FluiDez Reader now evolves on its own. CrossInk and CrossPoint stay as references: fixes brought from them are adapted, keep their MIT notices, and are listed here with their source commits.

### Changed

- The desktop simulator lives in `simulator/`, imported from the MIT-licensed CrossInk Simulator (Julia Nguyen) at 4586bee9; its switches and environment variables use the `FLUIDEZ_` prefix, and builds no longer fetch it from GitHub.
- Every SD-card catalog font builds from sources in `lib/EpdFont/builtinFonts/source/` or its own publisher; ChareInk, Lexend Deca, Noto Sans and OpenDyslexic (with their OFL licenses) no longer come from the crossink-fonts repository.
- Settings are saved to `/.crosspoint/fluidez-settings.json`; `crossink-settings.json` is migrated once and left in place.
- KOReader Sync has no default server. Credential config version 3 pins the server an older config was implicitly using.
- Section caches move to 89 / 0xCA; books reindex once.

### Fixed

Ported from CrossInk `development` up to 2026-10-31 (source commits in each commit message): saved Wi-Fi retry (b293e2b2); clipping safety, touch selection and highlights (00015e4d, b980d584, 0e550106, d3b0c96b, uxjulia/crossink#893); KOSync XPath boundaries (71a56038); delayed loading feedback and non-overlapping notices (c781616a, 874c04b4); PSRAM after SD firmware updates on X4 (fadf8462); OPDS feed failure reasons (b5be6ea4); whole words in long paragraphs, nested blocks and below drop caps (8c77f7fa, e3d259fc, 9aed60c8; #844, #886); touch-selectable receive folders (#850); fewer firmware reads and indexing allocations (b44f49b0); centered and aligned chapter ornaments (e86ae91d, 0767a19d; #856); reader fonts after browsing downloads (#855); finer resized sleep images (8cf955fe); NFC upload names and web dialog fixes (95e8dcab, 753e555e, 098d78bb); chapter progress status-bar item (#859); bottom-edge Home swipes, TXT swipe-up Home and frontlight drawer swipe (8a8d0f3f, bfc656ad, 14fe2dd1); reading navigation and touch list actions (59b53529); reader touch controls in settings (#871); hyphenation gaps (67052a77); CrossPoint settings import word spacing (0567d42d); font options above the navigation bar (210c8374); Quick Resume page (#870); protected SD fonts and lower EPUB memory spikes (b4ad07d8); lower idle power (61cc10a4); consistent font preview margins (25c1be13); fewer reading-stat saves (519a9803); escaped EPUB image names in web previews and complete KOReader hash reads (from 72e5c574); stable battery percentages (902e6573, #904); low-memory bookmark loading (53aa4f39, #892); SD-font widths, non-ASCII Wi-Fi names, installed font rows and line-breaking allocations (from 69c98d45). `AtomicFile` comes from CrossInk bb93ef42.

Not ported, because they build on CrossInk features FluiDez does not have or need a newer freeink-sdk: the input capture rework (fe0c9f38), the stats and sync rework, sleep-image shuffle deck (6938f5d4), landscape menu button mapping (e07e3645, 44929540), OPDS TLS reservation and feed memory (46f39973, 1f84b750), USB upload pauses (88f311be), publisher fonts and Adobe deobfuscation, Plugin Hub, SD languages and screen calibration.

## [v1.6-fluidez18] - 2026-10-14

### Added

Cherry-picked from CrossInk `development` and adapted to FluiDez:

- Select Chapter for button shortcuts, Quick Actions, two-finger swipes and edge slides (EPUB and XTC). New persisted values are appended: `SELECT_CHAPTER = 38`, `CHORD_SELECT_CHAPTER = 34`, `LONG_MENU_SELECT_CHAPTER = 27`, and a new last two-finger swipe action.
- Back/Home and Home/Reader for every shortcut surface, including touch devices.
- `menuNavigation`: Directional (default) or Legacy button navigation in Settings and the reader menu.

- Swipe left on File Browser, Library list, and bookmark rows to reveal a delete button, with confirmation before removal (adapted from Uri Tauber, CrossPoint #3712).

### Fixed

- A reader long-press that returns Home no longer opens the FluiDez Home book actions while Confirm is still held.
- The Cover Grid theme is hidden from web settings on devices without PSRAM (CrossInk #826).

Not ported: reader status bar visibility, status text size and per-bar battery style. They build on CrossInk's stats and clippings sync commit (127 files).

## [v1.6-fluidez17] - 2026-10-14

### Added

Features cherry-picked from CrossInk `development` up to 2026-10-08, adapted to FluiDez:

- **Character spacing** in the reader drawer and book settings (-5..+5 half-pixel steps, live preview), and negative word spacing levels (-4..-1). Section caches move to v88 / 0xC9 with the spacing in the header and in each TextBlock, so books reindex once.
- Global and per-book **image grayscale** setting; Night Mode images keep their polarity and midtones (CrossInk #825).
- Finished-book icon in the File Browser and Library.
- Chapter title under the book title in the reader menu, drawer and frontlight panel.
- Publisher EPUB styling: per-word font sizes, initial letters and strikethrough metrics.
- Landscape button menus show the font preview beside the list; touch previews get more room; screen margin previews anchor to the header.

### Changed

- `TouchHeaderBackButton` gains `headerRect(renderer, input, area)` and `contentTop()`, matching CrossInk's API without its per-device screen calibration.
- The frontlight smoke test taps action-bar slots where the panel lays them out instead of at fixed coordinates.

Not ported yet: per-status-bar battery style, which needs CrossInk's status bar visibility and support-info export.

## [v1.6-fluidez16] - 2026-10-13

### Fixed

Stability and performance fixes cherry-picked from CrossInk `development` up to 2026-10-08 (67100e66), adapted to FluiDez names. Upstream features from the same period are not included yet.

- Page turns after finishing a book no longer crash (CrossInk #822).
- Redraws no longer race screen setup, OPDS catalog navigation or settings popups with short notes; KOReader and Nearby progress use each book's render-mode cache.
- Cancelling an OPDS download on low memory no longer crashes when returning to the catalog; HTTPS downloads need less memory as responses grow (CrossInk #836).
- Faster Home after waking or closing a book, chapter indexing, dictionary lookups, cover thumbnails, EPUBs with thousands of chapters, SD font loading and large sleep/boot images.
- The "Sleeping..." toast shows again on the X4 Pro and X4 Classic.
- Incomplete File Transfer uploads are removed after SD write failures, WebDAV replacements keep the previous file on failure, and WebDAV GET streams complete files.
- EPUB: hidden section-break borders are respected, long paragraphs keep their initial publisher spacing, low-memory image sizing retries with framebuffer scratch, and EPUB3 series refinements resolve by collection ID.
- Reading stats: editing dates from the frontlight drawer no longer double-counts the session; turning stats off keeps accumulated time; saved clock and date status-bar slots survive an unavailable RTC.
- Button keyboard tips stay steady and hide when they cannot fit; full-width Wi-Fi failure buttons on button devices.

- Measure the top margin in global screen-margin previews from the bottom of the header bar, removing the extra gap.
- Retry a saved Wi-Fi network found by scanning after the initial automatic connection fails, before asking you to select a network.
- Restore Loading feedback for slow book opens, including cached books, after a 300 ms delay between loading stages; quick opens stay quiet.
- Keep words intact across text chunks in long EPUB paragraphs, including non-Latin text and combining marks (#844).
- Keep touch selection advancing onto the next page when a held finger drifts slightly around the final word.
- Add a touch Select button when choosing the Nearby File Transfer receive folder, including empty folders (#850).
- Center EPUB chapter ornaments inside publisher-styled figures and preserve their spacing beneath chapter titles.
- Preserve publisher centering and alignment for image-only EPUB paragraphs when reader text alignment is overridden (#856).
- Preserve the selected SD reader font when font details temporarily cannot load, and free Download Fonts catalog memory before restoring it (#855).
- Preserve fine detail when fitting oversized high-color BMP sleep wallpapers and boot images by averaging pixels before dithering.
- Make Chapter Progress Percentage available in both reader status-bar slot pickers and web settings (#859).
- Restore bottom-edge swipe up to Home outside books on touch devices, including X4 Pro; ordinary list swipes still scroll and reader gestures stay unchanged.
- Keep serial logs flowing after low-power USB interruptions (Sung-jin Brian Hong, CrossPoint #3737), disable tilt page turning for accelerometer-only sensors (Justin Mitchell, CrossPoint `8fc2b66`), and discard image caches when their final write fails (Uri Tauber, CrossPoint #3918).
- Include currency and letterlike symbols and the minus sign in newly converted latin-ext SD fonts (Stefan VanBuren, CrossPoint #3801).
- Select the current subchapter when opening EPUB Contents, including chapters with many headings (adapted from Uri Tauber, CrossPoint #3946).
- Allow EPUB lines to wrap after dashes without adding spaces or splitting dash runs (adapted from Phạm Bình An, CrossPoint #3883).
- Center footer button hints using their actual font height (Uri Tauber, CrossPoint #3865).
- Avoid extra temporary allocations when navigating Home’s cover grid (adapted from Sung-jin Brian Hong, CrossPoint #3848).
- Clear the retained sleep image when X3 wakes to Home without a restored Quick Resume frame, including with Sunlight Fading Fix enabled.
- Restore Touch Reader Controls in Settings → Controls → Taps & Gestures so reader touch gestures can be re-enabled on the device after being turned off in the web portal (#871).
- Import CrossPoint's normal 100% word spacing as 0 instead of maximum spacing, while preserving saved CrossInk spacing levels.
- Draw damaged SD-font glyphs as blanks and show a one-time warning to reinstall the font (CrossPoint #4091).
- Avoid large contiguous allocations for EPUB chapter anchors without changing background pagination (anchor-storage portion of CrossPoint #4040).
- Keep the last word before a nested EPUB quotation or heading in its original paragraph; existing book layouts rebuild automatically (adapted from yassine-cc, #886).
- Keep words below large decorative first letters intact when EPUB text returns to full width; existing book layouts rebuild automatically (adapted from Uri Tauber, CrossPoint #4173).
- Keep system-folder support files out of Library, including FAT name casing variants, while preserving ordinary TXT and Markdown books and rebuilding existing indexes without deleting source files (adapted from Uri Tauber, CrossPoint #4184).
- Reserve the retained TLS input buffer after sending bulk HTTPS requests, including OPDS book downloads, to avoid later full-record allocation failures when a server ignores the small-record request (adapted from Eszter Schuffert, FreeInk SDK #154 and #155 via CrossPoint #4167).
- Use full refreshes on SSD2677 Sticky displays when previous-frame memory is unavailable, preventing stale black pixels.
- Fix slanted and wrapped EPUB covers from progressive JPEGs on Home and sleep screens (#907).

### Changed

- `freeink-sdk` moves to 1c54128 and the simulator library to 4586bee9, matching CrossInk.

## [v1.6-fluidez15] - 2026-10-08

### Changed

- **Download Fonts** (Settings > Reader > Font Options) uses FluiDez's own font catalog, built from this repository's `sd-fonts.yaml` and hosted in Azure Blob storage (`http://strfluidez001.blob.core.windows.net/fonts/`) by the manual *Build & Publish SD Card Fonts* workflow. It has 29 families, adding Gelasio, EB Garamond, Crimson Pro, Jost and Arimo, and removes the last runtime dependency on CrossInk's servers. Still plain HTTP, which ESP32-C3 readers need.
- Internal names follow FluiDez: the settings, state and web server classes are `FluiDezSettings`, `FluiDezState`, `FluiDezWebServer` and `FluiDezWebServerActivity`; build flags, compile-time switches and CI variables use the `FLUIDEZ_` prefix (for example `FLUIDEZ_APP_CAP_TOUCH`, `FLUIDEZ_BATTERY_DIAG_LOG`, `FLUIDEZ_RELEASE_VERSION`); the `platformio.ini` section is `[fluidez]`. Local `platformio.local.ini` files must use the new names. Data on the reader is untouched: the `/.crosspoint` folder, file formats and saved settings keep their names. The simulator still receives `CROSSINK_VERSION` because its external library reads that name.

### Added

- The Sleep Screen page becomes **Screens**, with a tab for the boot screen as well. The same editor saves boot images to `/bootscreen` and pins them, turning the custom boot screen on, and both tabs can switch to rotating through every image in their folder. `/api/sleep-image` takes `target=boot` and the new `rotate` action, and reports the boot screen's pin, switch and active folder.
- The web portal speaks Portuguese: menus, File Manager, Settings, Fonts and the device page follow the browser language, with a Português/English switch in the footer. A shared `/i18n.js` (about 5 KB gzipped, cached) translates the English text as it appears, including messages the pages build later and `alert`/`confirm` prompts; file names and the technical conversion log stay untouched.

### Fixed

- The Sleep Screen page's empty gallery message spans the whole row instead of wrapping in one grid column.
- cppcheck no longer fails the default and Sticky builds on code from the CrossInk sync (frontlight panel, keyboard feedback, Library filter, OPDS download cancel).

### Changed

- The README opens with the FluiDez themes and the custom sleep screen, with new screenshots. The simulator's `--fluidez-demo` option produces them: Portuguese UI, covers, progress and reading stats on the FluiDez Home captures.

## [v1.6-fluidez14] - 2026-10-06

### Added

- **FluiDez themes:** three native Home layouts with FluiDez's own look, chosen in **UI Theme**. **FluiDez Shelf** (the new default) shows the current book's cover with a progress ring and a shelf of text spines for recent books. **FluiDez Cards** shows a card with the current book, cards for reading time, streak and finished books, and recent covers. **FluiDez Flow** is text-only and reads no cover from the SD card, which makes it the fastest Home. All three share a bottom row of icon buttons whose focused item's full label is shown above it, so long translations are never cut. All three paint progress and stats from data loaded once when Home opens, and generate cover thumbnails only for the covers they show.
- **Sleep Screen page in the web interface** (`/sleep`): pick any picture, frame it, adjust brightness and contrast with a 4-gray e-ink preview, and save. The browser converts it to an 8-bit grayscale BMP at the panel's exact size, uploads it to `/sleep`, pins it and switches the sleep screen to Custom. The page also lists, pins and deletes the images in `/sleep`. New endpoints: `GET`/`POST /api/sleep-image`.
- The Custom sleep screen accepts JPG and PNG photos in the sleep folder or pinned from the web page. Each photo is converted once to a screen-sized BMP under `/.crosspoint/sleep-converted/` and streamed from there afterwards.
- The simulator smoke runner can capture each FluiDez Home layout (`--fluidez-captures <dir>`).

### Changed

- FluiDez Reader is synced with CrossInk `development` at [`6fbc97d1`](https://github.com/uxjulia/crossink/commit/6fbc97d1) (2026-10-01, after CrossInk v1.6.1). This brings in, among others, the Library screen that replaces Recent Books, the five-tab EPUB reader menu on every device, separate top and bottom reader status bars, separate short- and long-press actions for each side button, device-wide and per-book reading-stats tracking, edge gestures on touch readers, the Cover Grid Home theme on PSRAM readers, TTF fonts on ESP32-S3 readers, and faster SD-card reads. The [CrossInk changelog](https://github.com/uxjulia/crossink/blob/main/CHANGELOG.md) lists every change.
- The FluiDez Reader repository history now continues from CrossInk's, so later CrossInk updates arrive as ordinary merges.
- Lyra Carousel now uses CrossInk's Home cache, which stores only cover artwork and draws progress, reading time, the header and menu live. Reading a book no longer invalidates any cached position. It replaces FluiDez Reader's earlier per-book frame cache, which is removed after the first write.
- **Pin to Top** and **Unpin** are available from the Library book actions, and pinned books come first in Library's **Recently Opened** order, as they did in Recent Books.
- The Dashboard Home and sleep screens follow the new reading-stats switches: with tracking off for the device or the book, only progress and Time Left remain, and the all-time footer is hidden.
- Long date formats in the header and in Library date groups use the translated month names.

### Fixed

- Windows builds no longer stop with "Two environments with different actions" once pioarduino shortens long include paths: the build-identity step now only touches `src/util/BuildInfo.cpp` and hands its version defines to the platform's single compile action.
- The SdFat and JPEGDEC patches stay LF on Windows checkouts, so `git apply` accepts them.
- The X4 Pro simulator smoke test drags the frontlight drawer's handle where the theme draws it, so the Classic theme passes as well.
- Two loops flagged by cppcheck in the bookmark and clipping stores use `std::any_of`, keeping the static analysis job clean.

### Notes

- New installs start with **FluiDez Shelf**. Existing installs keep their saved theme. The FluiDez themes use **UI Theme** values 9 (Flow), 10 (Cards) and 11 (Shelf).
- The web interface footer no longer names CrossInk; the credits remain in this changelog and the README.
- The **UI Theme** setting keeps value 7 for Lyra Grid. CrossInk's Cover Grid uses value 8 in FluiDez Reader, so existing installs keep their theme after updating.

## [v1.6-fluidez13] - 2026-10-01

### Changed

- Home navigation and book opening call `ActivityManager` directly, completing the transition away from the temporary `Activity::onGoHome` and `Activity::onSelectBook` wrappers.
- The default theme's recent-book cover rendering is split into focused layout and drawing helpers without changing its appearance or interaction.
- The Calibre plugin, now version 1.1.0, checks every 5 seconds that the connected reader still answers. When the reader leaves Calibre Wireless, Calibre shows it as disconnected after about 15 seconds and reconnects on its own when the screen is reopened. Reopening the screen while Calibre is still connected shows Calibre as connected within a few seconds instead of waiting for the next book.
- Text drawing resolves clipping and screen rotation once per glyph, reducing work when painting menus and book pages. From CrossInk [`8940d64e`](https://github.com/uxjulia/crossink/commit/8940d64eee29718f2c0abc09bc191a334a6c93d9).
- With text anti-aliasing on, a page turn pressed before the current page's text is lightened skips that page's anti-aliasing and shows the next page at once. The page you stop on is still anti-aliased.

### Fixed

- The Status section of the Calibre Wireless screen no longer stays blank. It shows whether Calibre has found the reader, with the computer's IP address, then the book being received with its progress, the last book received or a failed transfer, and how many books arrived while the screen was open.
- The Calibre Wireless receiving line no longer repeats the colon ("Receiving: : book").
- An EPUB chapter load that unexpectedly ends without a chapter shows the indexing error instead of leaving the screen unchanged.

## [v1.6-fluidez12] - 2026-09-30

### Changed

- Font downloads, OPDS catalogs and downloads, and Check for Updates identify themselves with the User-Agent `FluiDez-Reader-ESP32-<version>`. KOReader sync requests are unchanged.
- The installation guide and the user guide are in Brazilian Portuguese and use the reader's Portuguese menu names. The Calibre plugin guide describes only the FluiDez Reader plugin.
- CI and release jobs run on `ubuntu-24.04`, where the builds are validated, instead of `ubuntu-latest`, and use `actions/cache@v6`. The simulator used by the CI smoke tests is pinned to a fixed commit.

### Fixed

- KOReader authentication rejects server responses larger than 4 KB, such as a proxy's HTML error page, instead of running out of memory while the secure connection is open. An incomplete response is reported as a network error. From CrossInk [`56a29f61`](https://github.com/uxjulia/crossink/commit/56a29f61885e96658dd93cc867d6ac9af061e8bb).
- Leaving an EPUB or TXT book releases every rebuildable font cache, including those of fonts used earlier in the session and the built-in fonts' decompression cache, so other screens such as the Home covers get that memory back. From CrossInk [`bc1ef410`](https://github.com/uxjulia/crossink/commit/bc1ef410cfeaded280746d5a796906a6e5d7380e).
- Crash reports from the ESP32-S3 readers (X4 Pro, X4 Classic, and Sticky) keep both cores' registers, backtraces, and running task names, and mark the core that panicked first. Reports from every reader include the firmware ELF SHA256 needed to decode them. From CrossInk [`2dd96fa2`](https://github.com/uxjulia/crossink/commit/2dd96fa22b89c71a9f1f521abe9712c543d00828).

## [v1.6-fluidez11] - 2026-09-30

### Added

- `NOVIDADES.md` describes what each version changes for readers, in Brazilian Portuguese. GitHub release pages open with the version's section, and CI fails when the version in `platformio.ini` has none.
- FluiDez Reader Calibre plugin in `calibre-plugin/`, forked from the [CrossPoint Reader plugin](https://github.com/crosspoint-reader/calibre-plugins). Releases attach it as `fluidez-reader-calibre-plugin.zip`, built by `scripts/build_calibre_plugin.py`, and CI checks that it builds. Besides the automatic network search, it tries `fluidez.local` and the hotspot address `192.168.4.1`, and it also finds readers running earlier firmware. Unlike the CrossPoint Reader plugin, its search on Windows keeps listening when a probe to a closed port is answered with ICMP "port unreachable", which Windows reports as a connection reset on the next receive.

### Changed

- The reader answers at `fluidez.local` instead of `crosspoint.local`, its hotspot is named `FluiDez-Reader` instead of `CrossPoint-Reader`, and it joins Wi-Fi networks as `FluiDez-Reader-<MAC>`. The Calibre discovery reply still starts with `crosspoint`, so the CrossPoint Reader plugin can still find it.
- The Calibre Wireless screen asks for the FluiDez Reader plugin instead of the CrossPoint Reader plugin.

### Removed

- The `v1.6-fluidez8` release, whose Check for Updates crashed the X4 Pro. Its changes are listed under `v1.6-fluidez9`, now the first published FluiDez Reader release.
- Repository files FluiDez Reader does not use: the CrossInk logo images (`src/images/crossink.png`, `crossink-white.png` and `Logo120.h`), the leftover GitHub Agentic Workflows files (`.github/aw/` and `.github/skills/`) and the issue templates, since Issues and pull requests are turned off.
- The AI assistant instructions (`AGENTS.md`, `CLAUDE.md` and `.claude/`) are no longer published. They stay on the maintainer's computer.
- Camera and location metadata from the focus reading photos in the documentation.

## [v1.6-fluidez10] - 2026-09-30

### Added

- Brazilian Portuguese translations for the 132 interface strings that still appeared in English, including Nearby File Transfer, dictionary lookup, touch gestures, frontlight controls, KOReader account sign-up, and the date settings.

### Changed

- Month names in the header date, reading statistics, and the Dashboard follow the interface language, for example "30 set 2026" in Brazilian Portuguese. Short statistics dates put the day first when the chosen date format does, for example "29 Sep" instead of "Sep 29".

## [v1.6-fluidez9] - 2026-09-29

First published FluiDez Reader release. Based on CrossInk development after v1.5.1 (commit [`b0eb0aa6`](https://github.com/uxjulia/crossink/commit/b0eb0aa699a6e8d84828bb5a107737e1c30fb80b)). The inherited changes are listed in the [CrossInk changelog at that commit](https://github.com/uxjulia/crossink/blob/b0eb0aa699a6e8d84828bb5a107737e1c30fb80b/CHANGELOG.md).

### Added

- Five more SD-card font families: Gelasio, EB Garamond, Crimson Pro, Jost, and Arimo. They are built locally with `lib/EpdFont/scripts/build-sd-fonts.py`; see [SD card fonts](docs/sd-card-fonts.md).
- Recent Books can pin up to six books from the long-press menu. Pinned books stay at the top of Recent Books in the order they were pinned, follow Continue Reading on the Home screen, and are kept when older or finished books leave the list.
- Lyra Grid UI theme: Lyra Carousel's icon menu with a 3x2 Home grid of six books (current, pinned, then recent), each with its reading-progress bar and a ribbon on pinned books.
- Holding a Home book cover (or holding Confirm on the selected book in multi-cover themes without touch) opens Pin to Top/Unpin, Mark Finished, and Remove from Recent Books without leaving Home.
- FluiDez Reader identity: a new symbol and Lexend Deca wordmark on the boot and default sleep screens, the Settings version footer, the default device name, and the web portal (logo, page titles, footer, and accent colour). Brand assets and the generator live in `docs/brand/` and `scripts/generate_brand_assets.py`.
- Pushing a `v<version>` tag builds the X3/X4, X4 Pro, X4 Classic, and Sticky firmware and publishes it as a GitHub release, which Check for Updates then offers.
- CI now builds the X4 Pro simulator and runs isolated headless smoke tests with the default, Classic, and Dashboard themes, retaining failure logs.
- Before installing an update, the update screen states that updates are installed at your own risk.

### Changed

- Check for Updates follows FluiDez Reader releases (`micheljatuba/FluiDez-Reader`) and offers a release when its `fluidez` build number is newer (for example `1.6-fluidez10` after `1.6-fluidez9`), instead of treating every FluiDez build of the same base version as current. Release firmware includes English and Brazilian Portuguese.
- Touch readers check for input sooner after the screen has been idle, so a tap is no longer held back by the low-power sleep interval.
- Keyboard, Wi-Fi selection, Nearby transfer and sync, and font download result screens follow Time to Sleep when left idle. The reader still stays awake while scanning, connecting, transferring, syncing, or downloading; unconfirmed typed text is discarded if it goes to sleep.
- Cache clearing, stats backup, clock sync, firmware update, and font download screens no longer keep the CPU at full speed while waiting for input.
- Lyra Carousel shows up to five books (two on each side of the selected cover) instead of three.
- Dashboard stats use shorter, larger labels (for example "Leitura", "Restante", "Previsão") that wrap instead of being cut, and the footer gives each item the width it needs.
- Crash reports, the serial boot log, and the USB device name on X4 Pro and X4 Classic identify FluiDez Reader.

### Fixed

- Check for Updates and KOReader authentication no longer crash and restart the X4 Pro while connecting to Wi-Fi. On the ESP32-S3 readers (X4 Pro, X4 Classic, and Sticky), these screens now get the reader-sized render stack, as in CrossInk ([uxjulia/crossink#762](https://github.com/uxjulia/crossink/issues/762)).
- The update-complete screen wraps the power-on instructions instead of letting them run off the screen, and the Brazilian Portuguese text reads "Pressione e segure o botão liga/desliga para ligar novamente".
- Per-book reading stats survive an SD card failure while replacing the stats file, and Delete Book Stats also removes the unfinished copy.
- Dashboard Home and sleep screens no longer draw long stat labels over the cover or let stats, title, chapter, and footer overlap or leave the screen; the layout is computed from measured text and shrinks or drops the least important parts only when space runs out.
- Portuguese Dashboard screens show "Restante" instead of the English "Time Left", and the Brazilian streak label reads "12 dias seguidos".
- Lyra Carousel Home screens refresh cached books after changing the UI language, UI scale, or front-button mapping, after firmware updates, and when a book's title or author changes.
- The sleep countdown starts when long downloads, cache clearing, and other blocking work finish, so their results stay visible for the full Time to Sleep period.
- Quick Lock and consumed shortcuts now retain the main loop's normal waiting and idle CPU power-saving policy instead of spinning through early returns.
- Web file manager navigation preserves folder names containing percent signs instead of decoding them twice.
- EPUB metadata renaming recognizes EPUB 3 creator role refinements and no longer selects a tagged translator instead of the author.
- Upload results distinguish optimized files, originals sent after optimization failures, and failed transfers, retaining warnings when the file list refreshes.
- Simulator smoke-test timeouts now preserve captured diagnostics instead of dropping the simulator log.
