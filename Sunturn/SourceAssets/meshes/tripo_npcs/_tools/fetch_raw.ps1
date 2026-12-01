# fetch_raw.ps1 - downloads one generated model to _raw\<id>\.<id>_tripo_raw.glb (the leading dot keeps the
# project's editor setup from importing the raw file), through a .part file, and keeps it only when it is a whole
# GLB (magic "glTF" and the header's length equal to the bytes).  Never overwrites an existing raw file.
# The signed address is passed in and used once; it is never written anywhere.
#   .\fetch_raw.ps1 -Id pk_npc_kap -Url '<model_url from tripo_get_model_asset>'
param([Parameter(Mandatory = $true)][ValidatePattern('^pk_npc_[a-z0-9]{3}$')][string]$Id,
      [Parameter(Mandatory = $true)][string]$Url)
$ErrorActionPreference = 'Stop'
$round = Split-Path -Parent $PSScriptRoot
$dir = Join-Path $round "_raw\$Id"
New-Item -ItemType Directory -Force $dir | Out-Null
$file = Join-Path $dir ".$($Id)_tripo_raw.glb"
if (Test-Path -LiteralPath $file) { Write-Output "REFUSED: $file exists"; exit 1 }
$part = "$file.part"
try {
  Invoke-WebRequest -Uri $Url -OutFile $part -TimeoutSec 180
  $bytes = [System.IO.File]::ReadAllBytes($part)
  $magic = [System.Text.Encoding]::ASCII.GetString($bytes, 0, 4)
  $len = [BitConverter]::ToUInt32($bytes, 8)
  if ($magic -ne 'glTF' -or $len -ne $bytes.Length) { Write-Output "BAD download: magic=$magic header_length=$len size=$($bytes.Length)"; exit 1 }
  Move-Item -LiteralPath $part -Destination $file
  $sha1 = (Get-FileHash -LiteralPath $file -Algorithm SHA1).Hash.ToLower()
  Write-Output ("saved {0} bytes={1} sha1={2}" -f (Split-Path -Leaf $file), $bytes.Length, $sha1)
}
finally {
  if (Test-Path -LiteralPath $part) { Remove-Item -LiteralPath $part -Force }
}
