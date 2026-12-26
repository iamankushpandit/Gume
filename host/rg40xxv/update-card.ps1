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

    update-card.ps1

It shows every card and USB disk in the PC with a number beside each Braino
card for this console, asks which one, downloads the newest update if it is
not beside the script, and asks once more before it writes. The PC's own
disks are never listed.

    update-card.ps1 -Update braino-rg40xxv-update.zip             # this update
    update-card.ps1 -Update braino-rg40xxv-update.zip -Drive E    # and this drive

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

-PretendDrives <file> is the card update test's: a list of
made-up drives, each of them a folder, shown in place of the real ones.
#>
param(
    [string] $Update,
    [string] $Drive,
    [string] $PretendDrives,
    [switch] $OwnWindow
)
$ErrorActionPreference = 'Stop'

# What the update is, and all it may contain: genimage.cfg's boot.vfat.
$Files = @(
    'Image',
    'sun50i-h700-anbernic-rg40xx-v.dtb',
    'sun50i-h700-anbernic-rg40xx-v-v2-panel.dtb',
    'extlinux/extlinux.conf'
)

# ---- Choosing the card. This part is the same, word for word, in both
# updaters: host/rpizero2w/update-card.ps1 and host/rg40xxv/update-card.ps1.
# The card update test compares them.
$CardNames = @{
    'rpizerow'  = 'Raspberry Pi Zero W / WH'
    'rpizero2w' = 'Raspberry Pi Zero 2 W'
    'rg40xxv'   = 'Anbernic RG40XX V'
}

# A question, answered at the keyboard, or from a file in the test. $null
# means there is nobody to answer.
function Ask($question) {
    if ([Console]::IsInputRedirected) {
        Write-Host "$question "
        return [Console]::In.ReadLine()
    }
    return [string](Read-Host $question)
}

# The end of the script. A window that opened for it stays until it is read.
function Leave($code) {
    if ($OwnWindow) { [void](Ask 'Press Enter to close this window') }
    exit $code
}

# Which console a card is for, by the files on the drives it shows; $null for
# a card that is not Braino's.
function Get-CardKind($roots) {
    foreach ($r in $roots) {
        if (Test-Path (Join-Path $r 'bcm2710-rpi-zero-2-w.dtb')) { return 'rpizero2w' }
        if (Test-Path (Join-Path $r 'bcm2708-rpi-zero-w.dtb')) { return 'rpizerow' }
        if ((Test-Path (Join-Path $r 'sun50i-h700-anbernic-rg40xx-v.dtb')) -and
            (Test-Path (Join-Path $r 'extlinux\extlinux.conf'))) { return 'rg40xxv' }
    }
    return $null
}

# Every card and USB disk in the PC. The PC's own disks are left out: the one
# Windows runs from, and any that is neither removable nor on USB. An empty
# reader has no size, and is left out too.
function Get-Plugged {
    if ($PretendDrives) {
        foreach ($p in (Get-Content -Raw -LiteralPath $PretendDrives | ConvertFrom-Json)) { $p }
        return
    }
    $removable = @(Get-CimInstance Win32_DiskDrive | Where-Object { $_.MediaType -like 'Removable*' } |
        ForEach-Object { [int]$_.Index })
    foreach ($d in (Get-Disk | Sort-Object Number)) {
        if ($d.IsBoot -or $d.IsSystem -or $d.Size -le 0) { continue }
        if (@('USB', 'SD', 'MMC') -notcontains [string]$d.BusType -and $removable -notcontains [int]$d.Number) { continue }
        $roots = @(Get-Partition -DiskNumber $d.Number -ErrorAction SilentlyContinue |
            Where-Object { $_.DriveLetter -and $_.DriveLetter -ne [char]0 } | ForEach-Object { "$($_.DriveLetter):\" })
        [pscustomobject]@{ Disk = [int]$d.Number; Name = [string]$d.FriendlyName; Size = [int64]$d.Size; Roots = $roots }
    }
}

# Shows everything plugged in, and a number beside each card this updater can
# update. Gives back the one chosen, with its Kind, or $null.
function Select-Card([string[]] $kinds, [string] $only) {
    while ($true) {
        $choices = @()
        Write-Host ''
        Write-Host 'Cards and USB disks in this PC:'
        Write-Host ''
        $shown = 0
        foreach ($c in Get-Plugged) {
            $shown++
            $kind = Get-CardKind $c.Roots
            $mark = '-'
            $colour = 'DarkGray'
            if (-not $kind) { $what = 'not a Braino card' }
            elseif ($kinds -notcontains $kind) { $what = "Braino, $($CardNames[$kind]): $only" }
            else {
                $what = "Braino, $($CardNames[$kind])"
                $choices += [pscustomobject]@{ Card = $c; Kind = $kind }
                $mark = [string]$choices.Count
                $colour = 'Green'
            }
            $letters = (@($c.Roots | ForEach-Object { ([string]$_).Substring(0, 2) }) -join ' ')
            Write-Host ('  {0}   {1,-5} {2,7:N1} GB   {3,-28} {4}' -f $mark, $letters, ($c.Size / 1GB), $c.Name, $what) -ForegroundColor $colour
        }
        if ($shown -eq 0) { Write-Host '  None.' -ForegroundColor DarkGray }
        Write-Host ''
        if ($choices.Count -eq 0) {
            Write-Host 'None of them is a card this updater can update.'
            $answer = Ask 'Put the card in and press Enter to look again, or type Q to stop'
            if ($null -eq $answer -or $answer.Trim() -eq 'q') { return $null }
            continue
        }
        while ($true) {
            $answer = Ask 'Which card do you want to update? Type its number and press Enter, or Q to stop'
            if ($null -eq $answer -or $answer.Trim() -eq 'q') { return $null }
            $n = 0
            if ([int]::TryParse($answer.Trim(), [ref]$n) -and $n -ge 1 -and $n -le $choices.Count) { return $choices[$n - 1] }
            Write-Host "There is no card with the number '$($answer.Trim())'. The numbers are the green ones at the left."
        }
    }
}

# Yes, or anything else, which is no.
function Confirm-Update($question) {
    $answer = Ask "$question Type Y for yes or N for no, then press Enter"
    return ($null -ne $answer -and @('y', 'yes') -contains $answer.Trim())
}

# The newest release's update for this console: the one beside the script if
# it is that one, or downloaded beside it. With no internet, the one there.
function Get-NewestUpdate($kind, $series) {
    $name = "braino-$kind-update"
    $zipHere = Join-Path $PSScriptRoot "$name.zip"
    $shaHere = Join-Path $PSScriptRoot "$name.sha256"
    $have = (Test-Path $zipHere) -and (Test-Path $shaHere)
    if ($PretendDrives) {
        if (-not $have) { throw "No $name.zip beside the script." }
        return $zipHere
    }
    $ProgressPreference = 'SilentlyContinue'
    try {
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        $all = Invoke-RestMethod -UseBasicParsing 'https://api.github.com/repos/iamankushpandit/Gume/releases?per_page=100'
        $newest = @($all | Where-Object { -not $_.draft -and -not $_.prerelease -and $_.tag_name -match "^$series-v\d" })[0]
        $from = "https://github.com/iamankushpandit/Gume/releases/download/$($newest.tag_name)/$name"
        Invoke-WebRequest -UseBasicParsing "$from.sha256" -OutFile "$shaHere.new"
        $want = ((Get-Content "$shaHere.new" -TotalCount 1) -split '\s+')[0]
        if (-not (Test-Path $zipHere) -or (Get-FileHash -Algorithm SHA256 -LiteralPath $zipHere).Hash -ne $want) {
            Write-Host "Downloading Braino $($newest.tag_name -replace '^.*-v', '') for the $($CardNames[$kind]) ..."
            Invoke-WebRequest -UseBasicParsing "$from.zip" -OutFile "$zipHere.new"
            Move-Item -Force -LiteralPath "$zipHere.new" -Destination $zipHere
        }
        Move-Item -Force -LiteralPath "$shaHere.new" -Destination $shaHere
    } catch {
        Remove-Item -Force -ErrorAction SilentlyContinue -LiteralPath "$zipHere.new", "$shaHere.new"
        if (-not $have) { throw "The update could not be downloaded ($($_.Exception.Message)). Check the internet and run this again." }
        Write-Host 'The internet did not answer, so this uses the update beside the script.'
    }
    return $zipHere
}
# ---- End of the part that is the same in both.

# Which card: the one named, if it is one, or the one chosen from the list.
$root = $null
if ($Drive) {
    $letter = $Drive.TrimEnd(':', '\').ToUpper()
    $found = @(Get-Plugged | Where-Object { $_.Roots -contains "$($letter):\" })
    if ($found.Count -ne 1 -or (Get-CardKind @("$($letter):\")) -ne 'rg40xxv') { throw "$($letter): is not a Braino card for the RG40XX V." }
    $root = "$($letter):\"
} else {
    $chosen = Select-Card @('rg40xxv') 'it has an updater of its own'
    if (-not $chosen) { Write-Host 'Nothing written.'; exit 1 }
    $root = @($chosen.Card.Roots | Where-Object { (Get-CardKind @($_)) -eq 'rg40xxv' })[0]
}
if (-not $Update) { $Update = Get-NewestUpdate 'rg40xxv' 'card-rg40xxv' }
if (-not (Test-Path -LiteralPath $Update)) { throw "No such file: $Update" }

# Its checksum, when the .sha256 file is beside it.
$sums = [IO.Path]::ChangeExtension((Resolve-Path -LiteralPath $Update).ProviderPath, '.sha256')
if (Test-Path -LiteralPath $sums) {
    $want = ((Get-Content -LiteralPath $sums -TotalCount 1) -split '\s+')[0]
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $Update).Hash -ne $want) { throw 'This update does not match its .sha256 file. Download both again.' }
}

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

    Write-Host ''
    Write-Host 'Braino on the card is replaced. The players, their scores and levels, the settings and the Wi-Fi network stay.'
    if (-not (Confirm-Update "Put the update on $root ?")) { Write-Host 'Nothing written.'; exit 1 }
    if ((Get-CardKind @($root)) -ne 'rg40xxv') { throw 'The card is not there any more. Nothing written.' }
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
    if (-not $PretendDrives) { Write-VolumeCache -DriveLetter $root.Substring(0, 1) }
    Write-Host ''
    Write-Host "Done. Eject $root (right-click it in File Explorer, Eject) before taking the card out." -ForegroundColor Green
} finally {
    Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue
}
