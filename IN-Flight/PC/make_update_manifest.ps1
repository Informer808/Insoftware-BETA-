# Wird von make_installer.bat nach dem Bauen der Setup.exe aufgerufen.
# 1) Haengt einen Build-Marker ans Ende der IN-Flight-Setup.exe, damit
#    andere Launcher erkennen, ob sie neuer ist (lokal in Downloads/
#    Desktop/eigenem Ordner - ganz ohne Server).
# 2) Schreibt inflight-update.json daneben (Build, Version, Groesse,
#    SHA256). Diese Datei als update.json zusammen mit der Setup.exe
#    in den Ordner inflight/ auf informer808.de hochladen - dann
#    fragen ALLE Launcher beim Start automatisch nach dem Update.
#    Kein neuer Server, nur zwei Dateien auf der vorhandenen Website.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$setup = Join-Path $root 'IN-Flight-Setup.exe'
if (-not (Test-Path -LiteralPath $setup)) { throw 'IN-Flight-Setup.exe fehlt.' }

# Build/Version aus version.h lesen (eine Stelle fuer alles)
$vh = Get-Content -LiteralPath (Join-Path $root 'version.h') -Raw
$build = [regex]::Match($vh, 'INFLIGHT_BUILD\s+(\d+)').Groups[1].Value
$version = [regex]::Match($vh, 'INFLIGHT_VERSION\s+"([^"]+)"').Groups[1].Value
if (-not $build) { throw 'INFLIGHT_BUILD in version.h nicht gefunden.' }

# Marker nur einmal anhaengen (Setup wird jedes Mal frisch gebaut)
$marker = "`nINFLIGHT_SETUP_BUILD=$build;VERSION=$version`n"
$bytes = [System.IO.File]::ReadAllBytes($setup)
$tailLen = [Math]::Min($bytes.Length, 8192)
$tail = [System.Text.Encoding]::ASCII.GetString($bytes, $bytes.Length - $tailLen, $tailLen)
if ($tail -notmatch 'INFLIGHT_SETUP_BUILD=') {
  $fs = [System.IO.File]::Open($setup, 'Append')
  try {
    $mb = [System.Text.Encoding]::ASCII.GetBytes($marker)
    $fs.Write($mb, 0, $mb.Length)
  } finally { $fs.Close() }
  Write-Host "Build-Marker $build in IN-Flight-Setup.exe geschrieben."
}

$size = (Get-Item -LiteralPath $setup).Length
$sha = (Get-FileHash -Algorithm SHA256 -LiteralPath $setup).Hash.ToLower()
$json = [ordered]@{
  app       = 'IN-Flight'
  version   = $version
  build     = [long]$build
  setup     = 'IN-Flight-Setup.exe'
  setup_url = 'IN-Flight-Setup.exe'
  size      = $size
  sha256    = $sha
} | ConvertTo-Json
$out = Join-Path $root 'inflight-update.json'
[System.IO.File]::WriteAllText($out, $json + "`n")
Write-Host "inflight-update.json geschrieben (Build $build, $size Bytes)."
Write-Host 'Fuer Auto-Update bei allen: Setup.exe + diese Datei als update.json'
Write-Host 'zusammen nach informer808.de/inflight/ hochladen.'
