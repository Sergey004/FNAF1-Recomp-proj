$ErrorActionPreference = 'Stop'
$Out = Join-Path $PSScriptRoot '..\Optional-Upstream'
New-Item -ItemType Directory -Force -Path $Out | Out-Null

# Open Metric Fonts are released under SIL OFL 1.1. Download only families
# relevant to the current FNAF font inventory. Each family ZIP carries its license.
$families = @('tamarack','mangonel','glade','vellum','prism-sans-unicode','baranof','zenith-condensed')
$release = Invoke-RestMethod -Uri 'https://api.github.com/repos/open-metric-fonts/open-metric-fonts/releases/latest' -Headers @{ 'User-Agent' = 'FNAF-Recomp-FontPack' }
foreach ($family in $families) {
    $asset = $release.assets | Where-Object { $_.name -match ('^' + [regex]::Escape($family) + '-.*\.zip$') } | Select-Object -First 1
    if (-not $asset) { Write-Warning "No release asset found for $family"; continue }
    $dest = Join-Path $Out $asset.name
    Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $dest
    Write-Host "Downloaded $($asset.name)"
}

# OCR-A/OCR-B package from the Tsukurimashou Project. The project page states
# that these fonts are free to use, including in commercial applications.
$ocr = Join-Path $Out 'ocr-0.3.1.zip'
Invoke-WebRequest -Uri 'https://tsukurimashou.org/files/ocr-0.3.1.zip' -OutFile $ocr
Write-Host "Downloaded OCR package: $ocr"
Write-Host "Review each archive's included license/readme before integrating it into a public release."
