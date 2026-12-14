# Progress 4: ukur kecepatan 1 core P-core vs E-core (versi serial, n = 1e9).
# Intel i7-13650HX: logical CPU 0-11 = 6 P-core (hyperthreading), CPU 12-19 = 8 E-core.
# Jalankan dari folder proyek:  powershell -ExecutionPolicy Bypass -File scripts\core_test.ps1
$exe = (Resolve-Path .\integrate.exe).Path
$out = "results\raw_core.csv"
"core_type,cpu,run,time_s,result" | Out-File -Encoding ascii $out
$targets = @(@{type="P-core"; cpu=2}, @{type="P-core"; cpu=4}, @{type="E-core"; cpu=12}, @{type="E-core"; cpu=16})
foreach ($t in $targets) {
    $psi = New-Object System.Diagnostics.ProcessStartInfo $exe, "--variant serial --n 1000000000 --warmup 1 --runs 5"
    $psi.RedirectStandardOutput = $true; $psi.UseShellExecute = $false
    $p = [System.Diagnostics.Process]::Start($psi)
    $p.ProcessorAffinity = [IntPtr](1 -shl $t.cpu)   # kunci proses ke satu logical CPU (sebelum warm-up selesai)
    $lines = $p.StandardOutput.ReadToEnd().Trim() -split "`n"
    $p.WaitForExit()
    foreach ($l in $lines) {
        $c = $l.Trim().Split(',')
        "{0},{1},{2},{3},{4}" -f $t.type, $t.cpu, $c[6], $c[7], $c[8] | Out-File -Append -Encoding ascii $out
    }
}
Get-Content $out
