@echo off
REM Demo UAS - Parallel Numerical Integration (Trapezoidal Rule + OpenMP)
REM Jalankan dengan dobel-klik, atau dari terminal:  demo.bat
cd /d "%~dp0"
echo ==========================================================
echo  DEMO: integral 4/(1+x*x) dari 0 sampai 1  (nilai eksak = pi)
echo  n = 1.000.000.000 trapesium
echo  Kolom: ...,threads,run,WAKTU(s),HASIL,ERROR
echo ==========================================================
echo.
echo [1] Versi SERIAL (1 core)
"%~dp0integrate.exe" --variant serial --n 1000000000 --runs 1
echo.
pause
echo [2] OpenMP reduction, 4 thread
"%~dp0integrate.exe" --variant reduction --threads 4 --n 1000000000 --runs 1
echo.
echo [3] OpenMP reduction, 20 thread
"%~dp0integrate.exe" --variant reduction --threads 20 --n 1000000000 --runs 1
echo.
pause
echo [4] TANPA reduction (race condition), 8 thread - hasilnya SALAH
"%~dp0integrate.exe" --variant race --threads 8 --n 10000000 --runs 1
echo.
echo Selesai.
pause
