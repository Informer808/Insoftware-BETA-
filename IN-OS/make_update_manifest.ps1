# Wird von make_installer.bat nach dem Bauen der Setup.exe aufgerufen.
# 1) Stellt sicher, dass der Build-Marker "INOS_BUILD_MARKER=<build>"
#    in der IN-OS-Setup.exe steht (als const char in installer.cpp
#    eingebettet; falls er dort fehlt, wird er hier ans Dateiende
#    angehaengt). So erkennen andere Launcher, ob sie neuer ist
#    (lokal in Downloads/Desktop/eigenem Ordner - ganz ohne Server).
# 2) Schreibt inos-update.json daneben (build, version, datei,
#    groesse, sha256). Diese Datei als update.json zusammen mit der
#    Setup.exe in den Ordner inos/ auf informer808.de hochladen -
#    dann fragen ALLE Launcher beim Start automatisch nach dem
#    Update. Kein neuer Server, nur zwei Dateien auf der Website.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$setup = Join-Path $root 'IN-OS-Setup.exe'
if (-not (Test-Path -LiteralPath $setup)) { throw 'IN-OS-Setup.exe fehlt.' }

# Build/Version aus version.h lesen (eine Stelle fuer alles)
$vh = Get-Content -LiteralPath (Join-Path $root 'version.h') -Raw
$build = [regex]::Match($vh, 'INOS_BUILD\s+(\d+)').Groups[1].Value
$version = [regex]::Match($vh, 'INOS_VERSION\s+"([^"]+)"').Groups[1].Value
if (-not $build) { throw 'INOS_BUILD in version.h nicht gefunden.' }

# Marker pruefen: steht er schon irgendwo in der .exe?
$marker = "INOS_BUILD_MARKER=$build"
$bytes = [System.IO.File]::ReadAllBytes($setup)
$ascii = [System.Text.Encoding]::ASCII.GetString($bytes)
if ($ascii -notmatch [regex]::Escape($marker)) {
  $fs = [System.IO.File]::Open($setup, 'Append')
  try {
    $mb = [System.Text.Encoding]::ASCII.GetBytes("`n$marker`n")
    $fs.Write($mb, 0, $mb.Length)
  } finally { $fs.Close() }
  Write-Host "Build-Marker $build ans Ende der IN-OS-Setup.exe geschrieben."
} else {
  Write-Host "Build-Marker $build steht in der IN-OS-Setup.exe."
}

$size = (Get-Item -LiteralPath $setup).Length
$sha = (Get-FileHash -Algorithm SHA256 -LiteralPath $setup).Hash.ToLower()
$json = [ordered]@{
  app     = 'IN-OS'
  version = $version
  build   = [long]$build
  datei   = 'IN-OS-Setup.exe'
  groesse = $size
  sha256  = $sha
} | ConvertTo-Json
$out = Join-Path $root 'inos-update.json'
[System.IO.File]::WriteAllText($out, $json + "`n")
Write-Host "inos-update.json geschrieben (Build $build, $size Bytes)."
Write-Host 'Fuer Auto-Update bei allen: IN-OS-Setup.exe + diese Datei als'
Write-Host 'update.json zusammen nach informer808.de/inos/ hochladen.'
