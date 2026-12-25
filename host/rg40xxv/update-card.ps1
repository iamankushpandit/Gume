# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

<#
Updates Braino on a card that already has it, and keeps the players.

    update-card.ps1 -Update braino-rg40xxv-update.zip
    update-card.ps1 -Update braino-rg40xxv-update.zip -Drive E

The card has two partitions (board/genimage.cfg): BRAINO, a FAT partition
holding the whole system -- the kernel `Image`, which carries everything in
it, the two device trees and the boot menu -- and BRAINODATA, where the
players, their scores and levels, the Wi-Fi network and the settings live.
Writing the card image replaces both. This replaces only the files on
BRAINO, so BRAINODATA is never touched.

No administrator needed: Windows mounts BRAINO as an ordinary drive and this
copies files onto it. Each file is written beside the old one and then
renamed over it, so a card pulled out half-way still has a whole kernel --
the old one or the new one. Eject the card before taking it out.

The loader before the partitions (U-Boot) is not part of the update. A
release whose loader changed says so in its notes, and needs the card image.
#>
param(
    [string] $Update,
    [string] $Drive
)
$ErrorActionPreference = 'Stop'

# What the update is, and all it may contain: genimage.cfg's boot.vfat.
$Files = @(
    'Image',
    'sun50i-h700-anbernic-rg40xx-v.dtb',
    'sun50i-h700-anbernic-rg40xx-v-v2-panel.dtb',
    'extlinux/extlinux.conf'
)

function Get-BrainoDrives {
    @(Get-Volume | Where-Object {
        $_.FileSystemLabel -eq 'BRAINO' -and $_.DriveLetter -and
        (Test-Path ("{0}:\Image" -f $_.DriveLetter)) -and
        (Test-Path ("{0}:\extlinux\extlinux.conf" -f $_.DriveLetter))
    })
}

if (-not $Update) {
    Write-Host 'Usage: update-card.ps1 -Update <braino-rg40xxv-update.zip> [-Drive <letter>]'
    $found = Get-BrainoDrives
    if ($found.Count -eq 0) {
        Write-Host 'No Braino card found. Put the card in a reader and run this again.'
    } else {
        Write-Host ('Braino cards: ' + (($found | ForEach-Object { "$($_.DriveLetter):" }) -join ' '))
    }
    exit 0
}
if (-not (Test-Path $Update)) { throw "No such file: $Update" }

# Which card. One Braino card is taken without asking; more than one, or a
# -Drive that is not a Braino card, is refused rather than guessed.
if ($Drive) {
    $letter = $Drive.TrimEnd(':', '\').ToUpper()
    $vol = Get-BrainoDrives | Where-Object { [string]$_.DriveLetter -eq $letter }
    if (-not $vol) { throw "$($letter): is not a Braino card (no BRAINO label, Image and extlinux)." }
} else {
    $vols = Get-BrainoDrives
    if ($vols.Count -eq 0) { throw 'No Braino card found. Put the card in a reader, or use the card image for a new card.' }
    if ($vols.Count -gt 1) { throw ('More than one Braino card: ' + (($vols | ForEach-Object { "$($_.DriveLetter):" }) -join ' ') + '. Say which with -Drive.') }
    $letter = [string]$vols[0].DriveLetter
}
$root = "$($letter):\"

# The update holds exactly the boot partition's files, and nothing else.
$work = Join-Path ([IO.Path]::GetTempPath()) ("braino-update-" + [guid]::NewGuid().ToString('N'))
Expand-Archive -Path $Update -DestinationPath $work
try {
    $inside = @(Get-ChildItem -Path $work -Recurse -File | ForEach-Object {
        $_.FullName.Substring($work.Length + 1).Replace('\', '/')
    } | Sort-Object)
    $expected = @($Files | Sort-Object)
    if (($inside -join '|') -ne ($expected -join '|')) {
        throw ("This is not a Braino update. Expected: " + ($expected -join ', ') + "; found: " + ($inside -join ', '))
    }

    Write-Host "Updating Braino on $($letter): -- the players, scores and settings stay."
    foreach ($f in $Files) {
        $from = Join-Path $work $f
        $to = Join-Path $root ($f.Replace('/', '\'))
        $dir = Split-Path $to -Parent
        if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir | Out-Null }
        $new = "$to.new"
        Copy-Item -LiteralPath $from -Destination $new -Force
        Move-Item -LiteralPath $new -Destination $to -Force
        Write-Host ("  {0,-45} {1,10:N0} bytes" -f $f, (Get-Item -LiteralPath $to).Length)
    }
    Write-VolumeCache -DriveLetter $letter
    Write-Host ''
    Write-Host "Done. Eject $($letter): (right-click it in File Explorer, Eject) before taking the card out."
} finally {
    Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue
}
