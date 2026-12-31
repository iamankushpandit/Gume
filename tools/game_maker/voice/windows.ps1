# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# The voice and the ear Windows brings, behind the same doors as Piper and
# whisper.cpp, for trying a talk by voice on a computer where those are not
# downloaded (BRAINO_VOICE=windows). For developers: both work on this
# computer alone, the ear is an old one and hears English only.
#
#   windows.ps1 speak   one JSON object a line in, blocks of sound out
#   windows.ps1 hear    one WAV a line in base64, one JSON object a line out
#
# Everything is a stream in memory; no file is written.
param([Parameter(Mandatory)][ValidateSet("speak", "hear")][string]$What)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Speech
$in = New-Object IO.StreamReader([Console]::OpenStandardInput(), (New-Object Text.UTF8Encoding $false), $false, 1048576)
$out = [Console]::OpenStandardOutput()

function Send-Block([byte[]]$Data) {
    $out.Write([BitConverter]::GetBytes([uint32]$Data.Length), 0, 4)
    if ($Data.Length) { $out.Write($Data, 0, $Data.Length) }
    $out.Flush()
}

if ($What -eq "speak") {
    $rate = 22050
    $voice = New-Object Speech.Synthesis.SpeechSynthesizer
    $form = New-Object Speech.AudioFormat.SpeechAudioFormatInfo $rate, Sixteen, Mono
    Send-Block ([Text.Encoding]::UTF8.GetBytes("{""rate"": $rate}"))
    while ($null -ne ($line = $in.ReadLine())) {
        $asked = $line | ConvertFrom-Json
        $voice.Rate = if ($asked.slow) { -2 } else { 0 }
        foreach ($sentence in [regex]::Split($asked.text, '(?<=[.!?])\s+')) {
            $m = New-Object IO.MemoryStream
            $voice.SetOutputToAudioStream($m, $form)
            $voice.Speak($sentence)
            $voice.SetOutputToNull()
            if ($m.Length) { Send-Block $m.ToArray() }
            $m.Dispose()
        }
        Send-Block (New-Object byte[] 0)
    }
}
else {
    $ear = New-Object Speech.Recognition.SpeechRecognitionEngine ([Globalization.CultureInfo]"en-US")
    $ear.LoadGrammar((New-Object Speech.Recognition.DictationGrammar))
    $ear.EndSilenceTimeout = [TimeSpan]::FromMilliseconds(500)
    $utf8 = New-Object Text.UTF8Encoding $false
    while ($null -ne ($line = $in.ReadLine())) {
        $m = New-Object IO.MemoryStream (, [Convert]::FromBase64String($line))
        $words = @()
        try {
            $ear.SetInputToWaveStream($m)
            while ($null -ne ($r = $ear.Recognize())) { $words += $r.Text }
        }
        catch [InvalidOperationException] { }       # the end of the sound
        $ear.SetInputToNull()
        $m.Dispose()
        $answer = $utf8.GetBytes((@{ text = ($words -join " ") } | ConvertTo-Json -Compress) + "`n")
        $out.Write($answer, 0, $answer.Length)
        $out.Flush()
    }
}
