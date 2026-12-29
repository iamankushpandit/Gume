<# : Update Braino on a memory card. Double-click this file in Windows.
@echo off
:: SPDX-License-Identifier: GPL-3.0-or-later
:: SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
::
:: Part of Braino! -- https://github.com/iamankushpandit/Gume
:: Free software under GPL-3.0-or-later. Reusing any part of this file, in
:: any work, must keep this notice, credit iamankushpandit as the
:: author, and stay under the same licence with corresponding source
:: offered. See LICENSE and NOTICE.md.
::
:: This is a text file and all of the updater is in it: these few lines start
:: Windows' own PowerShell on the rest of the file, below.
setlocal EnableExtensions DisableDelayedExpansion
title Update Braino on a memory card
set "BRAINO_UPDATER=%~f0"
set BRAINO_ARGS=0
:next
if "%~1"=="" goto start
set /a BRAINO_ARGS+=1 >nul
set "BRAINO_ARG%BRAINO_ARGS%=%~1"
shift
goto next
:start
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -Command "try { . ([scriptblock]::Create([IO.File]::ReadAllText($env:BRAINO_UPDATER))) } catch { Write-Host $_; exit 9 }"
set BRAINO_CODE=%errorlevel%
if %BRAINO_CODE% GEQ 2 echo The updater could not start. Nothing was written.
if %BRAINO_CODE% GEQ 2 pause
exit /b %BRAINO_CODE%

Updates Braino on a memory card that already has it, and keeps the players.
For the Raspberry Pi Zero W, Zero WH and Zero 2 W, and the Anbernic RG40XX V.

  1. Put the card in the computer and double-click this file.
  2. Windows asks for administrator rights. Press Yes.
  3. Type the number beside your card and press Enter.
  4. Type Y and press Enter. Wait until it says Done, then eject the card.

WHEN WINDOWS BLOCKS THIS FILE. Windows is wary of every file that comes from
the internet and is not signed by a company it knows, and this one is not.
Look at the address you downloaded it from: it must begin with
https://github.com/iamankushpandit/Gume/. Then:

  - The browser says it is not commonly downloaded: choose Keep.
  - "Windows protected your PC": press More info, then Run anyway.
  - "Open File - Security Warning": press Run.
  - Smart App Control blocked it, or there is no Run anyway: right-click the
    file, choose Properties, tick Unblock at the bottom, press OK, and
    double-click it again.

It shows every card and USB disk in the computer, with a number beside each
card that has Braino. The computer's own disks are never listed and cannot be
chosen. It downloads the newest update for the card chosen, unless that is
beside this file already. If it cannot, it says so and uses the one beside
this file, which may be older. It names the version it would write, and asks
once more before it writes.

From a command prompt it takes an update and a disk:

    Update-Braino-Card.cmd -Update braino-rpizero2w-update.zip -Disk 2

An update given with -Update needs its .sha256 file beside it; both are on
the card-rpi-v<version> or card-rg40xxv-v<version> release.

A RASPBERRY PI CARD has three partitions (host/rpizero2w/board/genimage.cfg):
BRAINO, the firmware and the kernel; BRAINOSYS, the system and Braino; and
BRAINODATA, where the players, their scores and levels, the Wi-Fi network
and the settings live. Writing the card image replaces all three. The update
(tools/pack_pi_update.py) is the first two, byte for byte, and this writes
those two and never the third: every write is inside partition 1 or 2 as
the card's own partition table places them, and the script stops before
writing if either would reach BRAINODATA.

It refuses, before writing anything:
  - an update whose SHA-256 is not the one in its .sha256 file, or whose
    parts are not the ones its own list names;
  - a card that is not a Braino Pi card: three partitions, BRAINO with the
    Pi's firmware on it, then BRAINOSYS and BRAINODATA;
  - an update for the other board (the Zero W's kernel is zImage, the
    Zero 2 W's is Image);
  - a card whose partitions do not start and end where the update's do.
    A release that moved them needs the card image, and says so.

Then it writes the system, then the boot partition, reads both back and
compares them with the update's SHA-256, and reads BRAINODATA before and
after to show it did not change. Windows cannot write a system partition,
which is ext4, as files; this is why it needs an administrator. A card
pulled out half-way still has its players: run the update again.

AN RG40XX V CARD has two (host/rg40xxv/board/genimage.cfg): BRAINO, a FAT
partition holding the whole system, and BRAINODATA with the players. The
update is the files on BRAINO and a list saying which version they are, and
this copies the files onto it as Windows mounts it, each beside the old one and then renamed over it, so a card
pulled out half-way still has a whole kernel. That needs no administrator:
if the rights are refused, it goes on for these cards alone. The loader
before the partitions (U-Boot) is not part of the update. A release whose
loader changed says so in its notes, and needs the card image.

-CardImage <file> updates a Raspberry Pi card image file instead of a card --
a backup taken with dd, say. It is also how this is tested, on small made-up
cards (tools/pi_update_test.py). -PretendDrives <file> is the test's too: a
list of made-up drives, shown in place of the real ones.
#>
$ErrorActionPreference = 'Stop'

# What was typed after the file's name, if anything: see the top.
$Update = ''; $Disk = -1; $CardImage = ''; $PretendDrives = ''; $Elevated = $false
$Here = Split-Path -Parent $env:BRAINO_UPDATER

# The kernel tells the boards apart: genimage.cfg's boot.vfat.
$Kernels = @{ 'rpizero2w' = 'IMAGE'; 'rpizerow' = 'ZIMAGE' }
$PiParts = @('braino-update.txt', 'boot.vfat', 'rootfs.ext4')
$HandheldFiles = @(
    'Image',
    'sun50i-h700-anbernic-rg40xx-v.dtb',
    'sun50i-h700-anbernic-rg40xx-v-v2-panel.dtb',
    'extlinux/extlinux.conf'
)
$PiKinds = @('rpizerow', 'rpizero2w')
$LargestCard = 512GB
$chunk = 4MB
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

# The end. The window closes with it, so it stays until somebody has read it.
function Leave($code) {
    if ($PretendDrives -or -not $CardImage) { [void](Ask 'Press Enter to close this window') }
    exit $code
}

# The name of a drive, as File Explorer shows it.
function Get-DriveLabel($root) {
    if ($PretendDrives) { return [string]@((Get-Pretend).Drives | Where-Object { $_.Roots -contains $root })[0].Label }
    try { return ([IO.DriveInfo][string]$root).VolumeLabel } catch { return '' }
}

# Which console a card is for, by the files on the drives it shows; $null for
# a card that is not Braino's. Another Linux for the RG40XX V has the same
# files, so its drive must be called BRAINO as well. For a Raspberry Pi card,
# Read-Card reads the names of all three partitions from the card itself.
function Get-CardKind($roots) {
    foreach ($r in $roots) {
        if (Test-Path -LiteralPath (Join-Path $r 'bcm2710-rpi-zero-2-w.dtb')) { return 'rpizero2w' }
        if (Test-Path -LiteralPath (Join-Path $r 'bcm2708-rpi-zero-w.dtb')) { return 'rpizerow' }
        if ((Test-Path -LiteralPath (Join-Path $r 'sun50i-h700-anbernic-rg40xx-v.dtb')) -and
            (Test-Path -LiteralPath (Join-Path $r 'extlinux\extlinux.conf')) -and
            (Get-DriveLabel $r) -eq 'BRAINO') { return 'rg40xxv' }
    }
    return $null
}

# ---- What is plugged in. This part only asks Windows, and writes nothing.
# The test runs it by itself on the computer the test is on.
function Get-Pretend { Get-Content -Raw -LiteralPath $PretendDrives | ConvertFrom-Json }

# Every disk there is. Own: Windows runs or starts from it.
function Get-EveryDisk {
    if ($PretendDrives) {
        foreach ($p in (Get-Pretend).Drives) { $p }
        return
    }
    $removable = @(Get-CimInstance Win32_DiskDrive | Where-Object { $_.MediaType -like 'Removable*' } |
        ForEach-Object { [int]$_.Index })
    foreach ($d in (Get-Disk | Sort-Object Number)) {
        $roots = @(Get-Partition -DiskNumber $d.Number -ErrorAction SilentlyContinue |
            Where-Object { $_.DriveLetter -and $_.DriveLetter -ne [char]0 } | ForEach-Object { "$($_.DriveLetter):\" })
        [pscustomobject]@{
            Disk = [int]$d.Number; Name = [string]$d.FriendlyName; Size = [int64]$d.Size
            Bus = [string]$d.BusType; Removable = ($removable -contains [int]$d.Number)
            Own = ($d.IsBoot -or $d.IsSystem -or $roots -contains "$($env:SystemDrive)\")
            Roots = $roots
        }
    }
}

# The cards and USB disks among them. The computer's own disks are left out:
# the one Windows runs from, and any that is neither removable nor on USB. An
# empty reader has no size, and is left out too.
function Get-Plugged {
    foreach ($d in Get-EveryDisk) {
        if ($d.Own -or $d.Size -le 0) { continue }
        if (@('USB', 'SD', 'MMC') -notcontains $d.Bus -and -not $d.Removable) { continue }
        $d
    }
}
# ---- End of what is plugged in.

# Shows everything plugged in, and a number beside each card that can be
# updated. Gives back the one chosen, with its Kind, or $null.
function Select-Card([string[]] $kinds) {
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
            elseif ($kinds -notcontains $kind) { $what = "Braino, $($CardNames[$kind]): needs administrator rights" }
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
            Write-Host 'None of them is a card that can be updated.'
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

# Is the card chosen still the one in the computer?
function Assert-SameCard {
    $now = @(Get-Plugged | Where-Object { $_.Disk -eq $chosen.Card.Disk })
    if ($now.Count -ne 1 -or $now[0].Size -ne $chosen.Card.Size -or $now[0].Name -ne $chosen.Card.Name -or
        (Get-CardKind $now[0].Roots) -ne $chosen.Kind) {
        throw 'The cards in the PC changed since the list was shown. Nothing written. Run this again.'
    }
}

# The newest release's update for this console: the one beside this file if
# it is that one, or downloaded beside it. When that fails, whatever the
# reason, the one there, saying that it may be older.
function Get-NewestUpdate($kind) {
    $series = 'card-rpi'
    if ($kind -eq 'rg40xxv') { $series = 'card-rg40xxv' }
    $name = "braino-$kind-update"
    $zipHere = Join-Path $Here "$name.zip"
    $shaHere = Join-Path $Here "$name.sha256"
    $have = (Test-Path -LiteralPath $zipHere) -and (Test-Path -LiteralPath $shaHere)
    if ($PretendDrives -and (Get-Pretend).Download -ne 'fails') {
        if (-not $have) { throw "No $name.zip beside the script." }
        return $zipHere
    }
    $ProgressPreference = 'SilentlyContinue'
    try {
        if ($PretendDrives) { throw 'a made-up failure' }
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        $all = Invoke-RestMethod -UseBasicParsing 'https://api.github.com/repos/iamankushpandit/Gume/releases?per_page=100'
        $newest = @($all | Where-Object { -not $_.draft -and -not $_.prerelease -and $_.tag_name -match "^$series-v\d" })[0]
        $from = "https://github.com/iamankushpandit/Gume/releases/download/$($newest.tag_name)/$name"
        # Not onto a name with [ ] in it: -OutFile reads those as a pattern.
        $new = Join-Path ([IO.Path]::GetTempPath()) ('braino-' + [guid]::NewGuid().ToString('N'))
        Invoke-WebRequest -UseBasicParsing "$from.sha256" -OutFile "$new.sha256"
        $want = ((Get-Content -LiteralPath "$new.sha256" -TotalCount 1) -split '\s+')[0]
        if (-not (Test-Path -LiteralPath $zipHere) -or (Get-FileHash -Algorithm SHA256 -LiteralPath $zipHere).Hash -ne $want) {
            Write-Host "Downloading Braino $($newest.tag_name -replace '^.*-v', '') for the $($CardNames[$kind]) ..."
            Invoke-WebRequest -UseBasicParsing "$from.zip" -OutFile "$new.zip"
            Move-Item -Force -LiteralPath "$new.zip" -Destination $zipHere
        }
        Move-Item -Force -LiteralPath "$new.sha256" -Destination $shaHere
    } catch {
        if ($new) { Remove-Item -Force -ErrorAction SilentlyContinue -LiteralPath "$new.zip", "$new.sha256" }
        if (-not $have) { throw "The update could not be downloaded ($($_.Exception.Message)). Nothing written. Check the internet and run this again." }
        Write-Host "The newest update could not be downloaded ($($_.Exception.Message))." -ForegroundColor Yellow
        Write-Host 'This uses the one beside this file, which may be older. Look at its version below before you type Y.' -ForegroundColor Yellow
    }
    return $zipHere
}

# The update's checksum. Gives back its full path.
function Get-CheckedUpdate {
    if (-not (Test-Path -LiteralPath $Update)) { throw "No such file: $Update" }
    $updatePath = (Resolve-Path -LiteralPath $Update).ProviderPath
    $shaPath = [IO.Path]::ChangeExtension($updatePath, '.sha256')
    if (-not (Test-Path -LiteralPath $shaPath)) {
        throw "No $(Split-Path $shaPath -Leaf) beside the update. Download it from the same release; the update is not written without it."
    }
    $line = @(Get-Content -LiteralPath $shaPath | Where-Object { $_ -match '^\s*([0-9a-fA-F]{64})\s+\*?(.+?)\s*$' -and $Matches[2] -eq (Split-Path $updatePath -Leaf) })
    if ($line.Count -ne 1) { throw "$(Split-Path $shaPath -Leaf) has no checksum for $(Split-Path $updatePath -Leaf)." }
    $want = ($line[0] -replace '^\s*([0-9a-fA-F]{64}).*$', '$1').ToLower()
    Write-Host 'Checking the update ...'
    $got = (Get-FileHash -Algorithm SHA256 -LiteralPath $updatePath).Hash.ToLower()
    if ($got -ne $want) { throw "The update's SHA-256 is $got, and its .sha256 file says $want. Download it again." }
    return $updatePath
}

# An update's own list, braino-update.txt: a name, "=" and a value a line.
function Read-List($text) {
    $list = @{}
    foreach ($l in ($text -split "`n")) { if ($l -match '^(\w+)=(.*)$') { $list[$Matches[1]] = $Matches[2].Trim() } }
    $list
}

# ---- An RG40XX V card: files copied onto BRAINO.
function Update-Handheld {
    $root = @($chosen.Card.Roots | Where-Object { (Get-CardKind @($_)) -eq 'rg40xxv' })[0]
    $updatePath = Get-CheckedUpdate
    # The update holds exactly the boot partition's files, and its list.
    $work = Join-Path ([IO.Path]::GetTempPath()) ('braino-update-' + [guid]::NewGuid().ToString('N'))
    try {
        [IO.Compression.ZipFile]::ExtractToDirectory($updatePath, $work)
        $inside = @(Get-ChildItem -LiteralPath $work -Recurse -File | ForEach-Object {
            $_.FullName.Substring($work.Length + 1).Replace('\', '/')
        } | Sort-Object)
        # Its list came with 5.17; an update from before has the files alone.
        $listed = $inside -contains 'braino-update.txt'
        $inside = @($inside | Where-Object { $_ -ne 'braino-update.txt' })
        $expected = @($HandheldFiles | Sort-Object)
        if (($inside -join '|') -ne ($expected -join '|')) {
            throw ('This is not a Braino update for the RG40XX V. Expected: ' + ($expected -join ', ') + '; found: ' + ($inside -join ', '))
        }
        $which = 'this older Braino'
        if ($listed) {
            $m = Read-List ([IO.File]::ReadAllText((Join-Path $work 'braino-update.txt')))
            if ($m.board -ne 'rg40xxv' -or -not $m.version) { throw 'This is not a Braino update for the RG40XX V: braino-update.txt names another console, or no version.' }
            $which = "Braino $($m.version)"
            Write-Host "The update: $which for the $($CardNames['rg40xxv'])."
        } else {
            Write-Host 'The update does not say which version of Braino it is: it was made before Braino 5.17.' -ForegroundColor Yellow
        }
        Write-Host ''
        Write-Host "The card: $($chosen.Card.Name), $(([string]$root).Substring(0, 2)), a $($CardNames['rg40xxv'])'s."
        Write-Host 'Braino on it is replaced. The players, their scores and levels, the settings and the Wi-Fi network stay.'
        if (-not (Confirm-Update "Put $which on this card?")) { Write-Host 'Nothing written.'; return 1 }
        Assert-SameCard
        foreach ($f in $HandheldFiles) {
            $from = Join-Path $work $f
            $to = Join-Path $root ($f.Replace('/', '\'))
            $dir = Split-Path $to -Parent
            if (-not (Test-Path -LiteralPath $dir)) { New-Item -ItemType Directory -Path $dir | Out-Null }
            $new = "$to.new"
            Copy-Item -LiteralPath $from -Destination $new -Force
            Move-Item -LiteralPath $new -Destination $to -Force
            Write-Host ('  {0,-45} {1,10:N0} bytes' -f $f, (Get-Item -LiteralPath $to).Length)
        }
        if (-not $PretendDrives) { Write-VolumeCache -DriveLetter $root.Substring(0, 1) }
    } finally {
        Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue
    }
    Write-Host ''
    Write-Host 'Done. Eject the card (right-click it in File Explorer, Eject), put it in the console and switch it on.' -ForegroundColor Green
    return 0
}

# ---- A Raspberry Pi card: two partitions written byte for byte.
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;
public static class BrainoPiDisk {
    [DllImport("kernel32.dll", SetLastError=true, CharSet=CharSet.Unicode)]
    public static extern SafeFileHandle CreateFile(string name, uint access, uint share, IntPtr sec, uint disp, uint flags, IntPtr tmpl);
    [DllImport("kernel32.dll", SetLastError=true)]
    public static extern bool WriteFile(SafeFileHandle h, IntPtr buf, uint n, out uint done, IntPtr ov);
    [DllImport("kernel32.dll", SetLastError=true)]
    public static extern bool ReadFile(SafeFileHandle h, IntPtr buf, uint n, out uint done, IntPtr ov);
    [DllImport("kernel32.dll", SetLastError=true)]
    public static extern bool SetFilePointerEx(SafeFileHandle h, long dist, out long newPos, uint method);
    [DllImport("kernel32.dll", SetLastError=true)]
    public static extern bool FlushFileBuffers(SafeFileHandle h);
    [DllImport("kernel32.dll", SetLastError=true)]
    public static extern bool DeviceIoControl(SafeFileHandle h, uint code, IntPtr inBuf, uint inLen, IntPtr outBuf, uint outLen, out uint ret, IntPtr ov);
}
'@
$GENERIC_READ = [uint32]2147483648; $GENERIC_WRITE = [uint32]1073741824
$SHARE_RW = [uint32]3; $OPEN_EXISTING = [uint32]3
$NO_BUFFERING = [uint32]0x20000000; $WRITE_THROUGH = [uint32]2147483648
$FSCTL_LOCK_VOLUME = [uint32]0x00090018; $FSCTL_DISMOUNT_VOLUME = [uint32]0x00090020

# One sector-aligned buffer, which a card opened without Windows' cache needs.
$raw = [Runtime.InteropServices.Marshal]::AllocHGlobal($chunk + 4096)
$buf = [IntPtr](($raw.ToInt64() + 4095) -band (-bnot [int64]4095))
$bytes = New-Object byte[] $chunk

function Win32Err { [Runtime.InteropServices.Marshal]::GetLastWin32Error() }
function Open-Target($write) {
    $access = $GENERIC_READ
    if ($write) { $access = $access -bor $GENERIC_WRITE }
    $flags = [uint32]0
    if (-not $CardImage) { $flags = $NO_BUFFERING; if ($write) { $flags = $flags -bor $WRITE_THROUGH } }
    $h = [BrainoPiDisk]::CreateFile($script:dev, $access, $SHARE_RW, [IntPtr]::Zero, $OPEN_EXISTING, $flags, [IntPtr]::Zero)
    if ($h.IsInvalid) { throw "Cannot open the card (Windows error $(Win32Err))." }
    $h
}
# Reads $n bytes at $off into $bytes. $n is a whole number of sectors.
function Read-At($h, [int64]$off, [int]$n) {
    $np = [int64]0
    if (-not [BrainoPiDisk]::SetFilePointerEx($h, $off, [ref]$np, 0)) { throw "Seek to $off failed (Windows error $(Win32Err))." }
    $done = [uint32]0
    if (-not [BrainoPiDisk]::ReadFile($h, $buf, [uint32]$n, [ref]$done, [IntPtr]::Zero) -or $done -ne $n) {
        throw "Reading the card at $off failed (Windows error $(Win32Err))."
    }
    [Runtime.InteropServices.Marshal]::Copy($buf, $bytes, 0, $n)
}
function Write-At($h, [int64]$off, [int]$n) {
    $np = [int64]0
    if (-not [BrainoPiDisk]::SetFilePointerEx($h, $off, [ref]$np, 0)) { throw "Seek to $off failed (Windows error $(Win32Err))." }
    [Runtime.InteropServices.Marshal]::Copy($bytes, 0, $buf, $n)
    $done = [uint32]0
    if (-not [BrainoPiDisk]::WriteFile($h, $buf, [uint32]$n, [ref]$done, [IntPtr]::Zero) -or $done -ne $n) {
        throw "Writing the card at $off failed (Windows error $(Win32Err))."
    }
}
function Hex($hash) { ([BitConverter]::ToString($hash)).Replace('-', '').ToLower() }
function Hash-Range($h, [int64]$start, [int64]$length, $what) {
    $sha = [Security.Cryptography.SHA256]::Create()
    for ($off = [int64]0; $off -lt $length; $off += $chunk) {
        $n = [int][math]::Min([int64]$chunk, $length - $off)
        Write-Progress -Activity $what -PercentComplete ([int](100 * $off / $length))
        Read-At $h ($start + $off) $n
        [void]$sha.TransformBlock($bytes, 0, $n, $null, 0)
    }
    [void]$sha.TransformFinalBlock($bytes, 0, 0)
    Write-Progress -Activity $what -Completed
    Hex $sha.Hash
}
# Reads a zip entry into $bytes, as much as there is up to a chunk.
function Fill-From($stream) {
    $n = 0
    while ($n -lt $chunk) { $r = $stream.Read($bytes, $n, $chunk - $n); if ($r -le 0) { break }; $n += $r }
    $n
}
function U16($b, $o) { [int][BitConverter]::ToUInt16($b, $o) }
function U32($b, $o) { [int64][BitConverter]::ToUInt32($b, $o) }

# The card's three partitions, its board and its labels, read from the card
# itself rather than from what Windows mounted.
function Read-Card($h) {
    Read-At $h 0 512
    if ($bytes[510] -ne 0x55 -or $bytes[511] -ne 0xAA) { throw 'This is not a Braino Pi card: it has no partition table.' }
    $parts = @()
    for ($i = 0; $i -lt 4; $i++) {
        $e = 446 + 16 * $i
        $type = [int]$bytes[$e + 4]
        if ($type -ne 0) { $parts += , @($type, ((U32 $bytes ($e + 8)) * 512), ((U32 $bytes ($e + 12)) * 512)) }
    }
    $types = ($parts | ForEach-Object { '{0:X2}' -f $_[0] }) -join ','
    if ($types -ne '0C,83,83') {
        throw "This is not a Braino Pi card: a Braino Pi card has three partitions, FAT then two Linux, and this one has $($parts.Count) ($types)."
    }

    # BRAINO: the volume label and the names in the root of the FAT.
    $boot = $parts[0][1]
    Read-At $h $boot 512
    $perSector = U16 $bytes 11; $perCluster = [int]$bytes[13]; $reserved = U16 $bytes 14
    $fats = [int]$bytes[16]; $rootEntries = U16 $bytes 17
    $fatSize = U16 $bytes 22; if ($fatSize -eq 0) { $fatSize = U32 $bytes 36 }
    $rootCluster = U32 $bytes 44
    if (@(512, 1024, 2048, 4096) -notcontains $perSector -or $perCluster -eq 0 -or $fats -eq 0) {
        throw 'This is not a Braino Pi card: its first partition is not FAT.'
    }
    $firstData = $reserved + $fats * $fatSize + [math]::Floor(($rootEntries * 32 + $perSector - 1) / $perSector)
    $root = New-Object System.Collections.Generic.List[byte]
    if ($rootEntries -gt 0) {
        $len = [int]([math]::Ceiling($rootEntries * 32 / 512) * 512)
        Read-At $h ($boot + ($reserved + $fats * $fatSize) * $perSector) $len
        $root.AddRange([byte[]]$bytes[0..($rootEntries * 32 - 1)])
    } else {
        $cluster = $rootCluster
        for ($k = 0; $k -lt 64 -and $cluster -ge 2 -and $cluster -lt 0x0FFFFFF8; $k++) {
            $len = $perCluster * $perSector
            Read-At $h ($boot + ($firstData + ($cluster - 2) * $perCluster) * $perSector) $len
            $root.AddRange([byte[]]$bytes[0..($len - 1)])
            $at = $boot + $reserved * $perSector + $cluster * 4
            Read-At $h ($at - ($at % 512)) 512
            $cluster = (U32 $bytes ($at % 512)) -band 0x0FFFFFFF
        }
    }
    $rootBytes = $root.ToArray()
    $label = ''; $names = @()
    for ($i = 0; $i + 32 -le $rootBytes.Length; $i += 32) {
        if ($rootBytes[$i] -eq 0) { break }
        if ($rootBytes[$i] -eq 0xE5 -or $rootBytes[$i + 11] -eq 0x0F) { continue }
        $base = [Text.Encoding]::ASCII.GetString($rootBytes, $i, 8).TrimEnd()
        $ext = [Text.Encoding]::ASCII.GetString($rootBytes, $i + 8, 3).TrimEnd()
        if ($rootBytes[$i + 11] -band 0x08) { $label = ($base + $ext).Trim() }
        elseif ($ext) { $names += "$base.$ext" } else { $names += $base }
    }
    if ($label -ne 'BRAINO' -or $names -notcontains 'BOOTCODE.BIN' -or $names -notcontains 'START.ELF') {
        throw 'This is not a Braino Pi card: its first partition is not BRAINO with the Raspberry Pi firmware on it.'
    }
    $board = $null
    foreach ($b in $Kernels.Keys) { if ($names -contains $Kernels[$b]) { $board = $b } }
    if (-not $board) { throw 'This is not a Braino Pi card: there is no Raspberry Pi kernel on BRAINO.' }

    # BRAINOSYS and BRAINODATA: the ext4 labels.
    $labels = @()
    foreach ($p in $parts[1], $parts[2]) {
        Read-At $h ($p[1] + 1024) 1024
        if ((U16 $bytes 0x38) -ne 0xEF53) { $labels += '(not ext4)'; continue }
        $labels += [Text.Encoding]::ASCII.GetString($bytes, 0x78, 16).TrimEnd([char]0)
    }
    if ($labels[0] -ne 'BRAINOSYS' -or $labels[1] -ne 'BRAINODATA') {
        throw "This is not a Braino Pi card: its second and third partitions are '$($labels[0])' and '$($labels[1])', not BRAINOSYS and BRAINODATA."
    }
    @{ Board = $board; Boot = $parts[0]; System = $parts[1]; Data = $parts[2] }
}

# What the update says it is, and whether it is that. Sets $m and $plan.
function Read-PiUpdate($updatePath) {
    $script:zip = [IO.Compression.ZipFile]::OpenRead($updatePath)
    $inside = @($script:zip.Entries | ForEach-Object { $_.FullName } | Sort-Object)
    if (($inside -join '|') -ne (($PiParts | Sort-Object) -join '|')) {
        throw ('This is not a Braino Pi update. Expected: ' + ($PiParts -join ', ') + '; found: ' + ($inside -join ', '))
    }
    $reader = New-Object IO.StreamReader($script:zip.GetEntry('braino-update.txt').Open())
    $m = Read-List $reader.ReadToEnd()
    $reader.Close()
    foreach ($k in 'board', 'version', 'boot_offset', 'boot_size', 'boot_sha256', 'system_offset', 'system_size', 'system_sha256', 'data_offset') {
        if (-not $m.ContainsKey($k)) { throw "This is not a Braino Pi update: braino-update.txt has no $k." }
    }
    if (-not $Kernels.ContainsKey($m.board)) { throw "This update is for '$($m.board)', which is not a Raspberry Pi Zero." }
    $plan = @(
        @{ Name = 'rootfs.ext4'; What = 'the system (BRAINOSYS)'; Offset = [int64]$m.system_offset; Size = [int64]$m.system_size; Sha = $m.system_sha256 },
        @{ Name = 'boot.vfat'; What = 'the boot partition (BRAINO)'; Offset = [int64]$m.boot_offset; Size = [int64]$m.boot_size; Sha = $m.boot_sha256 }
    )
    foreach ($p in $plan) {
        $e = $script:zip.GetEntry($p.Name)
        if ($e.Length -ne $p.Size -or $p.Size % 512 -ne 0) { throw "This is not a Braino Pi update: $($p.Name) is $($e.Length) bytes, and its list says $($p.Size)." }
        $sha = [Security.Cryptography.SHA256]::Create()
        $s = $e.Open()
        while (($n = Fill-From $s) -gt 0) { [void]$sha.TransformBlock($bytes, 0, $n, $null, 0) }
        [void]$sha.TransformFinalBlock($bytes, 0, 0); $s.Close()
        if ((Hex $sha.Hash) -ne $p.Sha) { throw "This update is damaged: $($p.Name) does not match its list. Download it again." }
    }
    $script:m = $m
    $script:plan = $plan
}

# Is it this board's card, laid out as the update is? Looked at before the
# question and again after it: a card can be changed for another meanwhile.
function Get-CheckedCard {
    $h = Open-Target $false
    try { $card = Read-Card $h } finally { $h.Close() }
    if ($card.Board -ne $m.board) {
        throw "This card is a $($CardNames[$card.Board])'s, and the update is for the $($CardNames[$m.board]). Download $('braino-' + $card.Board + '-update.zip') instead."
    }
    $layout = @(
        @($card.Boot[1], $card.Boot[2], [int64]$m.boot_offset, [int64]$m.boot_size),
        @($card.System[1], $card.System[2], [int64]$m.system_offset, [int64]$m.system_size)
    )
    foreach ($l in $layout) {
        if ($l[0] -ne $l[2] -or $l[1] -ne $l[3]) {
            throw "This release lays the card out differently from the Braino already on it, so it cannot be put over it. Write the card image instead (the players are not kept); the release notes say so."
        }
    }
    if ($card.Data[1] -ne [int64]$m.data_offset) {
        throw 'This release puts BRAINODATA somewhere else, so it cannot be put over this card. Write the card image instead (the players are not kept).'
    }
    # Nothing written may reach the data partition. The checks above already
    # mean it cannot; this says so where the writing is decided.
    foreach ($p in $plan) {
        if ($p.Offset + $p.Size -gt $card.Data[1]) { throw "Refusing: $($p.Name) would reach BRAINODATA." }
    }
    $card
}

function Update-PiCard {
    # 1. The update: its checksum, then its own list of what is in it.
    Read-PiUpdate (Get-CheckedUpdate)
    Write-Host "The update: Braino $($m.version) for the $($CardNames[$m.board])."

    # 2. The card: a file of the test's or somebody's own, or the one chosen
    # from Get-Plugged, which has none of the computer's disks in it.
    if ($CardImage) {
        $script:dev = (Resolve-Path -LiteralPath $CardImage).ProviderPath
        $where = $script:dev
    } else {
        $number = $chosen.Card.Disk
        if ($chosen.Card.Size -gt $LargestCard) {
            throw ('Disk {0} ({1}, {2:N1} GB) is too big to be a card. Nothing written.' -f $number, $chosen.Card.Name, ($chosen.Card.Size / 1GB))
        }
        Assert-SameCard
        $script:dev = "\\.\PhysicalDrive$number"
        $where = "disk $number ($($chosen.Card.Name), {0:N1} GB)" -f ($chosen.Card.Size / 1GB)
    }
    $card = Get-CheckedCard

    Write-Host ''
    Write-Host "The card: $where, a $($CardNames[$card.Board])'s."
    Write-Host 'Braino on it is replaced. The players, their scores and levels, the settings and the Wi-Fi network stay.'
    if ($chosen) {
        if (-not (Confirm-Update "Put Braino $($m.version) on this card?")) { Write-Host 'Nothing written.'; return 1 }
        Assert-SameCard
        $card = Get-CheckedCard
        Write-Host 'Writing. This takes a few minutes; leave the card in.'
    }

    $h = Open-Target $false
    $dataBefore = Hash-Range $h $card.Data[1] $card.Data[2] 'Reading BRAINODATA'
    $h.Close()

    # 3. Keep Windows off the card: lock and dismount BRAINO, and hold it.
    if (-not $CardImage) {
        foreach ($p in @(Get-Partition -DiskNumber $number -ErrorAction SilentlyContinue)) {
            $path = $null
            if ($p.DriveLetter -and $p.DriveLetter -ne [char]0) { $path = "\\.\$($p.DriveLetter):" }
            else { $path = @($p.AccessPaths | Where-Object { $_ -like '\\?\Volume*' })[0]; if ($path) { $path = $path.TrimEnd('\') } }
            if (-not $path) { continue }
            $vh = [BrainoPiDisk]::CreateFile($path, ($GENERIC_READ -bor $GENERIC_WRITE), $SHARE_RW, [IntPtr]::Zero, $OPEN_EXISTING, 0, [IntPtr]::Zero)
            if ($vh.IsInvalid) { throw "Cannot open $path on the card (Windows error $(Win32Err)). Close anything using the card." }
            $ret = [uint32]0
            if (-not [BrainoPiDisk]::DeviceIoControl($vh, $FSCTL_LOCK_VOLUME, [IntPtr]::Zero, 0, [IntPtr]::Zero, 0, [ref]$ret, [IntPtr]::Zero)) { throw "Cannot lock $path (Windows error $(Win32Err)). Close any window showing the card." }
            if (-not [BrainoPiDisk]::DeviceIoControl($vh, $FSCTL_DISMOUNT_VOLUME, [IntPtr]::Zero, 0, [IntPtr]::Zero, 0, [ref]$ret, [IntPtr]::Zero)) { throw "Cannot dismount $path (Windows error $(Win32Err))." }
            $script:volumes += $vh
        }
    }

    # 4. The system first, then the boot partition, each straight from the zip.
    $h = Open-Target $true
    foreach ($p in $plan) {
        $s = $script:zip.GetEntry($p.Name).Open()
        for ($off = [int64]0; $off -lt $p.Size; $off += $n) {
            Write-Progress -Activity "Writing $($p.What)" -PercentComplete ([int](100 * $off / $p.Size))
            $n = Fill-From $s
            if ($n -le 0) { throw "$($p.Name) ended early." }
            Write-At $h ($p.Offset + $off) $n
        }
        $s.Close()
        Write-Progress -Activity "Writing $($p.What)" -Completed
    }
    [void][BrainoPiDisk]::FlushFileBuffers($h); $h.Close()

    # 5. Read it all back through a fresh handle, past any cache.
    $h = Open-Target $false
    foreach ($p in $plan) {
        $back = Hash-Range $h $p.Offset $p.Size "Checking $($p.What)"
        if ($back -ne $p.Sha) { throw "The card does not hold what was written to $($p.What). Run the update again." }
        Write-Host ("  {0,-30} written and checked" -f $p.What)
    }
    $dataAfter = Hash-Range $h $card.Data[1] $card.Data[2] 'Reading BRAINODATA'
    $h.Close()
    if ($dataAfter -ne $dataBefore) { throw 'BRAINODATA changed while the card was being updated. Nothing in this script writes there; check the card in the console.' }
    Write-Host ("  {0,-30} unchanged" -f 'the players (BRAINODATA)')
    Write-Host ''
    if ($CardImage) {
        Write-Host "Done: $where holds Braino $($m.version), with its players."
    } else {
        Write-Host 'Done. Eject the card (right-click it in File Explorer, Eject), put it in the Pi and switch it on.' -ForegroundColor Green
    }
    return 0
}

# ---- Administrator rights. Windows gives them to a program as it starts, so
# this file is started again with them, in a window of its own. Gives back
# whether this window may go on to a Raspberry Pi card.
function Get-Rights {
    if ($PretendDrives) { $admin = $Elevated -or (Get-Pretend).Rights -eq 'has them' }
    else {
        $admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole(
            [Security.Principal.WindowsBuiltInRole]::Administrator)
    }
    if ($admin) { return $true }
    if (-not $Elevated) {
        # Two quotes at each end: cmd takes the outer pair off, and a file
        # called "Update-Braino-Card (1).cmd" still arrives whole.
        $again = "/d /c `"`"$($env:BRAINO_UPDATER)`" -Elevated"
        if ($Update) { $again += " -Update `"$((Resolve-Path -LiteralPath $Update).ProviderPath)`"" }
        if ($Disk -ge 0) { $again += " -Disk $Disk" }
        if ($PretendDrives) { $again += " -PretendDrives `"$PretendDrives`"" }
        $again += '"'
        $cmd = Join-Path $env:SystemRoot 'System32\cmd.exe'
        Write-Host 'Writing a card needs administrator rights. Windows asks for them now: press Yes.'
        try {
            if (-not $PretendDrives) { Start-Process -FilePath $cmd -Verb RunAs -ArgumentList $again }
            elseif ((Get-Pretend).Rights -eq 'refused') { throw 'refused' }
            else {
                # The test's: the same command, in this window, and waited for.
                $p = Start-Process -FilePath $cmd -NoNewWindow -PassThru -ArgumentList $again
                [void]$p.Handle
                $p.WaitForExit()
                exit $p.ExitCode
            }
            Write-Host 'It goes on in the new window.'
            exit 0
        } catch {
            Write-Host ''
        }
    }
    Write-Host 'Without administrator rights a Raspberry Pi card cannot be updated; an RG40XX V card can.' -ForegroundColor Yellow
    Write-Host 'For a Raspberry Pi card, double-click the file again and press Yes.'
    return $false
}

$failed = 1
$zip = $null
$volumes = @()
$chosen = $null
try {
    for ($i = 1; $i -le [int]$env:BRAINO_ARGS; $i++) {
        $word = [Environment]::GetEnvironmentVariable("BRAINO_ARG$i")
        if ($word -eq '-Elevated') { $Elevated = $true; continue }
        $i++
        $value = $null
        if ($i -le [int]$env:BRAINO_ARGS) { $value = [Environment]::GetEnvironmentVariable("BRAINO_ARG$i") }
        if ($word -eq '-Update' -and $value) { $Update = $value }
        elseif ($word -eq '-Disk' -and $value -match '^\d{1,4}$') { $Disk = [int]$value }
        elseif ($word -eq '-CardImage' -and $value) { $CardImage = $value }
        elseif ($word -eq '-PretendDrives' -and $value) { $PretendDrives = $value }
        else { throw "'$word $value' is not something this updater knows. Double-click it, or give it -Update <zip> and -Disk <number>." }
    }

    if ($CardImage) {
        if (-not $Update) { throw 'Say which update with -Update.' }
        $failed = Update-PiCard
    } else {
        $kinds = @('rg40xxv')
        if (Get-Rights) { $kinds += $PiKinds }
        if ($Disk -lt 0) { $chosen = Select-Card $kinds }
        else {
            $named = @(Get-Plugged | Where-Object { $_.Disk -eq $Disk })
            if ($named.Count -ne 1) { throw "Disk $Disk is not a card or a USB disk in this PC. Nothing written." }
            $kind = Get-CardKind $named[0].Roots
            if (-not $kind) { throw "Disk $Disk ($($named[0].Name)) is not a Braino card. Nothing written." }
            if ($kinds -notcontains $kind) { throw "Disk $Disk ($($named[0].Name)) needs administrator rights. Nothing written." }
            $chosen = [pscustomobject]@{ Card = $named[0]; Kind = $kind }
        }
        if (-not $chosen) { Write-Host 'Nothing written.' }
        else {
            if (-not $Update) { $Update = Get-NewestUpdate $chosen.Kind }
            if ($chosen.Kind -eq 'rg40xxv') { $failed = Update-Handheld }
            else {
                if ($PretendDrives) {
                    $CardImage = [string]$chosen.Card.Image
                    if (-not $CardImage) { throw 'A made-up drive with no card image. Nothing written.' }
                }
                $failed = Update-PiCard
            }
        }
    }
}
catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
}
finally {
    foreach ($vh in $volumes) { $vh.Close() }
    if ($zip) { $zip.Dispose() }
    [Runtime.InteropServices.Marshal]::FreeHGlobal($raw)
}
Leave $failed
