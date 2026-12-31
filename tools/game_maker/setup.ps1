# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# The game maker's starter for Windows. It does one thing: fetch a Python
# into .game-maker\runtime (no installer, no administrator, nothing outside
# this repository), then hand over to setup.py, which does everything else
# the same way on every computer. Safe to run again; a download that was
# cut off carries on where it stopped.
#
#   Right-click > Run with PowerShell, or double-click setup-windows.cmd

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"

# Started by a program that PowerShell 7 started (npx, a .cmd), this one is
# told to look for its modules among PowerShell 7's, and has no Get-FileHash.
if ($PSVersionTable.PSVersion.Major -lt 6) { $env:PSModulePath = Join-Path $PSHOME "Modules" }

# python-build-standalone: CPython built to run from any folder.
# Pinned, with the checksums its release publishes.
$Release = "20261215"
$Version = "3.12.16"
$Builds = @{
    "AMD64" = @("x86_64-pc-windows-msvc", "b5bd28026facbca690b9bd546d98e638a1fa9351298de0896f0d31073c4e7a81", 45)
    "ARM64" = @("aarch64-pc-windows-msvc", "a842b95eceea309be6ab2bafc75c53babf777b8a587ea77d972bca227305e64c", 41)
}

$Repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$Work = Join-Path $Repo ".game-maker"
$Downloads = Join-Path $Work "downloads"
$Runtime = Join-Path $Work "runtime"
$Python = Join-Path $Runtime "python\python.exe"

if (-not (Test-Path $Python)) {
    $arch = $env:PROCESSOR_ARCHITECTURE
    if (-not $Builds.ContainsKey($arch)) { throw "This Windows is $arch; the game maker runs on x64 and ARM64." }
    $triple, $sha, $mb = $Builds[$arch]
    $name = "cpython-$Version+$Release-$triple-install_only.tar.gz"
    $url = "https://github.com/astral-sh/python-build-standalone/releases/download/$Release/" + $name.Replace("+", "%2B")
    $file = Join-Path $Downloads $name
    New-Item -ItemType Directory -Force $Downloads, $Runtime | Out-Null
    Write-Host "Downloading Python $Version for $arch (about $mb MB), from"
    Write-Host "  $url"
    # curl.exe and tar.exe come with Windows 10 and 11. Named by their full
    # path: Git for Windows can put its own tar first on PATH, and GNU tar
    # reads "C:\..." as a host to fetch from. -C - resumes.
    $System32 = Join-Path $env:SystemRoot "System32"
    & (Join-Path $System32 "curl.exe") -L --fail -C - --progress-bar -o $file $url
    if ($LASTEXITCODE -ne 0) { throw "The download stopped. Run setup again to carry on." }
    $got = (Get-FileHash -Algorithm SHA256 $file).Hash.ToLower()
    if ($got -ne $sha) {
        Remove-Item $file
        throw "The download is not the file that was published (checksum $got). Run setup again."
    }
    Write-Host "Checked: sha256 $sha"
    & (Join-Path $System32 "tar.exe") -xzf $file -C $Runtime
    if ($LASTEXITCODE -ne 0) { throw "Could not unpack $file." }
}

& $Python (Join-Path $PSScriptRoot "setup.py") @args
exit $LASTEXITCODE
