$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$IncludeDir = Join-Path $ScriptDir "include"
$SrcDir = Join-Path $ScriptDir "src"
$TestDir = Join-Path $ScriptDir "tests"

$CommonSources = @(
    (Join-Path $SrcDir "dsa_json.c"),
    (Join-Path $SrcDir "priority_queue.c"),
    (Join-Path $SrcDir "queue.c"),
    (Join-Path $SrcDir "linked_list.c"),
    (Join-Path $SrcDir "stack.c"),
    (Join-Path $SrcDir "hash_table.c"),
    (Join-Path $SrcDir "search.c"),
    (Join-Path $SrcDir "sort.c"),
    (Join-Path $SrcDir "graph.c")
)

$MainExe = Join-Path $ScriptDir "algocare_dsa.exe"
$TestExe = Join-Path $ScriptDir "test_dsa.exe"

Write-Host "Compiling algocare_dsa.exe..." -ForegroundColor Cyan
& gcc -std=c11 -Wall -Wextra -Werror -I"$IncludeDir" $CommonSources (Join-Path $SrcDir "main.c") -o "$MainExe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "Compiling test_dsa.exe..." -ForegroundColor Cyan
& gcc -std=c11 -Wall -Wextra -Werror -I"$IncludeDir" $CommonSources (Join-Path $TestDir "test_dsa.c") -o "$TestExe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "Running C unit tests..." -ForegroundColor Green
& "$TestExe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "Build and C tests succeeded!" -ForegroundColor Green
