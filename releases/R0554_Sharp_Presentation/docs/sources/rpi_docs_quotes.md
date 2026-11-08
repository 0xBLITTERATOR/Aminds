# R0554 — the Raspberry Pi documentation, read verbatim from its source (ADR-0058 A4.2)

**How it was read.** `github.com/raspberrypi/documentation`, commit `21d772e7ee022e36a8f43c3ee75e20ca359fb832` (2026-11-05). It was cloned on 2026-11-08 with a sparse checkout of `documentation/asciidoc/computers` and read with `sed` and `grep`. This replaces the relayed reading of Gate 1, which came from a fetch subagent (Gate 2 finding 5). The published page `legacy_config_txt.html` is built from these files.

**`legacy_config_txt/legacy.adoc:1-5`:**
> == Legacy options
>
> The `config.txt` options described here don't work with Raspberry Pi OS _Bookworm_ and later, and are no longer officially supported.
>
> However, they remain documented here as they can still be of benefit to you if you're doing bare-metal development.

**`legacy_config_txt/video.adoc:159`:**
> These values are valid if `hdmi_group=1` (CEA):

In the table that follows, each cell is on its own line.

| `video.adoc` lines | hdmi_mode | Resolution | Frequency | Screen aspect |
|---|---|---|---|---|
| 273-276 | 19 | 720p | 50Hz | 16:9 |
| 345-348 | 31 | 1080p | 50Hz | 16:9 |

**`scaling_kernel`:** `grep -rl scaling_kernel documentation/asciidoc/computers` finds **0 files**. The option is undocumented in every `config.txt` page, current and legacy, of the checked-out tree. That is what R-SCALEK-UNSRC registers.
