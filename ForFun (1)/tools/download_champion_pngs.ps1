# Champion PNG Downloader for TFT Game
# Uses Riot Data Dragon API - free to use for game dev

$version = "14.24.1"
$baseUrl = "https://ddragon.leagueoflegends.com/cdn/$version/img/champion"
$outputDir = "champion_png"

# Create output directory if it doesn't exist
if (-not (Test-Path $outputDir)) {
    New-Item -ItemType Directory -Path $outputDir | Out-Null
}

# All 40 champions
$champions = @(
    # 1-cost (12)
    "Ashe", "Garen", "Annie", "Nidalee", "Olaf", "Warwick",
    "Maokai", "Kassadin", "TwistedFate", "Vi", "Tristana", "Ziggs",
    # 2-cost (10)
    "Caitlyn", "Irelia", "Lux", "Leona", "Vayne", "Ezreal",
    "Sona", "KhaZix", "Gangplank", "Shyvana",
    # 3-cost (8)
    "Sett", "Diana", "Jinx", "Morgana", "Riven", "Katarina",
    "Nocturne", "Veigar",
    # 4-cost (6)
    "Zed", "Yasuo", "Draven", "Thresh", "Ahri", "Jax",
    # 5-cost (4)
    "AurelionSol", "Kayle", "Lillia", "Samira"
)

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "Downloading 40 TFT Champion PNGs..." -ForegroundColor Cyan
Write-Host "Using Data Dragon v$version" -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan

$downloaded = 0
$skipped = 0
$failed = 0

foreach ($champ in $champions) {
    $outputPath = Join-Path $outputDir "$champ.png"
    
    if (Test-Path $outputPath) {
        Write-Host "  SKIP $champ.png (already exists)" -ForegroundColor Yellow
        $skipped++
        continue
    }
    
    $url = "$baseUrl/$champ.png"
    Write-Host "  Downloading $champ.png..." -NoNewline
    
    try {
        Invoke-WebRequest -Uri $url -OutFile $outputPath -ErrorAction Stop -UseBasicParsing
        Write-Host " OK" -ForegroundColor Green
        $downloaded++
    }
    catch {
        Write-Host " FAILED" -ForegroundColor Red
        $failed++
    }
}

Write-Host "`n============================================" -ForegroundColor Cyan
Write-Host "Summary:" -ForegroundColor Cyan
Write-Host "  Downloaded: $downloaded" -ForegroundColor Green
Write-Host "  Skipped:    $skipped" -ForegroundColor Yellow
Write-Host "  Failed:     $failed" -ForegroundColor Red
Write-Host "============================================" -ForegroundColor Cyan

# List what we have
$total = (Get-ChildItem "$outputDir\*.png" | Measure-Object).Count
Write-Host "`nTotal PNGs in $outputDir`: $total / 40" -ForegroundColor White