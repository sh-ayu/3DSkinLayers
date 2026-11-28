$ErrorActionPreference = 'Stop'

$project = Split-Path -Parent $PSScriptRoot
$manifestPath = Join-Path $project 'manifest.json'
$manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
$dll = Get-Item -LiteralPath (Join-Path $project "build/windows/x64/release/$($manifest.entry)")
$dist = Join-Path $project 'dist'
$zip = Join-Path $dist '3DSkinLayers-client-windows-x64.zip'

New-Item -Path $dist -ItemType Directory -Force | Out-Null
Add-Type -AssemblyName System.IO.Compression.FileSystem
$output = [System.IO.File]::Create($zip)
try {
    $archive = [System.IO.Compression.ZipArchive]::new($output, 'Create', $true)
    try {
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $archive, $dll.FullName, "$($manifest.name)/$($manifest.entry)"
        ) | Out-Null
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $archive, $manifestPath, "$($manifest.name)/manifest.json"
        ) | Out-Null
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $archive, (Join-Path $project 'LICENSE'), "$($manifest.name)/LICENSE"
        ) | Out-Null
    } finally {
        $archive.Dispose()
    }
} finally {
    $output.Dispose()
}

$hash = Get-FileHash -LiteralPath $zip -Algorithm SHA256
"$($hash.Hash.ToLowerInvariant())  $([System.IO.Path]::GetFileName($zip))" |
    Set-Content -LiteralPath (Join-Path $dist 'SHA256SUMS.txt') -Encoding ascii
Write-Output $zip
