# Erzeugt payload.h: packt IN-OS.exe (nativ C++/Win32) +
# Quellen als ZIP und bettet sie als Byte-Array in installer.cpp
# ein. Wird von make_installer.bat aufgerufen, nicht von Hand noetig.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

# Payload = IN-OS.exe (nativ C++, direkter Einstieg, kein
# Launcher, kein HTML) + Quellen (fuer Update/Weiterbauen).
# IN-OS-DevLauncher.exe ist bewusst NICHT dabei: Er ist nur fuer
# Manuel (Installer erstellen). Freunde starten IN-OS direkt
# ueber IN-OS.exe bzw. die Verknuepfung vom Setup (erster Start:
# Setup-Assistent, danach Login).
# Daten\ (Benutzerdaten von Manuel) ist ebenfalls NICHT dabei.
$items = @(
  'IN-OS.exe',
  'os.cpp','blockwelt.cpp','blockwelt.h',
  'devlauncher.cpp','installer.cpp','version.h',
  'build.bat','build_all.bat','build_devlauncher.bat',
  'make_installer.bat','make_installer.ps1','make_update_manifest.ps1',
  'README.txt'
)
foreach ($i in $items) {
  if (-not (Test-Path -LiteralPath (Join-Path $root $i))) {
    throw "Fehlt: $i - erst build_all.bat ausfuehren."
  }
}
$zip = Join-Path $root 'payload.zip'
if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
Compress-Archive -LiteralPath $items -DestinationPath $zip -CompressionLevel Optimal

$bytes = [System.IO.File]::ReadAllBytes($zip)
$sb = New-Object System.Text.StringBuilder
[void]$sb.AppendLine('// Automatisch erzeugt von make_installer.ps1 - nicht von Hand aendern.')
[void]$sb.AppendLine('static const unsigned char PAYLOAD_ZIP[] = {')
for ($i = 0; $i -lt $bytes.Length; $i += 16) {
  $chunk = $bytes[$i..([Math]::Min($i + 15, $bytes.Length - 1))]
  [void]$sb.AppendLine('  ' + (($chunk | ForEach-Object { '0x{0:X2}' -f $_ }) -join ',') + ',')
}
[void]$sb.AppendLine('};')
[void]$sb.AppendLine("static const unsigned int PAYLOAD_ZIP_SIZE = $($bytes.Length);")
[System.IO.File]::WriteAllText((Join-Path $root 'payload.h'), $sb.ToString())
Remove-Item -LiteralPath $zip -Force
Write-Host ("Payload gepackt: {0:N1} MB" -f ($bytes.Length / 1MB))
