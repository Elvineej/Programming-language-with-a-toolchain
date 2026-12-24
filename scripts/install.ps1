# Install Elya on Windows from a GitHub release: no Rust needed.
#
#   irm https://raw.githubusercontent.com/Elvineej/Programming-language-with-a-toolchain/main/scripts/install.ps1 | iex
#
# Options (environment variables):
#   ELYA_VERSION=v0.2.0   a given release (default: the latest published one)
#   ELYA_HOME=...         where to install (default: %LOCALAPPDATA%\elya)
#   ELYA_ARCHIVE=path     install from a local archive instead (its .sha256
#                         must sit beside it); for testing and offline use
#   ELYA_TOOLCHAIN=own    bring the C compiler even where clang works already;
#                         `none`: never bring it
#
# It downloads elya-<version>-windows-x86_64.zip and its .sha256, checks the
# SHA-256, unpacks to ELYA_HOME, and adds ELYA_HOME\bin to your user PATH.
# Elya makes programs through a C compiler. Where there is no working clang, it brings
# one: zig (MIT license, about 100 MB, from the Python package index), kept in
# ELYA_HOME\toolchain. Nothing else is needed.
$ErrorActionPreference = 'Stop'
# The bar makes Windows PowerShell's downloads many times slower.
$ProgressPreference = 'SilentlyContinue'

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
    # The C compiler it brought before is still good.
    if (Test-Path "$HomeDir.old\toolchain") { Move-Item "$HomeDir.old\toolchain" (Join-Path $HomeDir 'toolchain') }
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

# LLVM's installer, run by winget, does not put clang on the PATH.
$llvm = Join-Path $env:ProgramFiles 'LLVM\bin'
if (-not (Get-Command clang -ErrorAction SilentlyContinue) -and (Test-Path (Join-Path $llvm 'clang.exe'))) {
    $userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
    if (-not (($userPath -split ';') -contains $llvm)) {
        [Environment]::SetEnvironmentVariable('Path', "$userPath;$llvm", 'User')
        Say "added $llvm (clang) to your user PATH (open a new terminal to use it)"
    }
    $env:Path = "$env:Path;$llvm"
}

# clang alone is not enough on Windows: the C headers and libraries come with
# Visual Studio's Build Tools. So build a program and see.
function Test-Clang {
    $ErrorActionPreference = 'Continue'  # clang's stderr is not this script's failure
    $dir = Join-Path ([IO.Path]::GetTempPath()) ("elya-clang-" + [Guid]::NewGuid())
    New-Item -ItemType Directory -Path $dir | Out-Null
    try {
        $c = Join-Path $dir 't.c'
        Set-Content -Path $c -Encoding ascii -Value "#include <stdio.h>`nint main(void) { return puts(`"ok`") < 0; }"
        & clang $c -o (Join-Path $dir 't.exe') 2>&1 | Out-Null
        return (($LASTEXITCODE -eq 0) -and (Test-Path (Join-Path $dir 't.exe')))
    } catch { return $false } finally { Remove-Item $dir -Recurse -Force -ErrorAction SilentlyContinue }
}

# The C compiler Elya brings (spec 2026-12-24-elya-toolchain).
$ZigVersion = '0.17.1'
$ZigUrl = 'https://files.pythonhosted.org/packages/c8/6c/2013114fa780f0cf490cdc98bdd5bf7dce706a5dbd86e50ec4132cf7d4b1/ziglang-0.17.1-py3-none-win_amd64.whl'
$ZigSha = '69c3dfc3aff6a297ec4017aa904782c0e450eb988982d7f675d83edce27526fb'
$Tool = Join-Path $HomeDir 'toolchain'
function Get-Toolchain {
    $mark = Join-Path $Tool 'version.txt'
    if ((Test-Path $mark) -and ((Get-Content $mark -Raw).Trim() -eq $ZigVersion)) { return }
    if (Test-Path $Tool) { Remove-Item $Tool -Recurse -Force }
    $file = Join-Path ([IO.Path]::GetTempPath()) ("elya-zig-" + [Guid]::NewGuid() + '.zip')
    try {
        Say 'downloading the C compiler that Elya uses (about 100 MB, once)'
        [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
        try { Invoke-WebRequest $ZigUrl -OutFile $file -UseBasicParsing } catch { Die "could not download $ZigUrl" }
        if ((Get-FileHash $file -Algorithm SHA256).Hash.ToLower() -ne $ZigSha) { Die 'SHA-256 check failed for the C compiler: not installing it' }
        Say 'unpacking it'
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $skip = '^lib/(libcxx|libcxxabi|libtsan|docs|libc/(wasi|darwin|netbsd|freebsd|openbsd|musl|glibc))/|^lib/libc/include/(?!any-windows-any/)'
        $root = [IO.Path]::GetFullPath($Tool) + [IO.Path]::DirectorySeparatorChar
        $zip = [IO.Compression.ZipFile]::OpenRead($file)
        try {
            foreach ($e in $zip.Entries) {
                if (-not $e.FullName.StartsWith('ziglang/') -or $e.FullName.EndsWith('/')) { continue }
                $name = $e.FullName.Substring(8)
                if ($name -match $skip) { continue }
                $to = [IO.Path]::GetFullPath((Join-Path $Tool $name))
                if (-not $to.StartsWith($root)) { Die "the archive names a file outside its folder: $name" }
                [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($to)) | Out-Null
                [IO.Compression.ZipFileExtensions]::ExtractToFile($e, $to, $true)
            }
        } finally { $zip.Dispose() }
        Set-Content -Path $mark -Value $ZigVersion -Encoding ascii
    } finally { Remove-Item $file -Force -ErrorAction SilentlyContinue }
}

# A program made and run with what is here now: what `elya run` will do.
function Test-Elya {
    $ErrorActionPreference = 'Continue'
    $dir = Join-Path ([IO.Path]::GetTempPath()) ("elya-try-" + [Guid]::NewGuid())
    New-Item -ItemType Directory -Path $dir | Out-Null
    try {
        $f = Join-Path $dir 'hello.elya'
        [IO.File]::WriteAllText($f, "pub fn main() { io.println(`"it works`") }`n")
        $script:said = (& (Join-Path $bin 'elya.exe') run $f 2>&1 | Out-String).Trim()
        return ($script:said -eq 'it works')
    } catch { $script:said = "$_"; return $false } finally { Remove-Item $dir -Recurse -Force -ErrorAction SilentlyContinue }
}

$own = $env:ELYA_TOOLCHAIN
if ($own -eq 'own' -or ($own -ne 'none' -and (Test-Path $Tool)) -or
    ($own -ne 'none' -and -not ((Get-Command clang -ErrorAction SilentlyContinue) -and (Test-Clang)))) {
    Get-Toolchain
}
Say 'making a first program (the first time takes a minute or two)'
$works = Test-Elya
if (-not $works -and $own -ne 'none' -and -not (Test-Path $Tool)) {
    # The clang here is not good enough after all.
    Get-Toolchain
    $works = Test-Elya
}
if ($works) {
    # An editor that waits for it looks for this.
    Set-Content -Path (Join-Path $HomeDir 'ready.txt') -Value (& (Join-Path $bin 'elya.exe') --version | Select-Object -First 1) -Encoding ascii
    Say "ready: run 'elya run hello.elya'"
} else {
    Say 'NOT READY: Elya could not make a program here. It said:'
    Write-Host $said
    if ($own -eq 'none') { Say 'Without ELYA_TOOLCHAIN=none this script brings a C compiler of its own.' }
    exit 1
}
