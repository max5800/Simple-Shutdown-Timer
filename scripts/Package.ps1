#requires -Version 7.2
[CmdletBinding()]
param(
    [string] $BuildDir = 'build',
    [string] $OutputDir = 'dist',
    [ValidatePattern('^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\z')]
    [string] $Version = '0.0.0',
    [switch] $Verify
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$name = 'SimpleShutdownTimer.exe'
$exe = Join-Path $OutputDir $name
$sums = Join-Path $OutputDir 'SHA256SUMS'

function Test-Candidate([string] $Path) {
    $file = Get-Item -LiteralPath $Path
    if ($file.Length -le 0 -or $file.Length -gt 1MB) { throw 'Review executable size (expected at most 1 MiB).' }
    $info = $file.VersionInfo
    if ($info.FileVersion -cne $Version -or $info.ProductVersion -cne $Version -or
        $info.FileVersionRaw -ne [version]"$Version.0" -or $info.ProductVersionRaw -ne [version]"$Version.0" -or
        $info.OriginalFilename -cne $name) { throw 'Unexpected version resource.' }

    $headers = & dumpbin.exe /nologo /headers $file.FullName
    if ($LASTEXITCODE -or !($headers -match '^\s*8664\s+machine\b')) { throw 'Expected an x64 executable.' }
    $imports = & dumpbin.exe /nologo /dependents $file.FullName
    if ($LASTEXITCODE) { throw 'Cannot inspect dependencies.' }
    $dlls = @($imports | Where-Object { $_ -match '^\s+.+\.dll\s*$' } | ForEach-Object { $_.Trim() })
    if (!$dlls.Count) { throw 'No imports found.' }
    foreach ($dll in $dlls) {
        if ($dll -notmatch '^(kernel32|user32|shell32|advapi32|powrprof|gdi32|ole32|comctl32|bcrypt|ntdll|api-ms-win-core-realtime-l1-1-1)\.dll$') {
            throw 'Review unexpected runtime dependency.'
        }
    }

    $bytes = [IO.File]::ReadAllBytes($file.FullName)
    $text = [Text.Encoding]::Latin1.GetString($bytes)
    $license = Get-Content -LiteralPath "$PSScriptRoot/../LICENSE" -Raw
    if (!$text.Replace("`r`n", "`n").Contains($license.Replace("`r`n", "`n"))) { throw 'Missing MIT notice.' }
    # Check single-byte and UTF-16LE strings, including unaligned strings.
    if ($text.Replace("`0", '') -match '\.pdb\b|RSDS|(?<![a-z])[a-z]:[\\/]|[\\/](users|home|build|runner|workspace)[\\/]') {
        throw 'Review possible debug metadata or embedded path.'
    }
    Write-Host "$name $Version x64 | $($file.Length) bytes | $($dlls -join ', ')"
    return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant()
}

if (!$Verify) {
    $source = Join-Path $BuildDir "Release/$name"
    $hash = Test-Candidate $source
    # Never overwrite an earlier candidate or mix in files from another build.
    $null = New-Item -ItemType Directory -Path $OutputDir
    Copy-Item -LiteralPath $source -Destination $exe
    Set-Content -LiteralPath $sums -Value "$hash  $name" -Encoding ascii
}

$files = @(Get-ChildItem -LiteralPath $OutputDir -Force)
if ($files.Count -ne 2 -or $name -cnotin $files.Name -or 'SHA256SUMS' -cnotin $files.Name -or
    ($files | Where-Object { $_.PSIsContainer -or $_.LinkType })) { throw 'Expected only the EXE and SHA256SUMS.' }
$hash = Test-Candidate $exe
$record = Get-Content -LiteralPath $sums -Raw -Encoding ascii
if ($record -cnotmatch "\A$hash  SimpleShutdownTimer\.exe(\r?\n)?\z") { throw 'Invalid SHA256SUMS or checksum mismatch.' }
Write-Host "Verified SHA-256: $hash"
