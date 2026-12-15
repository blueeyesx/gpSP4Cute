# Assemble the Symbian^1 + Qt 4.7.3 (abld / GCCE) build environment from the
# Qt SDK 1.2.1 payload archives, locate every tool and write a report.
$ErrorActionPreference = "Stop"
$ws    = $env:GITHUB_WORKSPACE
$seven = (Get-Command 7z.exe -ErrorAction Stop).Source
$outer = Join-Path $ws "qt-sdk-archive-inspection"
# Symbian tools need the SDK on the same drive as the sources (EPOCROOT has no drive letter)
$drive = Split-Path -Qualifier $ws
$sdk   = "$drive\QtSDK"
$report = Join-Path $ws "build-env-report.txt"
New-Item -ItemType Directory -Force -Path $sdk | Out-Null
"== build environment report ==" | Set-Content $report
function Log($m) { $m | Add-Content $report; Write-Host $m }

function Extract-Archive($archive, $dest) {
  & $seven x $archive "-o$dest" -y -bso0 -bsp0 | Out-Null
  $code = $LASTEXITCODE
  $global:LASTEXITCODE = 0
  return $code
}

# 1) only the archives of the Symbian^1 / Qt 4.7.3 / abld toolchain, in install order
$wanted = @(
  "05_gcce4.7z",                            # GCCE 4.4.1 (CodeSourcery) matching this SDK
  "11_cache_symbian.7z",                    # Symbian^1 (S60 5th) epoc32
  "16_cache_qt473_symbian.7z",              # Qt 4.7.3 for Symbian
  "10_cache_qt473_symbian1_patch.7z",       # Qt 4.7.3 patch for Symbian^1
  "09_cache_qmake_path_patcher_abld.7z",    # qmake path patcher (abld)
  "06_perl.7z"                              # perl for abld/bldmake
)
foreach ($name in $wanted) {
  $f = Get-ChildItem $outer -File -Filter $name -ErrorAction SilentlyContinue | Select-Object -First 1
  if (-not $f) { Log "MISSING archive $name"; continue }
  $c = Extract-Archive $f.FullName $sdk
  Log "extracted $name exit=$c"
}

# nested .7z payloads (skip the empty-named placeholder files)
for ($depth = 1; $depth -le 4; $depth++) {
  $nested = Get-ChildItem $sdk -Recurse -File -Filter *.7z -ErrorAction SilentlyContinue | Where-Object { $_.Name -ne ".7z" -and $_.BaseName }
  if (-not $nested) { break }
  foreach ($n in $nested) {
    $c = Extract-Archive $n.FullName $n.DirectoryName
    if ($c -eq 0) { Remove-Item $n.FullName -Force } else { Log "nested failed ($c): $($n.FullName)"; Rename-Item $n.FullName ($n.Name + ".bad") }
  }
}
Get-ChildItem $sdk -Recurse -File -Filter ".7z" -ErrorAction SilentlyContinue | Remove-Item -Force -ErrorAction SilentlyContinue

# 2) locate pieces
function Find-First($filter) {
  Get-ChildItem $sdk -Recurse -File -Filter $filter -ErrorAction SilentlyContinue | Select-Object -First 1
}
$epoc = Get-ChildItem $sdk -Recurse -Directory -Filter epoc32 -ErrorAction SilentlyContinue |
        Where-Object { Test-Path (Join-Path $_.FullName "tools") } | Select-Object -First 1
$qmake   = Find-First "qmake.exe"
$makesis = Find-First "makesis.exe"
$make    = Find-First "make.exe"
$perl    = Find-First "perl.exe"
$gcce    = Find-First "arm-none-symbianelf-g++.exe"
foreach ($p in @(@("epoc32",$epoc),@("qmake",$qmake),@("makesis",$makesis),@("make",$make),@("perl",$perl),@("gcce",$gcce))) {
  Log ("{0,-8} {1}" -f $p[0], $(if ($p[1]) { $p[1].FullName } else { "NOT FOUND" }))
}
$missing = @(); foreach ($p in @(@("epoc32",$epoc),@("qmake",$qmake),@("makesis",$makesis),@("make",$make),@("perl",$perl),@("gcce",$gcce))) { if (-not $p[1]) { $missing += $p[0] } }
if ($missing) { throw "Missing in extracted SDK: $($missing -join ', ')" }

# extra facts for debugging the next steps
Log "--- mkspecs:"
Get-ChildItem $sdk -Recurse -Directory -Filter "symbian*" -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match "mkspecs" } | ForEach-Object { Log $_.FullName }
Log "--- Qt libs / headers:"
Log ("QtGui.h dir : " + ((Get-ChildItem $sdk -Recurse -File -Filter QtGui -ErrorAction SilentlyContinue | Select-Object -First 1).FullName))
Log ("qt.lib      : " + ((Get-ChildItem $sdk -Recurse -File -Filter "QtGui.dso" -ErrorAction SilentlyContinue | Select-Object -First 1).FullName))
Log "--- GCCE.mk:"
Get-ChildItem $sdk -Recurse -File -Filter "GCCE.mk" -ErrorAction SilentlyContinue | ForEach-Object { Log $_.FullName }

# 3) environment for the following steps
$epocRootFull = $epoc.Parent.FullName.TrimEnd('\') + "\"
$epocRoot = $epocRootFull.Substring(2)            # drop "D:" -> \QtSDK\Symbian\cache\
$bins = @($gcce.DirectoryName, $qmake.DirectoryName, $makesis.DirectoryName, $make.DirectoryName, (Join-Path $epoc.FullName "tools"), $perl.DirectoryName)
$bins | ForEach-Object { $_ | Out-File -FilePath $env:GITHUB_PATH -Encoding utf8 -Append }
"EPOCROOT=$epocRoot" | Out-File -FilePath $env:GITHUB_ENV -Encoding utf8 -Append
"SYMBIAN_SDK_PATH=$($epocRootFull -replace '\\','/')" | Out-File -FilePath $env:GITHUB_ENV -Encoding utf8 -Append
"CC_INSTALL_PATH=$($gcce.Directory.Parent.FullName -replace '\\','/')" | Out-File -FilePath $env:GITHUB_ENV -Encoding utf8 -Append
Log "CC_INSTALL_PATH=$($gcce.Directory.Parent.FullName)"
& $gcce.FullName --version 2>&1 | Select-Object -First 1 | ForEach-Object { Log "gcc: $_" }
$global:LASTEXITCODE = 0
Log "EPOCROOT=$epocRoot"
$global:LASTEXITCODE = 0
exit 0
