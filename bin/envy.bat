@echo off
REM envy-managed bootstrap script - do not edit
REM Delayed expansion, on below, eats a `!` in this script's own path: refuse it by name.
setlocal DisableDelayedExpansion
set "ENVY_DIR=%~dp0"
if not "%ENVY_DIR:!=%"=="%ENVY_DIR%" goto :bang_path
endlocal
setlocal EnableDelayedExpansion

REM A product shim earlier on PATH than a command this script runs starts this script again,
REM ahead of envy; `endlocal` drops the flag before envy runs. The flag names this script:
REM another project's launcher, started by its own product, runs. System32's own by path: a
REM product named curl is bin\curl.exe, and an activated shell puts the bin dir first; a
REM bare name also searches the caller's directory.
if /i "!ENVY_LAUNCHING!"=="%~f0" (
    echo ERROR: envy.bat started itself: a product shadows a command it runs on PATH >&2
    exit /b 1
)
set "ENVY_LAUNCHING=%~f0"
set "ENVY_CURL=%SystemRoot%\System32\curl.exe"
set "ENVY_TAR=%SystemRoot%\System32\tar.exe"
set "ENVY_CERTUTIL=%SystemRoot%\System32\certutil.exe"
set "ENVY_POWERSHELL=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"

set "ENVY_DEFAULT_MIRROR=https://github.com/envy-package-manager/envy/releases/download"
set "ENVY_LATEST_URL=https://github.com/envy-package-manager/envy/releases/latest"
set "ENVY_ENV_MIRROR="
if defined ENVY_MIRROR set "ENVY_ENV_MIRROR=%ENVY_MIRROR%"
set "ENVY_FALLBACK_VERSION=0.10.0"
set "ENVY_MIN_DIRECTIVE_VERSION=0.2.0"

REM The `@envy` keys this script reads into ENVY_D_<key>.
set "ENVY_KEYS=version cache-local cache-mode state-dir mirror sha256sums root"
set "ENVY_MANIFEST="
set "ENVY_DIR=%~dp0"
if "!ENVY_DIR:~-1!"=="\" set "ENVY_DIR=!ENVY_DIR:~0,-1!"
REM As discover(): up to a `.git` dir or the drive root, the first root manifest, else the
REM topmost `root "false"` one -- either way the last scanned, so ENVY_D_* are its own.
:findloop
if not exist "!ENVY_DIR!\envy.lua" goto :walk_up
set "ENVY_SCAN_FILE=!ENVY_DIR!\envy.lua"
call :scan_header
REM A flag, not errorlevel: `exit /b 1` from the scan's `for` reached cmd /c as 0.
if defined ENVY_BAD exit /b 1
set "ENVY_MANIFEST=!ENVY_SCAN_FILE!"
if not "!ENVY_D_root!"=="false" goto :found
:walk_up
REM The trailing backslash makes `if exist` test for a directory, as discover() does.
if exist "!ENVY_DIR!\.git\" goto :walk_end
for %%I in ("!ENVY_DIR!\..") do set "ENVY_PARENT=%%~fI"
if "!ENVY_PARENT!"=="!ENVY_DIR!" goto :walk_end
set "ENVY_DIR=!ENVY_PARENT!"
goto :findloop
:walk_end
if not defined ENVY_MANIFEST (echo ERROR: envy.lua not found >&2 & exit /b 1)
:found
set "ENVY_VERSION=!ENVY_D_version!"
set "ENVY_CACHE_LOCAL=!ENVY_D_cache-local!"
set "ENVY_CACHE_MODE=!ENVY_D_cache-mode!"
set "ENVY_STATE_DIR_REL=!ENVY_D_state-dir!"
set "ENVY_MANIFEST_MIRROR=!ENVY_D_mirror!"
set "ENVY_SUMS_PIN=!ENVY_D_sha256sums!"

REM Captured before the resolution chain overwrites it: a pin is meaningless against a
REM resolved version.
set "ENVY_PINNED_VERSION=!ENVY_VERSION!"

REM envy would refuse it, so fetching it would only fail later; `1.2.3/../x` leaves envy\.
if not defined ENVY_VERSION goto :pin_ok
set "ENVY_V=!ENVY_VERSION!"
call :is_version
if not errorlevel 1 goto :pin_ok
echo ERROR: '@envy version' must be MAJOR.MINOR.PATCH, got '!ENVY_VERSION!' in !ENVY_MANIFEST! >&2
exit /b 1
:pin_ok

REM Fail closed before any network: a pin that silently stops verifying is worse than none.
if defined ENVY_SUMS_PIN if not defined ENVY_PINNED_VERSION (
    echo ERROR: '@envy sha256sums' requires '@envy version' in !ENVY_MANIFEST! >&2
    exit /b 1
)

REM Precedence: ENVY_MIRROR env > @envy mirror > upstream, as envy_release_mirror() has it.
REM ENVY_DEFAULT_MIRROR is always envy's own release URL, never a copy of the directive's.
if defined ENVY_ENV_MIRROR (
    set "ENVY_MIRROR=!ENVY_ENV_MIRROR!"
) else if defined ENVY_MANIFEST_MIRROR (
    set "ENVY_MIRROR=!ENVY_MANIFEST_MIRROR!"
) else (
    set "ENVY_MIRROR=!ENVY_DEFAULT_MIRROR!"
)

REM A trailing slash makes ".../releases//v1.2.3/...", a distinct nonexistent s3:// key.
:striptrail
if "!ENVY_MIRROR:~-1!"=="/" (
    set "ENVY_MIRROR=!ENVY_MIRROR:~0,-1!"
    goto :striptrail
)

set "ENVY_MIRROR_IS_S3="
if /i "!ENVY_MIRROR:~0,5!"=="s3://" set "ENVY_MIRROR_IS_S3=1"

REM Bare `aws`, not `aws.exe`: PATHEXT also resolves the aws.cmd/aws.bat shims. curl.exe and
REM tar.exe go by System32 path, to stay policy-proof.
if not defined ENVY_MIRROR_IS_S3 goto :mirror_ok
where /q aws && goto :mirror_ok
echo ERROR: mirror "!ENVY_MIRROR!" is an s3:// URI but the aws CLI was not found on PATH. >&2
echo        Install AWS CLI v2, or use an https:// mirror. >&2
exit /b 1
:mirror_ok

set "ENVY_MANIFEST_DIR="
for %%I in ("!ENVY_MANIFEST!") do set "ENVY_MANIFEST_DIR=%%~dpI"
if "!ENVY_MANIFEST_DIR:~-1!"=="\" set "ENVY_MANIFEST_DIR=!ENVY_MANIFEST_DIR:~0,-1!"

REM Cleared ahead of the tiers: setlocal copies the parent environment, so an exported
REM ENVY_MODE would reach the candidate selection.
set "ENVY_MODE="
set "ENVY_SHARED_CACHE="
set "ENVY_MODE_FROM_MARKER="

REM Tiers, in order, matching resolve_cache_root() in src/cache.cpp. No expansion of any
REM kind, so this script and the binary have no grammar to disagree about. Flat `goto`, not
REM if/else: in parens cmd re-parses REM lines and a stray `(`/`&`/`>` breaks the block.
if not defined ENVY_CACHE_ROOT goto :resolve_project_cache
REM Rejected, not absolutized or collapsed: the OS walks `..` through junctions; envy can't.
set "ENVY_CACHE=!ENVY_CACHE_ROOT!"
set "ENVY_ABS=!ENVY_CACHE!"
call :is_absolute
if errorlevel 1 goto :bad_override
set "ENVY_DOTS=\!ENVY_CACHE:/=\!\"
if "!ENVY_DOTS:\..\=!"=="!ENVY_DOTS!" goto :cache_resolved
:bad_override
echo ERROR: ENVY_CACHE_ROOT must be an absolute path with no '..': !ENVY_CACHE! >&2
exit /b 1

:resolve_project_cache
REM LOCALAPPDATA alone, and only absolute, as platform_win.cpp reads it. Guarded: an
REM unguarded join yields "\envy" -- *defined*, so `if exist` takes the drive root for it.
if not defined LOCALAPPDATA goto :shared_cache_set
set "ENVY_ABS=!LOCALAPPDATA!"
call :is_absolute
if not errorlevel 1 set "ENVY_SHARED_CACHE=!LOCALAPPDATA!\envy"
:shared_cache_set

REM Refused here, before any network, as envy would; an outranking marker is no excuse.
REM Compared case-sensitively, as envy compares it.
if "!ENVY_CACHE_MODE_OVERRIDE!"=="" goto :mode_override_ok
if "!ENVY_CACHE_MODE_OVERRIDE!"=="local" goto :mode_override_ok
if "!ENVY_CACHE_MODE_OVERRIDE!"=="shared" goto :mode_override_ok
echo ERROR: ENVY_CACHE_MODE_OVERRIDE must be "local" or "shared", got: '!ENVY_CACHE_MODE_OVERRIDE!' >&2
exit /b 1
:mode_override_ok

REM @envy state-dir, else the manifest's own directory -- never `.envy`, which sits inside
REM the default local tree `.envy\cache` and would let a cache wipe erase the marker.
set "ENVY_STATE_DIR=!ENVY_MANIFEST_DIR!"
if defined ENVY_STATE_DIR_REL set "ENVY_STATE_DIR=!ENVY_MANIFEST_DIR!\!ENVY_STATE_DIR_REL!"

REM Existence is the whole signal -- no content for three languages to read three ways.
if exist "!ENVY_STATE_DIR!\.envy-cache-local" if exist "!ENVY_STATE_DIR!\.envy-cache-shared" (
    echo ERROR: both .envy-cache-local and .envy-cache-shared exist in !ENVY_STATE_DIR! >&2
    echo        envy never writes both. Delete one. >&2
    exit /b 1
)

REM Naming a tree is asking for it. A marker leaves no directive for the version guard
REM below, so it is remembered separately.
if exist "!ENVY_STATE_DIR!\.envy-cache-local" set "ENVY_MODE=local"
if not defined ENVY_MODE if exist "!ENVY_STATE_DIR!\.envy-cache-shared" set "ENVY_MODE=shared"
if defined ENVY_MODE set "ENVY_MODE_FROM_MARKER=1"
if not defined ENVY_MODE set "ENVY_MODE=!ENVY_CACHE_MODE_OVERRIDE!"
if not defined ENVY_MODE if defined ENVY_CACHE_MODE set "ENVY_MODE=!ENVY_CACHE_MODE!"
if not defined ENVY_MODE if defined ENVY_CACHE_LOCAL set "ENVY_MODE=local"
if not defined ENVY_MODE set "ENVY_MODE=shared"

if "!ENVY_MODE!"=="local" goto :cache_local
REM Shared mode *is* the platform default: with LOCALAPPDATA unset or relative, no root.
if defined ENVY_SHARED_CACHE goto :cache_shared_ok
echo ERROR: cannot determine a cache root: LOCALAPPDATA is not an absolute path. Set ENVY_CACHE_ROOT, >&2
echo        or give the project a local cache. >&2
exit /b 1
:cache_shared_ok
set "ENVY_CACHE=!ENVY_SHARED_CACHE!"
goto :cache_resolved

:cache_local
REM Anchored to the manifest dir, never the caller's cwd: one manifest, one tree. %%~fI
REM normalizes, matching the binary's lexically_normal/make_preferred.
set "ENVY_CACHE=!ENVY_MANIFEST_DIR!\.envy\cache"
if defined ENVY_CACHE_LOCAL set "ENVY_CACHE=!ENVY_MANIFEST_DIR!\!ENVY_CACHE_LOCAL!"
for %%I in ("!ENVY_CACHE!") do set "ENVY_CACHE=%%~fI"

:cache_resolved

if not "!ENVY_VERSION!"=="" goto :version_resolved
REM The newest this cache holds.
for /d %%D in ("!ENVY_CACHE!\envy\*") do call :newer_held "%%~nxD"
if not "!ENVY_VERSION!"=="" goto :version_resolved

REM 'envy mirror-envy' writes `latest` at the mirror root, so a private mirror answers.
set "ENVY_GOT="
call :private_dir ENVY_LATEST_DIR || goto :latest_cleanup
set "ENVY_LATEST_TMP=!ENVY_LATEST_DIR!\latest.txt"
if defined ENVY_MIRROR_IS_S3 (
    call aws s3 cp --only-show-errors "!ENVY_MIRROR!/latest" "!ENVY_LATEST_TMP!" >nul 2>&1 && set "ENVY_GOT=1"
) else (
    if exist "!ENVY_CURL!" ("!ENVY_CURL!" -fsSL --connect-timeout 10 --max-time 300 "!ENVY_MIRROR!/latest" -o "!ENVY_LATEST_TMP!" >nul 2>&1 && set "ENVY_GOT=1")
)
if not defined ENVY_GOT goto :latest_cleanup
REM Unquoted for /f (a literal, not a filename -- no usebackq), staged so a whitespace-only
REM file leaves ENVY_VERSION empty.
set "ENVY_RAW_VERSION="
set /p ENVY_RAW_VERSION=<"!ENVY_LATEST_TMP!"
for /f "tokens=1" %%v in ("!ENVY_RAW_VERSION!") do set "ENVY_VERSION=%%v"
set "ENVY_VERSION_SRC=!ENVY_MIRROR!/latest"
call :check_version
:latest_cleanup
if defined ENVY_LATEST_DIR rmdir /s /q "!ENVY_LATEST_DIR!" 2>nul
if not "!ENVY_VERSION!"=="" goto :version_resolved

REM GitHub serves no `latest` object, so fall back to its redirect. Skipped for s3://
REM mirrors, which are never github.
if defined ENVY_MIRROR_IS_S3 goto :version_fallback

REM Parse the tag from the end of the redirect chain, not hop 1 (a repo rename inserts a
REM hop ending in `latest`). To a file behind &&: --fail writes -w output on an HTTP error.
set "ENVY_EFFECTIVE="
set "ENVY_TAG="
set "ENVY_GOT="
call :private_dir ENVY_EFF_DIR || goto :effective_cleanup
set "ENVY_EFF_TMP=!ENVY_EFF_DIR!\effective.txt"
if exist "!ENVY_CURL!" ("!ENVY_CURL!" -fsSL -o nul -w "%%{url_effective}" --connect-timeout 5 --max-time 15 "!ENVY_LATEST_URL!" >"!ENVY_EFF_TMP!" 2>nul && set "ENVY_GOT=1")
REM goto, not `if defined ... set /p`: cmd redirects whether or not the `if` body runs.
if not defined ENVY_GOT goto :effective_cleanup
set /p ENVY_EFFECTIVE=<"!ENVY_EFF_TMP!"
:effective_cleanup
if defined ENVY_EFF_DIR rmdir /s /q "!ENVY_EFF_DIR!" 2>nul
if defined ENVY_EFFECTIVE set "ENVY_EFFECTIVE=!ENVY_EFFECTIVE:/=\!"
if defined ENVY_EFFECTIVE for %%a in ("!ENVY_EFFECTIVE!") do set "ENVY_TAG=%%~nxa"
if defined ENVY_TAG set "ENVY_VERSION=!ENVY_TAG!"
if defined ENVY_TAG if "!ENVY_TAG:~0,1!"=="v" set "ENVY_VERSION=!ENVY_TAG:~1!"
REM PowerShell fallback: AllowAutoRedirect defaults on, so ResponseUri ends the chain.
if "!ENVY_VERSION!"=="" (
    for /f "tokens=*" %%u in ('^""!ENVY_POWERSHELL!" -NoProfile -Command "$ProgressPreference='SilentlyContinue'; try { $resp=[System.Net.WebRequest]::Create('!ENVY_LATEST_URL!').GetResponse(); $u=$resp.ResponseUri.AbsoluteUri; $resp.Close(); ($u -split '/')[-1] -replace '^v','' } catch {}" 2^>nul^"') do set "ENVY_VERSION=%%u"
)
set "ENVY_VERSION_SRC=!ENVY_LATEST_URL!"
call :check_version

:version_fallback
if "!ENVY_VERSION!"=="" set "ENVY_VERSION=!ENVY_FALLBACK_VERSION!"
:version_resolved

REM An older envy silently ignores the cache directives, resolving the *shared* cache for a
REM manifest asking for a hermetic tree and exiting 0. Refuse before downloading it. 0.0.0
REM is a dev build, let through as in reexec_should().
set "ENVY_USES_NEW_DIRECTIVES="
if defined ENVY_CACHE_LOCAL set "ENVY_USES_NEW_DIRECTIVES=1"
if defined ENVY_CACHE_MODE set "ENVY_USES_NEW_DIRECTIVES=1"
if defined ENVY_STATE_DIR_REL set "ENVY_USES_NEW_DIRECTIVES=1"
REM A recorded mode counts as much as a declared one.
if defined ENVY_MODE_FROM_MARKER set "ENVY_USES_NEW_DIRECTIVES=1"
REM The errorlevel test lives inside the guard: outside it, it read whatever the preceding
REM `set`/`if` left behind.
if defined ENVY_USES_NEW_DIRECTIVES if not "!ENVY_VERSION!"=="0.0.0" (
    call :guard_directive_version
    if errorlevel 1 exit /b 1
)

set "ENVY_BIN=!ENVY_CACHE!\envy\!ENVY_VERSION!\envy.exe"
call :usable "!ENVY_BIN!"
if defined ENVY_BIN_OK goto :run

REM A local tree borrows the user's own copy. Above the "Downloading envy" banner, so a hit
REM never announces a download.
if not "!ENVY_MODE!"=="local" goto :no_shared_probe
if defined ENVY_SUMS_PIN goto :no_shared_probe
if not defined ENVY_SHARED_CACHE goto :no_shared_probe
set "ENVY_SHARED_BIN=!ENVY_SHARED_CACHE!\envy\!ENVY_VERSION!\envy.exe"
call :usable "!ENVY_SHARED_BIN!"
if not defined ENVY_BIN_OK goto :no_shared_probe
set "ENVY_BIN=!ENVY_SHARED_BIN!"
goto :run
:no_shared_probe

set "ENVY_ARCH=x86_64"
reg query "HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Environment" /v PROCESSOR_ARCHITECTURE 2>nul | findstr /i "ARM64" >nul 2>&1 && set "ENVY_ARCH=arm64"

echo Downloading envy !ENVY_VERSION!... >&2
set "ENVY_ARCHIVE=envy-windows-!ENVY_ARCH!.zip"
set "ENVY_URL=!ENVY_MIRROR!/v!ENVY_VERSION!/!ENVY_ARCHIVE!"
REM Escape single quotes for PowerShell.
set "ENVY_SAFE_URL=!ENVY_URL:'=''!"
call :private_dir ENVY_TEMP_DIR || (echo ERROR: Could not create a temp directory under !TEMP! >&2 & exit /b 1)
set "ENVY_TEMP_ZIP=!ENVY_TEMP_DIR!.zip"

REM Download: prefer System32's curl.exe (policy-resistant), fall back to PowerShell.
set "ENVY_OK="
if defined ENVY_MIRROR_IS_S3 goto :dl_s3
goto :dl_http

:dl_s3
REM `call` so an aws .bat/.cmd shim returns control here with ERRORLEVEL intact. To a file,
REM never piped: cmd reads ERRORLEVEL from a pipe's right side, and tar exits 0 on nothing.
call aws s3 cp --only-show-errors "!ENVY_URL!" "!ENVY_TEMP_ZIP!" && set "ENVY_OK=1"
goto :dl_done

:dl_http
if exist "!ENVY_CURL!" ("!ENVY_CURL!" -fsSL "!ENVY_URL!" -o "!ENVY_TEMP_ZIP!" && set "ENVY_OK=1")
if not defined ENVY_OK (
    "!ENVY_POWERSHELL!" -NoProfile -Command "$ProgressPreference='SilentlyContinue'; Invoke-WebRequest -Uri '!ENVY_SAFE_URL!' -OutFile '!ENVY_TEMP_ZIP!' -UseBasicParsing" && set "ENVY_OK=1"
)

:dl_done
if not defined ENVY_OK (echo ERROR: Failed to download envy from !ENVY_URL! >&2 & rmdir /s /q "!ENVY_TEMP_DIR!" 2>nul & del "!ENVY_TEMP_ZIP!" 2>nul & exit /b 1)

REM Attest before extracting: a hostile mirror must not choose paths we run envy from.
if not defined ENVY_SUMS_PIN goto :attest_done

set "ENVY_SUMS_URL=!ENVY_MIRROR!/v!ENVY_VERSION!/SHA256SUMS"
set "ENVY_SAFE_SUMS_URL=!ENVY_SUMS_URL:'=''!"
set "ENVY_SUMS_FILE=!ENVY_TEMP_DIR!\SHA256SUMS"
set "ENVY_OK="
if defined ENVY_MIRROR_IS_S3 (
    call aws s3 cp --only-show-errors "!ENVY_SUMS_URL!" "!ENVY_SUMS_FILE!" && set "ENVY_OK=1"
) else (
    if exist "!ENVY_CURL!" ("!ENVY_CURL!" -fsSL "!ENVY_SUMS_URL!" -o "!ENVY_SUMS_FILE!" && set "ENVY_OK=1")
    if not defined ENVY_OK (
        "!ENVY_POWERSHELL!" -NoProfile -Command "$ProgressPreference='SilentlyContinue'; Invoke-WebRequest -Uri '!ENVY_SAFE_SUMS_URL!' -OutFile '!ENVY_SUMS_FILE!' -UseBasicParsing" && set "ENVY_OK=1"
    )
)
if not defined ENVY_OK (echo ERROR: Failed to download !ENVY_SUMS_URL! >&2 & rmdir /s /q "!ENVY_TEMP_DIR!" 2>nul & del "!ENVY_TEMP_ZIP!" 2>nul & exit /b 1)

REM Anchor the chain on the manifest's pin before trusting anything the sums file says.
set "ENVY_HASH_FILE=!ENVY_SUMS_FILE!"
call :sha256
if not defined ENVY_HASH_OUT (echo ERROR: could not compute a SHA256 of !ENVY_SUMS_FILE! >&2 & rmdir /s /q "!ENVY_TEMP_DIR!" 2>nul & del "!ENVY_TEMP_ZIP!" 2>nul & exit /b 1)
if /i not "!ENVY_HASH_OUT!"=="!ENVY_SUMS_PIN!" (
    echo ERROR: SHA256SUMS does not match the pinned '@envy sha256sums': >&2
    echo        expected !ENVY_SUMS_PIN! >&2
    echo        got      !ENVY_HASH_OUT! >&2
    echo        The mirror is serving a different release manifest than !ENVY_MANIFEST! pinned. >&2
    echo        Update the pin deliberately; do not remove it. >&2
    rmdir /s /q "!ENVY_TEMP_DIR!" 2>nul & del "!ENVY_TEMP_ZIP!" 2>nul & exit /b 1
)

REM Exact archive: hash alone accepts any platform, a prefix name a longer sibling.
set "ENVY_WANT="
for /f "usebackq tokens=1,2" %%h in ("!ENVY_SUMS_FILE!") do (
    set "ENVY_NAME=%%i"
    if "!ENVY_NAME:~0,1!"=="*" set "ENVY_NAME=!ENVY_NAME:~1!"
    if /i "!ENVY_NAME!"=="!ENVY_ARCHIVE!" if not defined ENVY_WANT set "ENVY_WANT=%%h"
)
if not defined ENVY_WANT (echo ERROR: SHA256SUMS lists no entry for !ENVY_ARCHIVE! >&2 & rmdir /s /q "!ENVY_TEMP_DIR!" 2>nul & del "!ENVY_TEMP_ZIP!" 2>nul & exit /b 1)

set "ENVY_HASH_FILE=!ENVY_TEMP_ZIP!"
call :sha256
if not defined ENVY_HASH_OUT (echo ERROR: could not compute a SHA256 of !ENVY_TEMP_ZIP! >&2 & rmdir /s /q "!ENVY_TEMP_DIR!" 2>nul & del "!ENVY_TEMP_ZIP!" 2>nul & exit /b 1)
if /i not "!ENVY_HASH_OUT!"=="!ENVY_WANT!" (
    echo ERROR: !ENVY_ARCHIVE! failed attestation: >&2
    echo        SHA256SUMS says !ENVY_WANT! >&2
    echo        downloaded      !ENVY_HASH_OUT! >&2
    rmdir /s /q "!ENVY_TEMP_DIR!" 2>nul & del "!ENVY_TEMP_ZIP!" 2>nul & exit /b 1
)
:attest_done

REM Extract: prefer System32's tar.exe (bsdtar reads zip), fall back to Expand-Archive.
set "ENVY_OK="
if exist "!ENVY_TAR!" ("!ENVY_TAR!" -xf "!ENVY_TEMP_ZIP!" -C "!ENVY_TEMP_DIR!" && set "ENVY_OK=1")
if not defined ENVY_OK (
    "!ENVY_POWERSHELL!" -NoProfile -Command "$ProgressPreference='SilentlyContinue'; Expand-Archive -Path '!ENVY_TEMP_ZIP!' -DestinationPath '!ENVY_TEMP_DIR!' -Force" && set "ENVY_OK=1"
)
if not defined ENVY_OK (echo ERROR: Failed to extract envy >&2 & rmdir /s /q "!ENVY_TEMP_DIR!" 2>nul & del "!ENVY_TEMP_ZIP!" 2>nul & exit /b 1)
del "!ENVY_TEMP_ZIP!" 2>nul
del "!ENVY_TEMP_DIR!\SHA256SUMS" 2>nul
REM tar succeeds on an empty archive; without this, :run reports a missing path instead.
if not exist "!ENVY_TEMP_DIR!\envy.exe" (echo ERROR: archive from !ENVY_URL! contained no envy binary >&2 & rmdir /s /q "!ENVY_TEMP_DIR!" 2>nul & exit /b 1)
REM These name a tree other than this launcher's (--local and --shared only `cache` takes),
REM so a pass here would fill the wrong one: such a command runs from TEMP.
REM cmd splits `--flag=value` at the `=`, so the bare names catch both spellings.
set "ENVY_BIN=!ENVY_TEMP_DIR!\envy.exe"
REM One argument at a time: an unquoted `)` ends the set of a FOR over them all. The # hides
REM a help switch from SET. These two skip it: `shift` would move what :run reads of them.
for %%V in (activate deactivate) do if /i "%~1"=="%%V" goto :scanned
:scan
set ENVY_ARG=#%1
if "!ENVY_ARG!"=="#" goto :scanned
set "ENVY_ARG=!ENVY_ARG:"=!"
if "!ENVY_ARG!"=="#--" goto :scanned
for %%O in (--local --shared --cache-root --project) do if "!ENVY_ARG!"=="#%%O" goto :run
shift /1
goto :scan
:scanned
REM Install pass: the download places itself by the project's rules and prints where; the
REM installed copy runs. Nothing printed (unwritable, refused, too old): run from TEMP.
set "ENVY_DEPLOYED="
for /f "delims=" %%R in ('^""!ENVY_TEMP_DIR!\envy.exe" --project "%~dp0." cache --self-deploy 2^>nul^"') do set "ENVY_DEPLOYED=%%R"
if not defined ENVY_DEPLOYED goto :run
set "ENVY_INSTALLED=!ENVY_CACHE!\envy\!ENVY_VERSION!\envy.exe"
call :usable "!ENVY_INSTALLED!"
if defined ENVY_BIN_OK goto :installed
REM Landed, but not here: this script and envy disagree on the root. Say so, every run.
echo WARNING: envy installed itself in !ENVY_DEPLOYED!, but this launcher looks in >&2
echo          !ENVY_CACHE!, so every run downloads it again. Please report this to envy. >&2
set "ENVY_INSTALLED=!ENVY_DEPLOYED!\envy\!ENVY_VERSION!\envy.exe"
call :usable "!ENVY_INSTALLED!"
if not defined ENVY_BIN_OK goto :run
:installed
set "ENVY_BIN=!ENVY_INSTALLED!"
rmdir /s /q "!ENVY_TEMP_DIR!" 2>nul
REM Antivirus may still hold the exe that just ran; one retry after a second.
if exist "!ENVY_TEMP_DIR!" (ping -n 2 -w 1000 127.0.0.1 >nul & rmdir /s /q "!ENVY_TEMP_DIR!" 2>nul)
goto :run

REM :private_dir -- a new directory under TEMP, this launch's alone, into the variable %1;
REM errorlevel 1 if TEMP refuses one. mkdir is the claim. Every cmd started in one second
REM draws the same %RANDOM% sequence, so the Nth launcher of a busy second meets N-1 taken
REM names: each costs a retry, never the launch. Only a name nobody holds counts as failing.
REM Reached only by `call`.
:private_dir
set "%~1="
set /a ENVY_DIR_TRIES=0
:private_dir_next
set "ENVY_DIR=!TEMP!\envy-%RANDOM%%RANDOM%"
mkdir "!ENVY_DIR!" 2>nul && (set "%~1=!ENVY_DIR!" & exit /b 0)
if exist "!ENVY_DIR!" goto :private_dir_next
set /a ENVY_DIR_TRIES+=1
if !ENVY_DIR_TRIES! LSS 3 goto :private_dir_next
exit /b 1

REM :usable -- ENVY_BIN_OK out, path in %1: regular and non-empty, since bare `if exist`
REM accepts a directory or a zero-length file. Reached only by `call`.
:usable
set "ENVY_BIN_OK="
if exist "%~1" if not exist "%~1\" if not "%~z1"=="0" set "ENVY_BIN_OK=1"
exit /b 0

REM :scan_header -- ENVY_SCAN_FILE in, ENVY_D_<key> out; header only. Sets ENVY_BAD, and says
REM why, on what envy rejects: a malformed, empty or repeated directive. `call` only.
:scan_header
for %%k in (!ENVY_KEYS!) do set "ENVY_D_%%k="
set "ENVY_SEEN= "
set "ENVY_BAD="
REM Default delims keep a leading tab out of %%a; `eol=` clears `;` and must go last. With
REM [a-z0-9-] as delims, a key byte outside them is the only token the inner `for` sees.
for /f "usebackq tokens=1,2,3,* eol=" %%a in ("!ENVY_SCAN_FILE!") do (
    set "ENVY_TOK=%%a"
    if not "!ENVY_TOK:~0,2!"=="--" goto :scan_header_done
    set "ENVY_TAG=%%b"
    set "ENVY_BAD="
    if "!ENVY_TOK:~0,7!"=="--@envy" set "ENVY_BAD=malformed"
    if "%%a"=="--" if "!ENVY_TAG:~0,5!"=="@envy" (
        set "ENVY_RAW=%%d"
        if not "%%b"=="@envy" set "ENVY_BAD=malformed"
        if not defined ENVY_RAW set "ENVY_BAD=malformed"
        if not defined ENVY_BAD for /f "delims=abcdefghijklmnopqrstuvwxyz0123456789-" %%x in ("%%c") do set "ENVY_BAD=malformed"
        if not defined ENVY_BAD call :directive_value
        if not defined ENVY_BAD if not "!ENVY_SEEN: %%c =!"=="!ENVY_SEEN!" set "ENVY_BAD=repeated"
        if not defined ENVY_BAD set "ENVY_SEEN=!ENVY_SEEN!%%c "
        if not defined ENVY_BAD for %%k in (!ENVY_KEYS!) do if "%%c"=="%%k" set "ENVY_D_%%k=!ENVY_VAL!"
    )
    if defined ENVY_BAD (
        set "ENVY_BAD_LINE=%%a %%b %%c %%d"
        goto :scan_header_done
    )
)
:scan_header_done
if defined ENVY_BAD echo ERROR: !ENVY_BAD! '@envy' directive in !ENVY_SCAN_FILE!: !ENVY_BAD_LINE! >&2
exit /b 0

REM :directive_value -- ENVY_RAW (opening quote onward) in; ENVY_VAL, up to the closing quote,
REM or ENVY_BAD out. A leading byte is a quote iff dropping it leaves the unquoted text alone.
:directive_value
set "ENVY_VAL="
set "ENVY_UNQ=!ENVY_RAW:"=!"
set "ENVY_REST=!ENVY_RAW:~1!"
if not defined ENVY_REST (set "ENVY_BAD=malformed" & exit /b 0)
set "ENVY_REST_UNQ=!ENVY_REST:"=!"
if not "!ENVY_UNQ!"=="!ENVY_REST_UNQ!" (set "ENVY_BAD=malformed" & exit /b 0)
if "!ENVY_REST_UNQ!"=="!ENVY_REST!" (set "ENVY_BAD=malformed" & exit /b 0)
set "ENVY_AFTER=!ENVY_REST:~1!"
if not defined ENVY_AFTER (set "ENVY_BAD=empty" & exit /b 0)
set "ENVY_AFTER_UNQ=!ENVY_AFTER:"=!"
if "!ENVY_REST_UNQ!"=="!ENVY_AFTER_UNQ!" (set "ENVY_BAD=empty" & exit /b 0)
REM `for /f` skips leading delimiters, so with `"` as delimiter the value is token 1.
for /f tokens^=1^ delims^=^" %%v in ("!ENVY_RAW!") do set "ENVY_VAL=%%v"
if "!ENVY_VAL:~0,1!"==" " set "ENVY_BAD=malformed"
if "!ENVY_VAL:~-1!"==" " set "ENVY_BAD=malformed"
exit /b 0

REM :is_version -- errorlevel 0 when ENVY_V is MAJOR.MINOR.PATCH. Pure batch: a findstr pipe
REM costs a cmd and a process per call and re-parses `&` in the value.
:is_version
if not defined ENVY_V exit /b 1
set "ENVY_VX=!ENVY_V!"
for %%n in (0 1 2 3 4 5 6 7 8 9) do set "ENVY_VX=!ENVY_VX:%%n=!"
if not "!ENVY_VX!"==".." exit /b 1
if "!ENVY_V:~0,1!"=="." exit /b 1
if "!ENVY_V:~-1!"=="." exit /b 1
if not "!ENVY_V:..=!"=="!ENVY_V!" exit /b 1
exit /b 0

REM :is_absolute -- errorlevel 0 when ENVY_ABS (defined) names a drive or UNC root, as
REM std::filesystem::path::is_absolute does. `call` only.
:is_absolute
if "!ENVY_ABS:~0,2!"=="\\" exit /b 0
if "!ENVY_ABS:~0,2!"=="//" exit /b 0
if "!ENVY_ABS:~1,2!"==":\" exit /b 0
if "!ENVY_ABS:~1,2!"==":/" exit /b 0
exit /b 1

REM :version_lt -- errorlevel 0 when ENVY_LO is older than ENVY_HI, both MAJOR.MINOR.PATCH;
REM else 1. Field-wise integer compare: 0.10.0 > 0.2.0. `call` only.
:version_lt
for /f "tokens=1-6 delims=." %%a in ("!ENVY_LO!.!ENVY_HI!") do (
    if %%a LSS %%d exit /b 0
    if %%a GTR %%d exit /b 1
    if %%b LSS %%e exit /b 0
    if %%b GTR %%e exit /b 1
    if %%c LSS %%f exit /b 0
)
exit /b 1

REM :newer_held -- ENVY_VERSION becomes %1, a directory in this cache's envy\, if that holds
REM a usable envy newer than it. `call` only.
:newer_held
set "ENVY_V=%~1"
call :is_version
if errorlevel 1 exit /b 0
call :usable "!ENVY_CACHE!\envy\!ENVY_V!\envy.exe"
if not defined ENVY_BIN_OK exit /b 0
if not defined ENVY_VERSION goto :newer_held_yes
set "ENVY_LO=!ENVY_VERSION!"
set "ENVY_HI=!ENVY_V!"
call :version_lt
if errorlevel 1 exit /b 0
:newer_held_yes
set "ENVY_VERSION=!ENVY_V!"
exit /b 0

REM :guard_directive_version -- errorlevel 1 when the resolved envy predates the cache
REM directives this manifest uses. `call` only.
:guard_directive_version
set "ENVY_V=!ENVY_MIN_DIRECTIVE_VERSION!"
call :is_version
if errorlevel 1 exit /b 0
set "ENVY_V=!ENVY_VERSION!"
call :is_version
if errorlevel 1 exit /b 0
set "ENVY_LO=!ENVY_VERSION!"
set "ENVY_HI=!ENVY_MIN_DIRECTIVE_VERSION!"
call :version_lt
if errorlevel 1 exit /b 0
echo ERROR: !ENVY_MANIFEST! uses '@envy cache-local'/'cache-mode'/'state-dir', added in envy >&2
echo        !ENVY_MIN_DIRECTIVE_VERSION!, but resolves envy !ENVY_VERSION!. That envy ignores them >&2
echo        and would silently use the shared cache. Raise or remove the '@envy version' pin. >&2
exit /b 1

REM :check_version -- ENVY_VERSION and ENVY_VERSION_SRC in; clears ENVY_VERSION unless it
REM is MAJOR.MINOR.PATCH, deferring to the next tier. Delayed-expanded, so an `&` in a
REM mirror's `latest` is data, not a command.
:check_version
if not defined ENVY_VERSION exit /b 0
set "ENVY_V=!ENVY_VERSION!"
call :is_version
if not errorlevel 1 exit /b 0
echo WARNING: ignoring implausible envy version '!ENVY_VERSION!' from !ENVY_VERSION_SRC! >&2
set "ENVY_VERSION="
exit /b 0

REM :sha256 -- ENVY_HASH_FILE in, ENVY_HASH_OUT out; empty if no hasher produced a 64-digit
REM digest. certutil first (System32, survives PowerShell lockdowns), but it is a known
REM LOLBin some environments block -- hence the Get-FileHash fallback. `call` only.
:sha256
set "ENVY_HASH_OUT="
if exist "!ENVY_CERTUTIL!" (
    for /f "usebackq skip=1 tokens=*" %%h in (`^""!ENVY_CERTUTIL!" -hashfile "!ENVY_HASH_FILE!" SHA256 2^>nul^"`) do (
        if not defined ENVY_HASH_OUT set "ENVY_HASH_OUT=%%h"
    )
)
REM Windows 7/8 certutil grouped the digest into space-separated byte pairs; Win10+ not.
if defined ENVY_HASH_OUT set "ENVY_HASH_OUT=!ENVY_HASH_OUT: =!"
call :sha256_len_ok
if not defined ENVY_HASH_OUT (
    set "ENVY_SAFE_HASH_FILE=!ENVY_HASH_FILE:'=''!"
    for /f "usebackq tokens=*" %%h in (`^""!ENVY_POWERSHELL!" -NoProfile -Command "try{(Get-FileHash -LiteralPath '!ENVY_SAFE_HASH_FILE!' -Algorithm SHA256).Hash}catch{}" 2^>nul^"`) do set "ENVY_HASH_OUT=%%h"
    call :sha256_len_ok
)
exit /b 0

REM Not exactly 64 chars: certutil writes its status line to stdout, and a localized or
REM error line would be compared against a pin as a digest.
:sha256_len_ok
if not defined ENVY_HASH_OUT exit /b 0
if "!ENVY_HASH_OUT:~63,1!"=="" set "ENVY_HASH_OUT="
if defined ENVY_HASH_OUT if not "!ENVY_HASH_OUT:~64!"=="" set "ENVY_HASH_OUT="
exit /b 0

REM From the first lines, before delayed expansion.
:bang_path
echo ERROR: envy.bat cannot run from a path containing '!': "%ENVY_DIR%" >&2
exit /b 1

REM --project ahead of the caller's argv: this script belongs to one project; take_last
REM means a hand-typed --project wins. The dot keeps %~dp0's backslash off the quote.
REM envy install may rewrite this script; single lines ensure cmd.exe never reads past them.
:run
if /i "%~1"=="activate" goto :cmd_session
if /i "%~1"=="deactivate" goto :cmd_session
goto :exec
:cmd_session
if /i "%~2"=="cmd" goto :apply
goto :exec
REM `activate cmd`/`deactivate cmd` change the caller's session: cmd expands the line, then
REM `endlocal` drops our scope; envy's last line, `exit /b 0`, is the only way out with 0.
:apply
endlocal & (for /f "delims=" %%L in ('^""%ENVY_BIN%" --project "%~dp0." %*^"') do %%L) & exit /b 1
REM `endlocal` first: envy gets the caller's env, and a `!` argument survives. The failed
REM goto ends this batch (npm's cmd-shim trick): envy runs last, so its code is ours.
:exec
endlocal & goto #_undefined_# 2>nul || title %COMSPEC% & "%ENVY_BIN%" --project "%~dp0." %*
