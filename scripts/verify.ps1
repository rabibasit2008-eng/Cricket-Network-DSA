param(
    [switch]$Bench,
    [switch]$SkipDemo
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
Push-Location $repoRoot
try {
    if (-not (Test-Path "build")) {
        New-Item -ItemType Directory -Path "build" | Out-Null
    }

    $cxx = "g++"
    $flags = @("-std=c++17", "-Wall", "-Wextra", "-g")

    # Check STL container prohibition in src/*
    Write-Host "== STL container check" -ForegroundColor Cyan
    $stlTypes = "vector|list|forward_list|deque|stack|queue|priority_queue|map|multimap|unordered_map|unordered_multimap|set|multiset|unordered_set|unordered_multiset|array|bitset|valarray|flat_map|flat_set|span"
    $stlHdrs  = "vector|list|forward_list|deque|stack|queue|map|unordered_map|set|unordered_set|array|bitset|valarray|flat_map|flat_set|span"
    $stlHits = Select-String -Path "src\*" -Pattern "std::($stlTypes)\b|#include\s*<($stlHdrs)>"
    if ($stlHits) {
        $stlHits | ForEach-Object { Write-Host $_ -ForegroundColor Red }
        throw "STL container check failed."
    }
    Write-Host "stl-check: clean" -ForegroundColor Green

    $lib = @(
        "src/LinkedList.cpp",
        "src/HashTable.cpp",
        "src/Queue.cpp",
        "src/Graph.cpp",
        "src/MaxHeap.cpp",
        "src/CSVLoader.cpp"
    )

    Write-Host "`n== Building cricket.exe" -ForegroundColor Cyan
    & $cxx @flags @lib "src/main.cpp" "-o" "build/cricket.exe"
    if ($LASTEXITCODE -ne 0) { throw "Failed to build cricket.exe" }
    Write-Host "Built build/cricket.exe" -ForegroundColor Green

    $tests = @(
        @{ Name = "test_linkedlist";  Src = "tests/test_linkedlist.cpp";  Deps = @("src/LinkedList.cpp") },
        @{ Name = "test_hashtable";   Src = "tests/test_hashtable.cpp";   Deps = @("src/LinkedList.cpp", "src/HashTable.cpp") },
        @{ Name = "test_queue";       Src = "tests/test_queue.cpp";       Deps = @("src/Queue.cpp") },
        @{ Name = "test_graph";       Src = "tests/test_graph.cpp";       Deps = @("src/Queue.cpp", "src/Graph.cpp") },
        @{ Name = "test_heap";        Src = "tests/test_heap.cpp";        Deps = @("src/LinkedList.cpp", "src/MaxHeap.cpp") },
        @{ Name = "test_loader";      Src = "tests/test_loader.cpp";      Deps = @("src/LinkedList.cpp", "src/HashTable.cpp", "src/Queue.cpp", "src/Graph.cpp", "src/CSVLoader.cpp") },
        @{ Name = "integration_test"; Src = "tests/integration_test.cpp"; Deps = $lib }
    )

    Write-Host "`n== Building & running unit/integration tests" -ForegroundColor Cyan
    $passed = 0
    foreach ($t in $tests) {
        $outExe = "build/$($t.Name).exe"
        & $cxx @flags $t.Src @($t.Deps) "-o" $outExe
        if ($LASTEXITCODE -ne 0) { throw "Compile failed: $($t.Name)" }

        & ".\$outExe"
        if ($LASTEXITCODE -ne 0) { throw "Test failed: $($t.Name)" }
        $passed++
    }
    Write-Host "All $passed/$($tests.Count) test suites passed." -ForegroundColor Green

    if (-not $SkipDemo) {
        Write-Host "`n== Running --demo smoke check" -ForegroundColor Cyan
        & ".\build\cricket.exe" "--demo"
        if ($LASTEXITCODE -ne 0) { throw "Demo mode failed" }
    }

    if ($Bench) {
        Write-Host "`n== Building & running -O2 benchmark (no sanitizers)" -ForegroundColor Cyan
        & $cxx -std=c++17 -O2 -Wall -Wextra "tools/generate_data.cpp" "-o" "build/generate_data.exe"
        if ($LASTEXITCODE -ne 0) { throw "Failed to build generate_data.exe" }

        & $cxx -std=c++17 -O2 -Wall -Wextra "tools/benchmark.cpp" "src/LinkedList.cpp" "src/HashTable.cpp" "-o" "build/benchmark.exe"
        if ($LASTEXITCODE -ne 0) { throw "Failed to build benchmark.exe" }

        & ".\build\benchmark.exe"
        if ($LASTEXITCODE -ne 0) { throw "Benchmark failed" }
    }
}
finally {
    Pop-Location
}
