# Install Elya on Windows from a GitHub release: no Rust needed.
#
#   irm https://raw.githubusercontent.com/Elvineej/Programming-language-with-a-toolchain/main/scripts/install.ps1 | iex
#
# Options (environment variables):
#   ELYA_VERSION=v0.1.0   a given release (default: the latest published one)
#   ELYA_HOME=...         where to install (default: %LOCALAPPDATA%\elya)
#   ELYA_ARCHIVE=path     install from a local archive instead (its .sha256
#                         must sit beside it); for testing and offline use
#
# It downloads elya-<version>-windows-x86_64.zip and its .sha256, checks the
# SHA-256, unpacks to ELYA_HOME, and adds ELYA_HOME\bin to your user PATH.
# Elya compiles to native code through clang, which must be installed too
# (e.g. winget install LLVM.LLVM).
$ErrorActionPreference = 'Stop'

$Repo = 'Elvineej/Programming-language-with-a-toolchain'
$HomeDir = if ($env:ELYA_HOME) { $env:ELYA_HOME } else { Join-Path $env:LOCALAPPDATA 'elya' }

function Say($m) { Write-Host "elya-install: $m" }
function Die($m) { Write-Host "elya-install: $m" -ForegroundColor Red; exit 1 }

if (-not [Environment]::Is64BitOperatingSystem) { Die 'only 64-bit Windows has a release build' }

$tmp = Join-Path ([IO.Path]::GetTempPath()) ("elya-install-" + [guid]::NewGuid())
New-Item -ItemType Directory -Path $tmp | Out-Null
try {
    if ($env:ELYA_ARCHIVE) {
        if (-not (Test-Path $env:ELYA_ARCHIVE)) { Die "no such archive: $env:ELYA_ARCHIVE" }
        if (-not (Test-Path "$env:ELYA_ARCHIVE.sha256")) { Die "no checksum beside it: $env:ELYA_ARCHIVE.sha256" }
        $archive = Split-Path $env:ELYA_ARCHIVE -Leaf
        Copy-Item $env:ELYA_ARCHIVE, "$env:ELYA_ARCHIVE.sha256" $tmp
    } else {
        [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
        $version = $env:ELYA_VERSION
        if (-not $version) {
            try { $latest = Invoke-RestMethod "https://api.github.com/repos/$Repo/releases/latest" }
            catch { Die "no published release found at github.com/$Repo/releases" }
            $version = $latest.tag_name
        }
        $archive = "elya-$version-windows-x86_64.zip"
        $base = "https://github.com/$Repo/releases/download/$version"
        Say "downloading $archive"
        try {
            Invoke-WebRequest "$base/$archive" -OutFile (Join-Path $tmp $archive) -UseBasicParsing
            Invoke-WebRequest "$base/$archive.sha256" -OutFile (Join-Path $tmp "$archive.sha256") -UseBasicParsing
        } catch { Die "could not download $base/$archive" }
    }

    $want = ((Get-Content (Join-Path $tmp "$archive.sha256") -Raw).Trim() -split '\s+')[0].ToLower()
    $got = (Get-FileHash (Join-Path $tmp $archive) -Algorithm SHA256).Hash.ToLower()
    if ($want -ne $got) { Die "SHA-256 check failed for ${archive}: not installing" }
    Say 'SHA-256 checked'

    $unpack = Join-Path $tmp 'unpack'
    Expand-Archive (Join-Path $tmp $archive) -DestinationPath $unpack
    if (-not (Test-Path (Join-Path $unpack 'elya\bin\elya.exe'))) { Die 'the archive has no elya\bin\elya.exe' }

    # Replace an earlier install only once the new one is unpacked and checked.
    $parent = Split-Path $HomeDir -Parent
    if (-not (Test-Path $parent)) { New-Item -ItemType Directory -Path $parent | Out-Null }
    if (Test-Path "$HomeDir.old") { Remove-Item "$HomeDir.old" -Recurse -Force }
    if (Test-Path $HomeDir) { Move-Item $HomeDir "$HomeDir.old" }
    Move-Item (Join-Path $unpack 'elya') $HomeDir
    if (Test-Path "$HomeDir.old") { Remove-Item "$HomeDir.old" -Recurse -Force }
    Say "installed to $HomeDir"
} finally {
    Remove-Item $tmp -Recurse -Force -ErrorAction SilentlyContinue
}

$bin = Join-Path $HomeDir 'bin'
$userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
if (-not (($userPath -split ';') -contains $bin)) {
    $new = if ($userPath) { "$userPath;$bin" } else { $bin }
    [Environment]::SetEnvironmentVariable('Path', $new, 'User')
    Say "added $bin to your user PATH (open a new terminal to use it)"
}
$env:Path = "$env:Path;$bin"

if (-not (Get-Command clang -ErrorAction SilentlyContinue)) {
    Say 'note: clang is not on your PATH; install LLVM (winget install LLVM.LLVM) before building programs'
}
Say "ready: run 'elya run hello.elya'"
