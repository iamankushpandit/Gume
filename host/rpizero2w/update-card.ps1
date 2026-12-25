# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

<#
Updates Braino on a Raspberry Pi Zero card that already has it, and keeps the
players. For both boards: the Zero 2 W and the Zero W / WH.

    update-card.ps1                                          # lists the Braino Pi cards
    update-card.ps1 -Update braino-rpizero2w-update.zip -Disk 2

Run it from PowerShell opened as administrator, with the update's .sha256
file beside it (both are on the card-rpi-v<version> release). It asks you to
type the disk number again before it writes anything.

The card has three partitions (host/rpizero2w/board/genimage.cfg): BRAINO,
the firmware and the kernel; BRAINOSYS, the system and Braino; and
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

-CardImage <file> updates a card image file instead of a card -- a backup
taken with dd or write-card.ps1 -Backup, say. It is also how this script is
tested, on a small image with a marker file in its data partition.
#>
param(
    [string] $Update,
    [int] $Disk = -1,
    [string] $CardImage
)
$ErrorActionPreference = 'Stop'

# The kernel tells the boards apart: genimage.cfg's boot.vfat.
$Kernels = @{ 'rpizero2w' = 'IMAGE'; 'rpizerow' = 'ZIMAGE' }
$BoardNames = @{ 'rpizero2w' = 'Raspberry Pi Zero 2 W'; 'rpizerow' = 'Raspberry Pi Zero W / WH' }
$Parts = @('braino-update.txt', 'boot.vfat', 'rootfs.ext4')
$LargestCard = 512GB
$chunk = 4MB

function Get-Cards {
    $removable = @(Get-CimInstance Win32_DiskDrive | Where-Object { $_.MediaType -like 'Removable*' } |
        ForEach-Object { [int]$_.Index })
    @(Get-Disk | Where-Object {
        (@('SD', 'MMC') -contains [string]$_.BusType -or $removable -contains [int]$_.Number) -and
        -not $_.IsBoot -and -not $_.IsSystem -and $_.Size -gt 0 -and $_.Size -le $LargestCard
    })
}

function Show-Cards {
    $shown = 0
    foreach ($c in Get-Cards) {
        foreach ($p in @(Get-Partition -DiskNumber $c.Number -ErrorAction SilentlyContinue)) {
            if (-not $p.DriveLetter -or $p.DriveLetter -eq [char]0) { continue }
            $root = "$($p.DriveLetter):\"
            $board = $null
            if (Test-Path "$root\bcm2710-rpi-zero-2-w.dtb") { $board = 'rpizero2w' }
            elseif (Test-Path "$root\bcm2708-rpi-zero-w.dtb") { $board = 'rpizerow' }
            if (-not $board) { continue }
            Write-Host ('  -Disk {0}   {1}:   {2}   {3:N1} GB   {4}' -f $c.Number, $p.DriveLetter, $c.FriendlyName, ($c.Size / 1GB), $BoardNames[$board])
            $shown++
        }
    }
    if ($shown -eq 0) { Write-Host '  None found. Put the card in a reader and run this again.' }
}

if (-not $Update -or ($Disk -lt 0 -and -not $CardImage)) {
    Write-Host 'Braino cards for a Raspberry Pi Zero:'
    Show-Cards
    Write-Host ''
    Write-Host 'Then: update-card.ps1 -Update <braino-rpizero2w-update.zip or braino-rpizerow-update.zip> -Disk <number>'
    exit 0
}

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

$zip = $null
$volumes = @()
try {
    # 1. The update: its checksum, then its own list of what is in it.
    $updatePath = (Resolve-Path -LiteralPath $Update).ProviderPath
    $shaPath = [IO.Path]::ChangeExtension($updatePath, '.sha256')
    if (-not (Test-Path $shaPath)) {
        throw "No $(Split-Path $shaPath -Leaf) beside the update. Download it from the same release; the update is not written without it."
    }
    $line = @(Get-Content $shaPath | Where-Object { $_ -match '^\s*([0-9a-fA-F]{64})\s+\*?(.+?)\s*$' -and $Matches[2] -eq (Split-Path $updatePath -Leaf) })
    if ($line.Count -ne 1) { throw "$(Split-Path $shaPath -Leaf) has no checksum for $(Split-Path $updatePath -Leaf)." }
    $want = ($line[0] -replace '^\s*([0-9a-fA-F]{64}).*$', '$1').ToLower()
    Write-Host 'Checking the update ...'
    $got = (Get-FileHash -Algorithm SHA256 -LiteralPath $updatePath).Hash.ToLower()
    if ($got -ne $want) { throw "The update's SHA-256 is $got, and its .sha256 file says $want. Download it again." }

    $zip = [IO.Compression.ZipFile]::OpenRead($updatePath)
    $inside = @($zip.Entries | ForEach-Object { $_.FullName } | Sort-Object)
    if (($inside -join '|') -ne (($Parts | Sort-Object) -join '|')) {
        throw ('This is not a Braino Pi update. Expected: ' + ($Parts -join ', ') + '; found: ' + ($inside -join ', '))
    }
    $reader = New-Object IO.StreamReader($zip.GetEntry('braino-update.txt').Open())
    $m = @{}
    foreach ($l in ($reader.ReadToEnd() -split "`n")) { if ($l -match '^(\w+)=(.*)$') { $m[$Matches[1]] = $Matches[2].Trim() } }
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
        $e = $zip.GetEntry($p.Name)
        if ($e.Length -ne $p.Size -or $p.Size % 512 -ne 0) { throw "This is not a Braino Pi update: $($p.Name) is $($e.Length) bytes, and its list says $($p.Size)." }
        $sha = [Security.Cryptography.SHA256]::Create()
        $s = $e.Open()
        while (($n = Fill-From $s) -gt 0) { [void]$sha.TransformBlock($bytes, 0, $n, $null, 0) }
        [void]$sha.TransformFinalBlock($bytes, 0, 0); $s.Close()
        if ((Hex $sha.Hash) -ne $p.Sha) { throw "This update is damaged: $($p.Name) does not match its list. Download it again." }
    }
    Write-Host "The update: Braino $($m.version) for the $($BoardNames[$m.board])."

    # 2. The card.
    if ($CardImage) {
        $script:dev = (Resolve-Path -LiteralPath $CardImage).ProviderPath
        $where = $script:dev
    } else {
        $admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole(
            [Security.Principal.WindowsBuiltInRole]::Administrator)
        if (-not $admin) { throw 'Run this from PowerShell opened as administrator: Windows lets only an administrator write a partition it cannot read as files.' }
        $d = Get-Disk -Number $Disk
        if (-not ((Get-Cards) | Where-Object { $_.Number -eq $Disk })) {
            throw ("Disk {0} ({1}, {2:N1} GB, {3}) is not a card this script writes to." -f $Disk, $d.FriendlyName, ($d.Size / 1GB), $d.BusType)
        }
        $script:dev = "\\.\PhysicalDrive$Disk"
        $where = "disk $Disk ($($d.FriendlyName), {0:N1} GB)" -f ($d.Size / 1GB)
    }
    $h = Open-Target $false
    $card = Read-Card $h
    $h.Close()
    if ($card.Board -ne $m.board) {
        throw "This card is a $($BoardNames[$card.Board])'s, and the update is for the $($BoardNames[$m.board]). Download $('braino-' + $card.Board + '-update.zip') instead."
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

    Write-Host ''
    Write-Host "Updating Braino on $where, a $($BoardNames[$card.Board])'s card, to $($m.version)."
    Write-Host 'BRAINO and BRAINOSYS are replaced. BRAINODATA -- the players, scores, levels, settings and Wi-Fi -- is not written.'
    if (-not $CardImage) {
        $typed = Read-Host 'Type the disk number again to go ahead'
        if ($typed -ne [string]$Disk) { Write-Host 'Nothing written.'; exit 1 }
    }

    $h = Open-Target $false
    $dataBefore = Hash-Range $h $card.Data[1] $card.Data[2] 'Reading BRAINODATA'
    $h.Close()

    # 3. Keep Windows off the card: lock and dismount BRAINO, and hold it.
    if (-not $CardImage) {
        foreach ($p in @(Get-Partition -DiskNumber $Disk -ErrorAction SilentlyContinue)) {
            $path = $null
            if ($p.DriveLetter -and $p.DriveLetter -ne [char]0) { $path = "\\.\$($p.DriveLetter):" }
            else { $path = @($p.AccessPaths | Where-Object { $_ -like '\\?\Volume*' })[0]; if ($path) { $path = $path.TrimEnd('\') } }
            if (-not $path) { continue }
            $vh = [BrainoPiDisk]::CreateFile($path, ($GENERIC_READ -bor $GENERIC_WRITE), $SHARE_RW, [IntPtr]::Zero, $OPEN_EXISTING, 0, [IntPtr]::Zero)
            if ($vh.IsInvalid) { throw "Cannot open $path on the card (Windows error $(Win32Err)). Close anything using the card." }
            $ret = [uint32]0
            if (-not [BrainoPiDisk]::DeviceIoControl($vh, $FSCTL_LOCK_VOLUME, [IntPtr]::Zero, 0, [IntPtr]::Zero, 0, [ref]$ret, [IntPtr]::Zero)) { throw "Cannot lock $path (Windows error $(Win32Err)). Close any window showing the card." }
            if (-not [BrainoPiDisk]::DeviceIoControl($vh, $FSCTL_DISMOUNT_VOLUME, [IntPtr]::Zero, 0, [IntPtr]::Zero, 0, [ref]$ret, [IntPtr]::Zero)) { throw "Cannot dismount $path (Windows error $(Win32Err))." }
            $volumes += $vh
        }
    }

    # 4. The system first, then the boot partition, each straight from the zip.
    $h = Open-Target $true
    foreach ($p in $plan) {
        $s = $zip.GetEntry($p.Name).Open()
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
        Write-Host "Done. Eject the card (right-click it in File Explorer, Eject), put it in the Pi and switch it on." -ForegroundColor Green
    }
}
catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
    exit 1
}
finally {
    foreach ($vh in $volumes) { $vh.Close() }
    if ($zip) { $zip.Dispose() }
    [Runtime.InteropServices.Marshal]::FreeHGlobal($raw)
}
