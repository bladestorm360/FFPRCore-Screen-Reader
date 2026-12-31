# Release procedure

## V1.2.1, December 30

V1.2.1 covers the Steam versions of all six games. Players can use Windows
setup to install or update their selected games, or use the complete manual
installation ZIP. The package includes the pinned runtime libraries,
navigation data, notices, and both readme formats.

[V1.2.1 was published as Latest](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/tag/v1.2.1)
at 2026-12-31T02:07:07Z. Release 504792959 and the annotated
`v1.2.1` tag resolve to source `dcfabab171abd96e1edbb1bbb7ed9114960973aa`.
The authenticated draft and anonymous public downloads matched both scanned
archives. The public asset check also verified all nine earlier releases and
their assets.

| Installation option | Asset ID | Bytes | SHA-256 |
| --- | ---: | ---: | --- |
| Windows setup ZIP | 975365708 | 26,931 | `08ff8d79638a3779affb64e4dcc4181eb703f2bf43b1ca8ad874567ab03b39c1` |
| Manual installation ZIP | 975365712 | 11,890,397 | `0328949e904fe04ab968c563a13be5f8af4c9f8efd30940c0104d91646155de9` |

All 304 canonical targets compiled under the two-slot, 2 GB and 25 percent
CPU contract, with one worker per job. The clean configuration checked 649
source, project and resource paths. The canonical suite and all 14
supplemental checks passed in the portable snapshot. The final supplemental
fixture change verified the Surgate destination listing without changing any
canonical suite input. The FFVI Storyline replay passed 485 checks and 597
production legs with zero worker-native calls. The focused FFVI raft cues
passed source and timing checks. Their gameplay confirmation remains open.

The 32,893,952-byte DLL has SHA-256 `ac855af6a1c215ccf30ed0cd350207f6e26795bc361e1bb0772b1bb49076179d`.
The isolated smoke host resolved all 47 exports, and the bundle verified 28
files and 79 embedded resources. Defender 1.469.44.0
reported no threats and all hashes matched across the 32 files consisting of
both ZIPs and their contents. The exact installer fixture passed 34 assertions,
including fresh install, upgrade from V1.2 and rollback. An anonymous test
against public Latest passed all 29 assertions. All installer tests used
disposable game layouts without launching a game.

Evidence is in `build_check/v121_20261230`.

## V1.2, December 11

The owner confirmed completing FFI through FFV with the mod. Missing animation narration
from the final Exdeath event through the ending and credits, and missing
on-demand descriptions for Neo Exdeath's four target regions, remain in the
[description queue](re/VISUAL_DESCRIPTIONS_20261119.md#queued-december-11-ffv-exdeath-finale-and-ending).

The release covers all six games. The audited keyboard additions since V1.1
are Ctrl+M for the current map description, Alt+M for terrain in FFV and FFVI,
and Ctrl+I for the visible monster on a Bestiary detail page. The controller
defaults are unchanged. The README and its plain-text companion cover all
three shortcuts. The existing Windows setup is compatible because the setup
source and runtime dependency locks match V1.1.

[V1.2 was published as Latest](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/tag/v1.2)
on December 12 at 02:05:57 UTC. Release 479078155 and the annotated tag
`v1.2` resolve to source `28c07b39a712604e20b3e61e7990c43ea5ba94a9`.
The release account helper reused the established Git credential. The
authenticated draft and anonymous public downloads matched both archives.
All eight earlier releases and their assets were preserved.

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| Complete mod ZIP, 868189152 | 11,175,106 | `641216744522bd401f2f67771cbaf40dd4f6b5b73369ed71bc67a715a8861564` |
| Windows setup ZIP, 868189151 | 26,931 | `08ff8d79638a3779affb64e4dcc4181eb703f2bf43b1ca8ad874567ab03b39c1` |

All 299 targets compiled under the resource limits. A clean CMake
configuration verified 642 source, resource and project paths inside the
checkout. The default regression suite and 14 supplemental checks passed
in a repository snapshot with no games or native research archives. The
aggregate Storyline replay passed for all six games. The FFIII physical
replay covered 391 production route legs. The separate FFIV Troia fixture
remains a simulated-state discrepancy in the
[playability record](TESTING.md#december-11-ffiffiv-campaign-completion).
This release added no gameplay changes to address that fixture.

The DLL is 29,826,560 bytes with SHA-256
`b4883b3aa900e960cd3f374e593cbfdd9689c6907e8bd8c98dbf892bc68ab14a`.
The isolated smoke test resolved all 47 exports. The complete bundle
verified 28 files and 79 embedded resources. Defender 1.465.51.0 reported
zero detections or changed hashes across both ZIPs and their contents,
32 files in total. The exclusion query was protected and no local
code-signing certificate was available. The installer passed 29 assertions
against the local archive and again against the anonymous public Latest
release. Both runs used disposable fixtures.
Evidence is in `build_check/v12_20261211`.

## V1.1, November 28

The release covers the current six-game mod and the separately packaged
Windows setup. The final FFV navigation pass covers the sunk Tower of Walse,
Torna Canal's ship requirement, the cave switch and return exit, the
Wind Shrine warp, and the Istory Falls current crossings. Manual route
readout preserves new obstacle attempts while a prior step settles.
The player guide records that enemy appearance
descriptions are included and that most expected automatic animation cues
have not played in reported testing.

The complete 287-target compile and all original release checks ran within
the 2 GB and 25 percent CPU resource limits. After the full build reached
the browse fixture, the suite resumed from that exact command with the
updated count of 77 true pushbacks and a separate check for all six Istory
Falls crossings. The deployed DLL hash remained unchanged.
Verification passed 75 FFV story-contact assertions, 57 story route legs, 68 Istory
Falls route legs, the Torna Canal and native obstacle checks, 9,305 native
name checks, 73 embedded resources, and the 47-export isolated smoke. The
animation fixture exercises actor displacement, changed tile frames,
flicker, and authored watch deadlines. In-game audibility remains unconfirmed.

The final FFV install verified 22 deployed hashes and 23 protected file
states. Its DLL is 22,176,256 bytes with SHA-256
`5655bf7e5b66a24c5df8e604d660a958ec810e6992875ec8a438206de7704678`.
Defender definitions 1.463.507.0 reported no threats for the 22 local payload
files or the 32 exact files in the release scan, including both archives.
All scanned hashes remained unchanged. The exclusion query was protected,
and no local signing certificate was available.

[V1.1 was published as Latest](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/tag/v1.1)
on November 28 at 17:28:40 UTC. Release 461730846 and annotated tag
`v1.1` resolve to source `9e90be92aa340ea0937cb09a5752f0c44cc637cc`.
The authenticated draft and anonymous public downloads matched both
verified archives. All seven earlier releases and their assets were preserved.

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| Complete mod ZIP, 805383710 | 8,919,844 | `c921fc77122a4cad332f4f37d8a1f56f57e3f9653b74d61b810d8506f3347fde` |
| Windows setup ZIP, 805383702 | 26,931 | `08ff8d79638a3779affb64e4dcc4181eb703f2bf43b1ca8ad874567ab03b39c1` |

The installer passed 29 assertions with the packaged release and again
against the anonymous Latest release. The fixtures covered fresh install,
update, skip when current, rollback and uninstall without launching a game.
Evidence is in `build_check/v11_20261128`, including the build and resumed
check receipts, exact-payload scans, public download hashes, and FFV install
receipt.

## V1.0 preparation, October26

Status: complete, Closed. Source/tag/ZIP published and public download verified.
Human request: deploy the checked beacon fix in
closed FFIII, then prepare release1.0 through this established public-release
procedure. The beacon deployment is complete/all132 payload hashes and144
protected entries verified; its source milestone is Closed. Mallet/Items reading
was user-confirmed correct and needs no battle/menu correction.

One active system is release preparation. Checkpoints: R1 freeze current verified
features, update1.0 metadata and player guide; R2 canonical build/smoke, complete
locked dependency ZIP, exact payload/outer-archive security checks; R3 review and
commit/push the intended mod-only diff, annotated tag, verified draft upload and
download, publish; R4 final records, remote source and clean-tree acceptance.
Expected effort30-45 minutes with publication/scan uncertainty reported if it
overruns. No feature refactor, game launch/probe, dependency update, history rewrite
or replacement of any earlier release. Closed feature interfaces remain preserved.

Version changes are1.0.0.0 in both PE fields/strings and V1.0 in the boot stamp.
Player controls are checked against the existing input/controller owners and
current verified feature records. README/TXT include storage, visible ally status,
equipment comparisons, locked doors, reciprocal remote exits and continuous/full
HRTF beacon behavior, with gameplay and intermittent-lag limits retained.

The existing public user-owned bladestorm360/FFPRCore-Screen-Reader repository
was verified as ID1414637134, master, with push permission. Six earlier releases
are snapshotted and v1.0 does not exist. Their tags/assets/history remain intact.
Evidence/recovery/scope ledger:build_check/v10_20261026/. Prior source/DLL/install
and exact security evidence remain in build_check/beacon_movement_20261026/.
Public source/tag/ZIP delivery follows the standing prepare-release convention
and the user's previously explicit publication approval for this named repository.

Scope checked at resume and before R1: all source behavior is the completed
candidate. Only release metadata and necessary documentation/packaging evidence
change. No additional feature or speculative repair becomes a release dependency.

R1/R2 complete:334 runtime source files match the verified deployed beacon
candidate; the only two runtime changes are exact version/build-stamp substitutions.
Current intended content was reviewed as mod-owned code, metadata, tests and
documentation; no raw commercial-game source/analysis, credentials, logs, saves
or settings are added. Native source-bearing evidence remains external to Git.
Documentation has no code-body fences; genuine short operating commands remain.
History/remotes are preserved; this is not a full historic-blob compliance claim.

Canonical build/all offline checks pass:8275 native names/0 missing,141 used/
348 defined/0 undefined wiring,47 proxy exports. Isolated smoke passes forwarding,
boot and logger. All67 embedded resources (49data/18sounds) retain their verified
source identities. PE is x64, numeric/string versions1.0.0.0, ASLR/NX/high-entropy
VA enabled and truthful mod publisher/proxy description retained. No game launch
or new gameplay confirmation. Sol owns implementation/review/verification; no
delegation. Existing known-issue and listening records remain in TESTING.md.

Prepared folder/ZIP: releases/Final Fantasy Pixel Master Core Screen Reader V1.0.
7-Zip creation/test plus independent CRC, exact28-file single root, source/folder/
archive byte equality, README/TXT conversion, complete SHA256SUMS and pinned
Prism0.18.3/SDL/OpenAL Soft1.25.2/HRTF data/notices all pass.

- DLL:10993152 bytes; SHA25635a59650e5d86cfded076263d5f2b58c7352eaf218ca3a861ee83af1f03565e4.
- ZIP:6199100 bytes; SHA256a3b3c385bb446f0746cdcd14f9ee0ddb8e037604bc950b75f042f98eb795419f.

Enabled/current Defender1.461.211.0 scans the final outer ZIP and all28 contained
files together:29 exact staged files, no threats, zero matching detections and
unchanged hashes. The signed installed Microsoft scanner is verified. Exclusion
query remains denied/unverified; no code-signing certificate is available and
payload DLLs remain unsigned. Download-origin/reputation, other scanner acceptance
and protected-policy visibility remain untested; no security setting was changed.
Official Microsoft signing and MpCmdRun guidance rechecked October26; links and
limits remain in [security/distribution](SECURITY_AND_DISTRIBUTION.md).

The user's requested deployment happened before release preparation: all six
installed beacon DLLs are ea355feca25bf1c7bad59630a2c994ec0fb711a1c3cdd8d75fab111742c64079.
The release candidate differs only in version/build metadata; packaging does not
write game folders or change installed dependencies/preferences. Prior failed
compiles, partial deployment refusal and recovery remain archived. Scope checked
before R3: only the reviewed current mod-only candidate and requested new v1.0
publication are allowed; preserve all six older releases and existing history.

### V1.0 publication and closure

Published [V1.0](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/tag/v1.0)
October26 at20:34:54 UTC; public API confirms Latest, draft=false and
prerelease=false. Annotated v1.0 resolves locally/remotely to tested source
074641016fbcb2cb6c48168446c75c654d23a590. Master was pushed normally; final
documentation follows that tagged source without changing the package.

Release424738576/asset679391553 were verified as a draft before publication:
tag/title/notes, one ZIP, size6199100 and GitHub SHA256 digest all match. The
authenticated draft download and anonymous public download both match the local
scanned ZIP byte for byte. All six older releases retain IDs, titles, notes,
source targets, publication dates and asset identities/content metadata.

Player download:
[Final.Fantasy.Pixel.Master.Core.Screen.Reader.V1.0.zip](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/download/v1.0/Final.Fantasy.Pixel.Master.Core.Screen.Reader.V1.0.zip).
GitHub normalizes filename spaces to periods; the internal single folder keeps
the requested spaced name. DLL/archive hashes are unchanged from the scan above.
No automatic approval-review rejection or new permission request blocked this
release; standing public-source/tag/ZIP authorization was honored.

Scope checked at acceptance: R1-R4 complete, closed feature interfaces preserved,
no optional implementation work added. Source/release milestones Closed at
v1.0/source0746410; further refactoring needs a human-scoped follow-up. Existing
gameplay/listening/native timing gaps remain in TESTING.md. Sol completed the
work without delegation or game launch/control/probe. Evidence in
build_check/v10_20261026/ includes scope/source/staged reviews, canonical reports,
smoke, package/PE/resources/feature coverage, exact ZIP/payload scan, source/tag
pushes and draft/public downloaded copies/verification. Final verification records
the documentation HEAD, remote branch/tag and clean tree. Prior recovery remains.

## Maintained procedure

When the user says **prepare release X.X**, complete this procedure through the public
GitHub release and uploaded ZIP. The user's October 13 instructions establish that
convention and authorize committing, pushing and publishing the requested release.
Repository renaming is a separate, one-time operation and is not part of this procedure.

Use the existing user-owned repository, branch and named remote. Check the worktree,
remote ownership/visibility, existing tags/releases and current project instructions
first. Preserve existing work/history and do not silently replace a published release.

Use the [release account tool](../tools/github_release_account.py) for GitHub
release actions. It asks Git's existing credential helper for the same
account used to push this repository and provides it only to the GitHub CLI
process that needs it. Run `python -B tools/github_release_account.py check`
before staging a release. When GitHub CLI is outside PATH, supply its
installed location with `--gh` before the command name. Use `inventory` to
record earlier releases and assets. The tool checks the owner, repository ID,
default branch and push permission. A separate GitHub CLI login is unnecessary.
[GitHub CLI environment documentation](https://cli.github.com/manual/gh_help_environment).

1. Update the user-authorized player README from the actual keyboard/controller bindings.
   Keep the individual FF1-FF5 mods' concise Purpose, Known Issues, Install, Keys and
   Credits layout. Include I to describe mod-menu settings. Generate ReadMe.txt from the
   final Markdown and verify their content agrees.
2. Set FILEVERSION/PRODUCTVERSION and both strings in src/version.rc, and kBuild in
   src/dllmain.cpp. Preserve native architecture and dependency versions.
3. Run `build.bat` for the complete build and the offline regressions backed by
   repository data. Run `smoketest.bat` for the isolated proxy, boot and logger
   checks. Both run without a game installation. Gameplay confirmations are in
   [TESTING.md](TESTING.md).

   The Mt. Kolts and South Figaro checks validate the checked-in data during the
   standard build. The native-evidence phase additionally checks their pinned
   source captures. The guide authoring checks share the current localized text
   used by the game build.
4. Prepare a folder with the requested release name, containing the mod and all required
   runtime dependencies, notices and both README formats. Use the already-installed
   7-Zip through the complete-bundle command, substituting the requested version/name:

   python tools/make_release.py 0.9 --bundle-name "Final Fantasy Pixel Master Core Screen Reader V0.9" --include-prism --sevenzip "C:/Program Files/7-Zip/7z.exe"

5. The named folder and identically named .zip are created under releases. Existing
   artifacts are never overwritten. 7-Zip creates and tests the zip; byte/hash inspection
   verifies one top-level named folder and its exact payload.
6. Independently inspect ZIP CRCs, the exact file list, README/build-byte equality,
   SHA256SUMS.txt and pinned dependency hashes. Check x64 DLL version metadata. Record
   the results and DLL/archive hashes here. If artifacts must be regenerated, preserve
   the old folder/ZIP in a clearly named archive inside releases before rebuilding.
7. Review the intended source/documentation diff, commit it and push the existing branch
   to its named remote. Generated build directories, local logs, release files and raw
   commercial game investigation data remain ignored; distribute the ZIP as a release
   asset. Verify the pushed source commit and create/push an annotated vX.X tag at it.
8. Write concise release notes with installation instructions, README link and ZIP
   checksum. Use the release account tool's `draft` command with the verified tag,
   title, notes file and one `--asset` per verified ZIP. Check the draft's tag,
   title, asset names, sizes and digests with `view`. Use `download` to verify each
   uploaded ZIP's SHA-256 in an ignored local directory. Use `publish` only after
   those checks pass. Check the public release URL and download hashes anonymously.
   If publication fails, preserve the verified package and report the exact step.
9. Record the release URL, tag/source commit, final hashes and verification here and link
   the current record from CODEX_MEMORY.md. Commit/push any final documentation record,
   then verify the worktree is clean and the remote branch contains the final commit.
   Give the user a short release link and completion report.

`build.bat` and `build_local.bat` use the checkout and a Windows C++ and Python
toolchain. The DLL, offline regressions, smoke test and release packaging use
the checked-in navigation data and locked runtime dependencies. They can run
without Steam, game installations, UnityPy or reverse-engineering archives.
`deploy.bat` installs the verified payload into the selected game folders.

### Native research checks

After building the mod and tests, run `build.bat --native-evidence` to revisit
source assertions that require local IL2CPP exports, game assets, archived
native analysis or installed game binaries. This command uses the same resource
limits as the ordinary build. The all-six Storyline replay, route fixtures and
catalog checks that use checked-in data run in the normal build. Keep game
source and raw extraction inputs outside Git.

## Windows setup package

The reusable x64 Windows installer is separate from the core payload ZIP.
Run `python -B scripts/run-build.py -- pwsh -NoProfile -File installer/build.ps1 -Tests`
to compile the installer and its headless checks. Launch
`out/checks/ffpr_installer_check.exe` with a new disposable workspace directory
to exercise current stable GitHub metadata and the real payload. For an
offline rerun, supply the verified ZIP path, tag, and SHA-256 after the
directory. Use the bounded runner for the fixture. No part of this workflow
starts a game or writes to a Steam installation.

Run `pwsh -NoProfile -File installer/package.ps1` to create the setup ZIP.
It contains the executable and its player install guide. Check the final
ZIP and both contained files against the staged hashes and scan those exact
three files before distributing. Public release publication continues through
the versioned release procedure above.

Setup uses the latest stable release from the project repository. Continue
publishing complete bundles under the existing
`Final Fantasy Pixel Master Core Screen Reader V<version>` name and `v<version>`
tag. The DLL version must match the tag. The release asset must expose a
GitHub SHA-256 digest, and the ZIP must match the current complete bundle
layout. Runtime lock changes require a compatible new setup build. A normal
mod update with matching runtime locks reuses the same setup executable.
[GitHub release metadata and asset digests](https://docs.github.com/en/rest/releases/releases?apiVersion=latest).

Setup discovers Steam libraries by app ID and checks the expected executable.
Check and equal-version installs read only the latest metadata and the local
version. Missing and older versions share one verified download per action.
Install selections are processed independently. Each game owns one rollback
record under `.ffpr-setup`. A write-ahead record and exact file hashes let
Rollback restore an interrupted change as well as undo a completed operation.
Uninstall preserves shared SDL3 files and restores any private files the
installer replaced. Manual uninstall removes the positively identified proxy.
Setup works at the current user's permissions and uses ordinary file
operations on the known game paths. Existing development deployment scripts
remain clients of the local build workflow.

## Complete V0.9 payload

- hid.dll: shared mod for all six games, including built-in MinHook and embedded map/data resources.
- SDL3.dll and SDL3_LICENSE.txt.
- MinHook_LICENSE.txt.
- ReadMe.md and its plain-text ReadMe.txt copy.
- .ffpr-deps/prism/prism.dll: locked official Prism 0.18.3 x64 runtime, unchanged.
- .ffpr-deps/prism/LICENSES: all eleven upstream license/notice files from prism.lock.json.
- .ffpr-deps/prism/SOURCE.txt: corresponding-source commit and upstream package attribution.
- SHA256SUMS.txt: checksums of every other payload file.

The user's explicit request to include all dependencies authorizes Prism redistribution
inside this release bundle. This supersedes the earlier mod-only packaging scope for this
release. It does not change normal build/deploy behavior: those verify Prism read-only and
never install/copy/repair/upgrade it. The separate install_prism.bat remains the only managed
installer. Packaging does not copy machine-specific installation receipts, settings, saves,
logs, game binaries, old Tolk wrappers or SDK/build tools. Speech loads the relative packaged
Prism path directly; consumer installation is copying the supplied contents into the game
folder, with no Python or separate dependency download.

The positional-only legacy make_release.py command remains mod-only for separately
installed prerequisites and preserves its offline separation regression. Complete player
releases use the explicit bundle command above.

## Initial V0.9 preparation record, October 13

Requested name: Final Fantasy Pixel Master Core Screen Reader V0.9.
Version resource: 0.9.0.0. Sol implements/reviews the release; no delegation or game launch.
Canonical V0.9 build and all offline regressions pass: 7,077 native-name checks/zero
missing, 122 used/327 defined action/query names/zero undefined, 47/47 proxy exports.
Isolated DLL smoke passes forwarding/boot/logger; no game was launched. PE metadata
verifies x64 and matching file/product 0.9.0.0, all-six description and Prism attribution.
The README keys were checked against current input registry/router/review/menu sources;
the plain-text conversion matches the final Markdown, including I and all credits.

Prepared folder: releases/Final Fantasy Pixel Master Core Screen Reader V0.9.
Archive: releases/Final Fantasy Pixel Master Core Screen Reader V0.9.zip.
7-Zip created and tested the 4,085,783-byte ZIP. Independent ZIP CRC, exact 20-file payload,
README/build-byte equality, manifest and every pinned Prism file hash all pass.

- DLL SHA256: `0aa1cc1578a2ffbb9ab82f1686360dc4637902fdbd6ff706dadfe85814cf110c`.
- ZIP SHA256: `ee4edadcf78b29c854b13a45d484cc3032695cb47adae74dd9727ddc433928dd`.

The release DLL differs from the user-confirmed installed 0e717ab build only in version/
build metadata, not feature behavior. This packaging operation did not modify game folders
or existing Prism installs. All-six direct gameplay coverage remains as recorded in TESTING.md.
Release assets are retained locally under the ignored releases folder; no public release
or upload was created. Source version/README/packaging changes are maintained in Git.

## One-time repository rename, October 13

The user subsequently requested public release publication and the repository name
FFPRCore-Screen-Reader. GitHub and the local source folder now use that name. GitHub
repository ID R_kgDOVFGmTg, public ownership bladestorm360, master history and source commit
22961bb were preserved. The named local remote is FFPRCore-Screen-Reader and points to
https://github.com/bladestorm360/FFPRCore-Screen-Reader.git. Git status and fsck confirmed
the completed local move; empty old-folder residue was removed after verifying it held
no files or reparse points. Active project/catalog links and player source URL were repaired.
Installed Prism receipt identity FFPR-screen-reader is deliberately unchanged for compatibility.

The old CMake cache/build output is retained in build_pre_repo_rename_20261013; a fresh
canonical build uses the new absolute source path. The initial folder/ZIP above is retained
in releases/archive_before_repo_rename_20261013. Rebuilt release assets use the corrected
README source link. These rename/recovery steps do not recur in the standard procedure.

## V0.9 rebuilt package and publication, October 13

The final folder/ZIP uses the requested name Final Fantasy Pixel Master Core Screen Reader
V0.9 under releases. Fresh canonical build and all offline regressions pass from the renamed
source: 7,077 native names/zero missing, 122 used/327 defined wiring names/zero undefined,
47/47 proxy exports. Isolated smoke passes forwarding/boot/logger. PE is x64 with file/product
version 0.9.0.0. No game launch, game-folder deployment or dependency install occurred.

7-Zip created and tested the 4,085,836-byte ZIP. Independent checks pass ZIP CRCs, the exact
20-file payload, source DLL/README bytes, the complete checksum manifest and pinned Prism
runtime/licenses/source notice. The corrected source URL and I setting help are in both
README formats; all credits are retained. Feature behavior matches the user-confirmed
0e717ab build, with release version/build metadata updated.

- DLL SHA256: `868dda2a88ab6382cf90dfe4e6b8d9e939b2eef0cfd1cef57abb26776bcca273`.
- ZIP SHA256: `c1e595403df3789e11a4fe2ace20217c075709c873bda739a723dc1aec8efb17`.

Published [V0.9](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/tag/v0.9)
at 2026-10-13 21:05:47 UTC. The annotated v0.9 tag resolves locally and remotely to release
source commit `8f40fad8ce999e5b459e68c3181e376b05217ff2`, pushed to master before upload.
GitHub's asset name normalizes spaces to periods:
[Final.Fantasy.Pixel.Master.Core.Screen.Reader.V0.9.zip](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/download/v0.9/Final.Fantasy.Pixel.Master.Core.Screen.Reader.V0.9.zip).
The folder inside the ZIP retains the exact requested release name.

The draft asset was downloaded and its SHA256 matched the verified local archive before
publication. Public release API verification confirms draft=false, prerelease=false,
uploaded asset state, the matching 4,085,836-byte size and SHA256 digest, and the final
v0.9 download URL. Repository identity remains R_kgDOVFGmTg and visibility remains public.
The release was marked Latest. Sol completed implementation/review/verification and
publication independently; no delegation. Final publication records are committed/pushed
after the release source tag without changing the tagged code or distributed bytes.

## V0.9.1 preparation and publication, October 13

The user requested committing/pushing the exit fixes, then preparing release 0.9.1.
Fix commit `535476111b5f59e928f50e7d6a9eeb283b44fbed` was pushed to the existing
FFPRCore-Screen-Reader master before release preparation. Remote ownership, public
visibility, repository ID R_kgDOVFGmTg and the existing V0.9 release were verified;
no V0.9.1 tag/release existed. V0.9 is preserved.

Release name: Final Fantasy Pixel Master Core Screen Reader V0.9.1.
The README retains the concise player controls/install/credits layout, updates the
version and describes reachable world triggers and nearest-exit grouping. Its
plain-text companion matches the final Markdown. All credits and pinned dependency
versions remain. FILEVERSION/PRODUCTVERSION and both resource strings are 0.9.1.0;
the boot stamp is V0.9.1. Feature behavior matches the exit-fix commit above.

Canonical build and every included offline regression passed: 7,077 native-name
checks/zero missing, 122 used/327 defined wiring names/zero undefined and 47/47 proxy
exports. The South Figaro audit checks 178 exits with zero failures; 2,293 sampled
autowalk routes pass. Isolated smoke passed export forwarding, normal boot and
logger startup without crash/fastfail. PE metadata confirms x64, file/product
0.9.1.0 and the correct product/description. No game was launched or probed.

Prepared folder: releases/Final Fantasy Pixel Master Core Screen Reader V0.9.1.
Archive: releases/Final Fantasy Pixel Master Core Screen Reader V0.9.1.zip.
7-Zip created/tested the 4,098,050-byte, 20-file bundle. Independent validation passed
CRC checks, the exact file list, folder/archive/source byte equality, README
conversion, the complete checksum manifest, every locked Prism runtime/license
hash, corresponding-source notice and x64/build-stamp checks.

- DLL SHA256: `296720b643a3d2612a61128ae12333044f38d748e4e4eed833a064c7bf07cd8e`.
- ZIP SHA256: `edca4f9c370437e89aa4e073bf1d54b50043d9ad29002034a2df5ae538d471a0`.

Local evidence: `build_check/v091_build_console.txt`, `v091_smoke_console.txt`,
`v091_version.json`, `v091_package_verification.json` and the independent verifier
`verify_v091_package.py`. Installed games retain the preceding functional exit-fix
DLL `24C1EF06A7E7153CADB8249D0C8FEE06324FB6E46C751320C0CC97E037E692B5`;
release preparation does not deploy or install dependencies. The new navigation
changes remain offline verified with gameplay confirmation pending, including
the explicitly listed [script/state limits](re/MAP_EXITS.md#offline-coverage-and-explicit-limits).
Sol handled review/verification and release preparation independently.

Published [V0.9.1](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/tag/v0.9.1)
at 2026-10-13 23:29:46 UTC and marked Latest. Annotated v0.9.1 resolves locally
and remotely to release source commit `131235b93cd7becd583502af3fa3a936ddacd585`,
pushed before upload. GitHub normalizes spaces in the asset name:
[Final.Fantasy.Pixel.Master.Core.Screen.Reader.V0.9.1.zip](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/download/v0.9.1/Final.Fantasy.Pixel.Master.Core.Screen.Reader.V0.9.1.zip).
The folder inside the archive retains the requested release name.

Draft tag/title/source, one uploaded asset, size and digest were checked. The
uploaded draft ZIP was downloaded into `build_check/v091_remote_verify/`; its
SHA256 exactly matched the independently verified local ZIP before publication.
Public API verification confirms draft=false, prerelease=false, the expected
source/tag/download URL, uploaded asset state, matching 4,098,050-byte size and
SHA256 digest, and Latest=v0.9.1. `v091_draft_verification.json` and
`v091_public_release.json` retain these receipts. Final publication records follow
the tagged release source without changing its code or distributed bytes.


## V0.9.2 preparation and publication, October 14

User explicitly requested Prepare release v0.9.2. Existing repository ownership/public
visibility, ID R_kgDOVFGmTg, master and named FFPRCore-Screen-Reader remote are verified.
Upstream and local history agreed before preparation; no v0.9.2 tag/release existed.
V0.9 and V0.9.1 are preserved. This release incorporates the October 14 shared targeting,
menu/details/Esper/party/save fixes, separate Navigation audio, selected-target refresh-wait
bypass, FF3/FF6 manual boarding policy, FF6 flight owner correction and signed bake repair.
Detailed implementation, prior Luna work/review, confirmations and pending gameplay checks
remain in FOLLOWUP_2026_10_14.md, TESTING.md and the linked investigation records.
Release preparation/review/verification is by Sol, without further delegation.

The player README retains the concise Purpose/Known Issues/Install/Keys/Credits layout,
updates V0.9.2, documents native 2/3 numbered pages versus Q footer/panel toggling,
current buffers, U removal and manual airship boarding/pending flight confirmation.
ReadMe.txt agrees with the final Markdown; attribution and all pinned dependencies remain.
FILEVERSION/PRODUCTVERSION and both resource strings are 0.9.2.0; boot stamp is V0.9.2.
Feature behavior matches the final deployed 189CFD... follow-up, with release metadata
changed. Release preparation does not modify game folders or install dependencies.

Canonical build passes every included regression, 6,724 native-name checks/zero missing,
121 used/316 defined wiring names/zero undefined and 47/47 proxy exports. Isolated smoke
passes forwarding, boot/logger and normal exit. Independent PE checks confirm x64,
numeric/string file/product 0.9.2.0 and correct product/all-six description. No game launch
or runtime probe occurred. Gameplay-confirmed cases remain distinct from offline checks.

Prepared folder: releases/Final Fantasy Pixel Master Core Screen Reader V0.9.2.
Archive: releases/Final Fantasy Pixel Master Core Screen Reader V0.9.2.zip.
7-Zip creates/tests the 4,081,872-byte, 20-file complete bundle. Independent verification
passes CRCs, exact single-root payload/file list, source/folder/archive byte equality,
README conversion, checksum manifest, every locked Prism runtime/license hash,
corresponding-source notice, x64 and build/version metadata.

- DLL SHA256: `a777f34b3f265b6d653af93c791a0513268db273ca3673cfbf35638a712c352b`.
- ZIP SHA256: `1ac6fdf9b2ceaca245f720c4f2d4bf1665b45eea9f56e68f63445c3a34d594d9`.

Local evidence: build_check/v092_build_console.txt, v092_smoke_console.txt,
v092_version.json, v092_package_verification.json and verify_v092_package.py.
Installed games retain the user-tested follow-up DLL
`189CFDEE77C64AB0FCAFC2DCB41B7A885F4D33A7554C6CC64CA4BF67A1731E9A`.
Publication verification and tag/source commit are recorded below.


Published [V0.9.2](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/tag/v0.9.2)
at 2026-10-14 18:35:19 UTC and marked Latest. Annotated v0.9.2 resolves locally and
remotely to release source commit `d0a7a478b37bd08092fc83e7571db04a23b3d845`, pushed
before upload. Its tag object is 504ecad32e50adcdbb3485a2dd36c32ae16e677e. GitHub
normalizes spaces in the asset name:
[Final.Fantasy.Pixel.Master.Core.Screen.Reader.V0.9.2.zip](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/download/v0.9.2/Final.Fantasy.Pixel.Master.Core.Screen.Reader.V0.9.2.zip).
The folder inside the archive retains the requested release name.

Authenticated draft inventory verified release ID 413052831, tag/title/source and one
uploaded asset with the expected size/digest. GitHub's tag endpoint omits drafts, so
verification used the existing draft from the authenticated inventory rather than
creating another release. The draft ZIP was downloaded into build_check/v092_remote_verify;
its SHA256 matched the independently verified local archive before publication.
Public API verification confirms draft=false, prerelease=false, Latest=v0.9.2, expected
source/tag/download URL, uploaded asset state, 4,081,872-byte size and SHA256 digest.
Receipts: v092_draft_release.json, v092_draft_verification.json, v092_public_release.json
and v092_latest_release.json under build_check. Final publication records follow the
release source tag without changing tagged code or distributed bytes.


## V0.9.3 preparation and publication, October16

User requested release 0.9.3 after the battle-opening speech correction. Verified
user-owned public repository bladestorm360/FFPRCore-Screen-Reader, ID R_kgDOVFGmTg,
master and named remote. Published 0.9–0.9.2 are preserved; no v0.9.3 tag/release
existed. All pending source/data/documentation changes since 0.9.2 are included:
soundscape/HRTF/custom sounds, independent masters/volume memories and beacon modes,
control cleanup/full remapping/alternative keymaps, safe teleport, autowalk native
modes and transition cancellation, floor objectives/labels/events/chest state,
FFII targeting/shop speech, results notification option, formations and diagnostics.
Earlier bounded Luna work and Sol reviews remain recorded in the feature records;
Sol alone performed this opening fix, recurrence analysis, integration and release.
No new agent/runtime probe/game launch/control or dependency install occurred.

The own FFII recurrence trace caught 243 ms wall time within result reset and larger
unobserved intervals. Full intermittent stall cause remains OPEN; user reports
current autowalk appears good and continues remap testing. Opening condition text
now bypasses action pairing only during its synchronous native producer, so it
queues before formation and the first native turn. Explicit Control still stops
speech. Both held stick Y directions follow the physical positive-up convention.
Details: [opening/native/order](re/BATTLE_ENTRY.md), [stall evidence/limits](re/STALL_2026_10_16.md),
[binding contract](INPUT_BINDINGS.md), [remaining gameplay checks](TESTING.md).

Canonical build/all offline checks and isolated DLL smoke pass: 6,872 native-name
checks/zero missing, 119 used/323 defined names/zero undefined, 47/47 proxy exports.
Opening producer/pairing and real front end/worker/fake SDK order, central mute,
Control cancellation, all eight held stick directions, CPU/wall diagnostics,
queue/lock overload and prior route/controller/audio/results regressions pass.
Selected owner CPU sampling adds 0.932 us/frame warm fixture average; ordinary timing
adds 0.045 us/call. These do not certify actual game-frame/audible response or identify
the intermittent stall. Numeric/string x64 file/product version 0.9.3.0 and boot
stamp V0.9.3 are independently verified. README controls/known issues/credits reviewed;
ReadMe.txt exactly agrees with its final Markdown conversion.

All six games were closed before recovery/deployment of this tested build.
Installed hashes match; SDL matches; pinned HRTF, Prism, INI and waypoint checks are
unchanged. Recovery/protected-file receipts: build_check/v093/{recovery,before_deploy.json,after_deploy.json}.
No save or game-binary change. Release preparation separately packages existing
locked dependencies; deployment did not install/upgrade/repair Prism.

Folder/ZIP: releases/Final Fantasy Pixel Master Core Screen Reader V0.9.3[.zip].
7-Zip creates/tests the 5,876,783-byte complete bundle. Independent verification
passes CRCs, exact 28-file single-root payload (including the eight OpenAL Soft
runtime/HRTF/license/source-notice files), source/folder/archive byte equality,
README conversion, full SHA256 manifest, locked Prism and HRTF payload hashes,
corresponding-source attribution and x64 version/build metadata. The previous 20-file
release inventory is historical; 0.9.3 explicitly includes the private HRTF payload.

- DLL SHA256: `db672780e4317fee3a4fb047d9bf99118e7773623ffe823e27fc543a3b9a6f88` (9,712,640 bytes).
- ZIP SHA256: `8f147dfebcc16994dfc0ea5a14495ce0d8999abc5a63549a92346991f465639a`.

Evidence: build_check/v093_build_console.txt, v093_smoke_console.txt, v093_version.json,
v093_package_verification.json, verify_v093_package.py and v093/final_checks.
Gameplay confirmation is separate from these offline/package checks.


Published [V0.9.3](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/tag/v0.9.3) at 2026-10-16T19:30:46Z and marked Latest.
Annotated v0.9.3 resolves locally and remotely to release source commit
`9298f14407f6a28fbfd14a9a3a37294e916f19da`; tag object `aff940527797eeb87a4a417db84a3b0f33620e10`.
The branch/source was pushed before the annotated tag and draft upload. Prior
releases/tags/history remain intact.

The authenticated draft inventory verified unique release ID 415310275,
tag/title/source and its single uploaded asset. The uploaded draft ZIP was downloaded
to build_check/v093/remote_verify/draft.zip; its SHA256 exactly matched the verified
local 5,876,783-byte archive before publication. Public API checks confirm draft=false,
prerelease=false, Latest=v0.9.3, the same release/asset IDs, uploaded state, expected
source/tag and SHA256 digest. GitHub normalizes the asset filename to
[Final.Fantasy.Pixel.Master.Core.Screen.Reader.V0.9.3.zip](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/download/v0.9.3/Final.Fantasy.Pixel.Master.Core.Screen.Reader.V0.9.3.zip);
the folder inside the ZIP retains the requested spaced release name.

Receipts: build_check/v093/{draft_release.json,draft_verification.json,public_release.json,
public_verification.json, verify_remote.py}. Final documentation records follow the
tagged source without changing tagged code, installed DLLs or distributed bytes.
Sol completed release verification/publication independently; no further runtime
probe/game control or dependency install. Intermittent stall cause remains open.


## V0.9.3 replacement preparation, October16

The user first held release work for baseline testing, then withdrew the navigation
initialization report (default control layout) and explicitly requested finishing the
current class-summary/exact-exit fixes, committing/pushing, and overwriting V0.9.3.
Other bugs are deferred. [All-six source/native evidence](re/BASELINE_FIXES_2026_10_16.md).

FFI's creation Class field now reads its native rendered text instead of reconstructing
it through master dictionaries. All-six native/schema/naming-adapter audit found that
only I exposes this class-choice summary. Shared transition routing, browse planning
and exit eligibility now use the selected x/y, with no sibling/footprint substitution.
Both fixes preserve native owner/thread, presentation/event guards, transport/layer
and live-state semantics. No fallback to native route searching or game-data write.

Canonical build/all regressions and isolated smoke pass: 6,864 native names/zero
missing, 119 used/323 defined wiring names/zero undefined, 47/47 proxy exports.
The actual creation reader covers four slots, six classes/localized names, changed
class, visibility/bounds and no master invoke. All-six exact-goal checks cover 8,710
transition cells; actual worker routes cover 571 world exits and all six Cornelia
west/east triggers, plus existing cross-floor/vehicle/state/trap/cancel checks.
Two fixture-only issues (missing speech stub, then a non-trigger corridor coordinate)
were corrected from actual production API/bake evidence; final checks all pass.
The complete game baseline and audible behavior remain unconfirmed; no game launch,
control, runtime probe or new delegation was performed. Sol owns this correction.

All six games were closed; installed DLLs were recovered, then the tested correction
deployed/hash-verified. SDL matches; HRTF/Prism/settings/waypoints unchanged. Recovery
and before/after receipts: build_check/v093_rebuild_20261016/. Source metadata remains
0.9.3.0 with a refreshed boot compile stamp. README and plain text agree.

The original 5,876,783-byte folder/ZIP is preserved inside
releases/archive_v093_original_20261016 with its verified original SHA256
8f147dfebcc16994dfc0ea5a14495ce0d8999abc5a63549a92346991f465639a.
Original public metadata is retained in the investigation folder. Prior source/history
is preserved, including an archival reference to the original annotated tag.

The replacement folder/ZIP retains the exact V0.9.3 name. 7-Zip and independent checks
pass CRCs, exact 28-file single-root payload, source/folder/archive byte equality,
README conversion, complete manifest, locked Prism/HRTF runtime/data/notices/source
attribution, x64 and numeric/string version 0.9.3.0. No dependency install or upgrade.

- Replacement DLL SHA256: `fab8c9650055d7f3a51eb654905339ab2c28e4c2553737fc098cf40af27a52e7` (9,708,032 bytes).
- Replacement ZIP SHA256: `02b2505d133a75141f6aae8dead8f139a6e8cb6480418442abebd4cfc9c82280` (5,874,232 bytes).

Verification scripts/reports and final checks are in build_check/v093_rebuild_20261016.
Original publication evidence above is historical and is superseded by this explicitly
authorized replacement. Exact source/tag, remote download and publication verification
are recorded below. The remaining intermittent stall cause stays open.


Replacement publicly verified at 2026-10-16T20:21:02Z. The existing
[V0.9.3 release](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/tag/v0.9.3) retains release ID 415310275 and Latest status,
with one uploaded 5,874,232-byte replacement asset ID 648509278.
The original release was not deleted. Its source and annotated tag object are preserved
at `v0.9.3-original-20261016` (object `aff940527797eeb87a4a417db84a3b0f33620e10`,
source `9298f14407f6a28fbfd14a9a3a37294e916f19da`). The original local folder/ZIP also remains archived.

Corrected annotated v0.9.3 is object `359c20630279a053735f807b43eddcb5281b6196`, resolving locally/remotely to
source `5b2b9165435293f6c1db5913a4ae6e4e0ef40411`. Its exact old-tag lease protected against concurrent
replacement; master was pushed normally without rewriting branch history. The user
explicitly authorized replacing this published version. Release notes tell earlier
V0.9.3 users to download again and replace their files.

The replacement public ZIP was downloaded into
build_check/v093_rebuild_20261016/remote_verify/rebuilt.zip. Its SHA256 matches the
independently verified local archive exactly. Public checks verify source/tag,
backup tag/source, ancestor history, unchanged release identity, single uploaded asset,
file size/digest, Latest status and draft=false/prerelease=false. Metadata and scripts
are retained in this correction's public_release.json/public_verification.json and
verify_remote.py. Final documentation commits follow the corrected source tag without
changing installed DLLs or distributed bytes. No additional gameplay claim is made.

## V0.9.4 preparation and publication, October 21

The user requested release 0.9.4 after reporting substantial improvement in a brief
FF6 intro test. That is a limited gameplay confirmation; later Narshe states, other
games, entrance suffixes and actual response timing remain separately tracked in
TESTING.md. The intermittent numbered result-name report remains unreproduced and
open. This release adds diagnostics rather than claiming a proven name correction.

The existing public user-owned bladestorm360/FFPRCore-Screen-Reader repository,
ADMIN access, master branch and named remote were verified. Remote/local master
agreed at 3dd52e4820fbd714517ca6b1a38939bfa334253f before preparation. No v0.9.4
tag or release existed; all earlier releases and tags are preserved.

This release includes shared selected-scene-trigger reachability correction and
truthful gate hints, Navigation's persistent default-off Event group filter
(Control+Shift+P in both keymaps), Speech's persistent default-off Entrance suffixes,
and worker-owned session/result/speech diagnostics. The feature records are
re/NAVIGATION_GROUPS.md, re/LOGGING.md and re/RESULTS.md. Native research exports
remain outside Git; added receipts retain factual symbols/layouts/hashes only.
Current documentation replaces the pre-existing copied/illustrative snippets with
behavior and source locators. No shared history was rewritten.

README/TXT describe the actual controls and known issues and match exactly.
FILEVERSION/PRODUCTVERSION and both resource strings are 0.9.4.0; kBuild identifies
V0.9.4. Runtime architecture, locked dependency versions and attribution remain.

Canonical build and every included offline check pass: 6,864 native-name checks,
zero missing; 119 used/326 defined wiring names, zero undefined; all 47 proxy exports.
The navigation corpus covers 2,433 direct event routes across all six games and
inspects all 638 FF6 bakes; earlier independent rebaking reproduced FF6 byte-for-byte.
Logger pressure/recovery/truncation, results provenance, input/menu and existing
route/trap/vehicle regressions pass. One sandboxed MSBuild worker startup stalled;
it was interrupted, and the canonical build completed with normal compiler-process
access. No source repair or reduced check set was used.

Isolated smoke passes proxy forwarding, boot and logger startup without a crash or
fastfail. No game was launched or probed. Release preparation does not redeploy:
the six installed games retain the already user-tested functional build E9A7392A,
whose complete hash/recovery receipt is in re/NAVIGATION_GROUPS.md.

Prepared folder: releases/Final Fantasy Pixel Master Core Screen Reader V0.9.4.
Archive: releases/Final Fantasy Pixel Master Core Screen Reader V0.9.4.zip.
7-Zip created and tested the 5,901,425-byte, 28-file complete dependency bundle.
Independent ZIP inspection confirms CRCs, unique/exact paths, source/folder/archive
byte equality, README conversion, the full SHA256 manifest, pinned Prism/OpenAL/HRTF
runtime/data/notices, corresponding-source attribution and x64 PE/build versions.

- DLL: 9,767,936 bytes; SHA256 f12a4d24027c0551175844688a63607747798d876b31f4649f9598570ab7e3aa.
- ZIP SHA256: acb6163efdfc92a321c8bc3c6d5db5faf4f1a95be996da3194a936106320f376.

Evidence: build_check/v094/ build/smoke/package console receipts;
build_check/verify_v094_package.py, v094_version.json and
v094_package_verification.json. Sol reviewed and verified the release without new
delegation. The earlier Luna catalog task and Sol validation remain recorded with
the navigation feature. Source/tag/upload/publication verification follows below.

Published [V0.9.4](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/tag/v0.9.4)
at 2026-10-21 15:35:55 UTC as Latest. Release ID419736233 is public,
draft=false and prerelease=false. Annotated v0.9.4 is tag object
af92303b237e5675616cac1e3d1075415e12bf53, resolving locally/remotely to source
5e5c0a2e4e4d5e722588f08c7bac654f5a52f047. Master and the tag were pushed and
verified before upload. No tag or prior release was overwritten.

GitHub's initial tag endpoint omitted the unpublished draft; the release was
located and verified by its numeric ID. Draft source/title/tag and its single
uploaded asset were verified before publication. Asset662958035 is
[Final.Fantasy.Pixel.Master.Core.Screen.Reader.V0.9.4.zip](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/download/v0.9.4/Final.Fantasy.Pixel.Master.Core.Screen.Reader.V0.9.4.zip).
The archive's internal folder retains the requested spaced name.

The authenticated draft download and anonymous public download both match the
independently verified local ZIP: 5,901,425 bytes and SHA256
acb6163efdfc92a321c8bc3c6d5db5faf4f1a95be996da3194a936106320f376.
Public API checks confirm the expected source/tag/asset ID, uploaded state, digest,
download URL and Latest status. Earlier release IDs, sources, notes and assets
match their pre-publication snapshots. Receipts include source_verification.json,
draft_verification.json and public_verification.json under build_check/v094/.
Final documentation commits follow the tagged source without changing the verified
binary, archive or installed files. No additional gameplay claim is made.


## V0.9.5 preparation, October23

Requested after the user confirmed preceding Terra-defense guidance/progression,
then reported parked parties missing from physical route planning. The refined
contract retains usable directions and appends “Blocked by Party n” at the
obstruction; standalone blocker speech requires the adjacent blocked step.
[Parked-party mechanics/evidence](re/PARKED_PARTIES.md) records the native array,
shared snapshot integration, partial terminal boundary, actual-map fixtures,
user-confirmed scope and remaining gameplay limits. The [October22 register](FIXES_2026_10_22.md),
[FF6 story audit](re/FF6_STORY_NAVIGATION.md) and [follow-ups](re/NAVIGATION_FOLLOWUPS_2026_10_23.md)
cover the other changes since V0.9.4. All125 registrations are indexed.

The existing public user-owned repository, ADMIN access, master branch and named
FFPRCore-Screen-Reader remote were verified. Local/remote master initially agreed
at ebf1516d73094ea075e1fd861fc991b93c082b61. No v0.9.5 tag/release existed.
All five prior release/asset records were saved for preservation verification.
No history rewrite, repository rename or dependency installation is performed.
Source-bearing native evidence remains outside Git; changed documentation has
no implementation snippets. Commercial game source/binaries/logs are excluded.

README/TXT match the current controls, scoped gameplay confirmations and known
limits. Numeric/string FileVersion and ProductVersion are0.9.5.0; kBuild says
V0.9.5. Canonical build/all offline gates pass:7,182 native names/zero missing;
125 used/333 defined wiring names/zero undefined;47 HID exports. Isolated smoke
passes proxy forwarding, boot and logger startup without a crash. Gameplay is
separate; no game was launched or probed. Sol owns implementation/review/testing;
Luna/gpt-6-luna supplied only the bounded localized party suffix and its revision,
reviewed by Sol across12 locales and placeholder/idempotence checks.

Folder: releases/Final Fantasy Pixel Master Core Screen Reader V0.9.5.
Archive: releases/Final Fantasy Pixel Master Core Screen Reader V0.9.5.zip.
7-Zip creation/test and independent verification pass CRCs, exact28-file single
root payload, source/folder/archive equality, README conversion, SHA256 manifest,
pinned Prism/SDL/OpenAL/HRTF runtime/data/notices/source attribution and x64 PE
versions. No settings, saves, receipts, logs or SDKs enter the release bundle.

- DLL:10,558,976 bytes; SHA256 ea1cd296802a9f2510b06759b2077d57481ca6711c02d931c45549a9b0230419.
- ZIP:6,061,592 bytes; SHA256 346c943d6835852ed1de4dc25254fd2d8a9ec8642f728f9962ac10a1e51be6aa.

The tested fix was separately deployed/hash-verified to all six local games;
144 protected Prism/OpenAL/settings/waypoint files retain bytes/timestamps.
Previous DLL/SDL files and evidence are in build_check/v095/. All19 embedded
maps/state/puzzle/catalog resources match current source. Independent package
scripts/reports:build_check/verify_v095_package.py, v095_package_verification.json
and v095_version.json. Publication/source/tag/download verification follows below.


V0.9.5 publication initially paused for explicit user approval. Local source commit
834d687684b99d85eb2374bbcc33b71693ee7bf5 and annotated v0.9.5 resolve to the tested
implementation. Automatic approval review rejected the normal source/tag push
twice, including after the standing AGENTS/release-procedure authorization was
rechecked. Its reason was that “prepare release” and that recorded convention did
not explicitly authorize public source publication and the destination. No
workaround was attempted; no remote push, draft, uploaded asset or public release
was created before the user answered. The verified ZIP and local recovery were
preserved. The user then explicitly selected “Publish source, tag and ZIP” for
the named public bladestorm360/FFPRCore-Screen-Reader repository. The resolved
approval and final state are recorded in build_check/v095/publication_status.json.

## V0.9.5 publication, October23

Published [V0.9.5](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/tag/v0.9.5)
at 2026-10-23 15:44:22 UTC, after that explicit public-publication approval.
The existing master branch was pushed normally; annotated v0.9.5 resolves locally
and remotely to tested source 834d687684b99d85eb2374bbcc33b71693ee7bf5.
The intervening branch commit 3691df9 only recorded the initial approval pause.
Final documentation follows the tagged source without changing the package.

Draft release 422020274 was inspected by numeric ID after creation. Its tag,
title, notes, single uploaded asset, size and GitHub SHA256 digest all matched the
verified package. Its authenticated downloaded bytes matched the local archive
before publication. Asset 669583057 is
[Final.Fantasy.Pixel.Master.Core.Screen.Reader.V0.9.5.zip](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/download/v0.9.5/Final.Fantasy.Pixel.Master.Core.Screen.Reader.V0.9.5.zip).
GitHub normalized filename spaces to periods; the internal folder keeps its
requested spaced name.

The anonymous public download also matches the verified local ZIP: 6,061,592 bytes,
SHA256 346c943d6835852ed1de4dc25254fd2d8a9ec8642f728f9962ac10a1e51be6aa.
Public API checks confirm release/tag/asset IDs, uploaded state, digest,
draft=false, prerelease=false and Latest. All five earlier release IDs, source
targets, notes, publication timestamps and asset identities/content metadata match
their pre-publication snapshot. Download counts may change with public use.
Receipts:build_check/v095/draft_verification.json, public_verification.json,
final_verification.json and the corresponding source/API snapshots. The read-only
verify_publication.py retains the exact checks. No game launch or new gameplay
confirmation was part of publication; the new occupancy refinement remains
gameplay-unconfirmed as recorded in the testing and mechanics documents.


## Security gate for subsequent releases, October24

Follow [security and distribution](SECURITY_AND_DISTRIBUTION.md) alongside the
existing release/recovery procedure. Verify build/dependency provenance, PE
hardening and truthful product metadata; sign/timestamp with an established
trusted identity where available and verify signatures. Scan the exact final
contained executable/DLL/dependency payload and the final outer ZIP/installer
with current local definitions before publication. Record hashes, scanner/
definition/time/results, missing signing identity and coverage limits. Recheck
any changed artifact. Retain protections/origin metadata and distinguish real
detections from unsigned/reputation warnings. Private sample uploads, vendor
submissions, installations/purchases and game runtime tests keep their existing
permission requirements. The October24 local extracted-payload result is
recorded separately and does not certify a future release archive.
